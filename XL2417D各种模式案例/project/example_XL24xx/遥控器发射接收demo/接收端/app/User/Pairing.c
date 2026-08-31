#include "Pairing.h"
#include "main.h"
#include "XL24xx_rf_2_4g.h"
#include "xl_drv_fmc_spi.h"
#include "userapp.h"
#include "User_TIM0.h"
#include <stdio.h>

/* ========================================================================
 *  对码协议说明 (接收端角色)
 *
 *  地址角色:
 *    - 公共广播地址 PAIR_BROADCAST: 所有设备统一, 用于对码握手
 *    - 配对地址: 发射端 RUID 派生的 40bit 地址, 配对成功后长期使用
 *
 *  状态机流转:
 *    IDLE (已配对, 正常工作)
 *      │  pipe0=配对地址 + pipe1=广播地址常驻 -> 可随时被重新对码
 *      │  收到 ADDR 包 (广播地址 pipe1 接入)
 *      ▼
 *    WAIT_ADDR (广播地址上等地址包, 30s 窗口)
 *      │  收到 ADDR 包 -> 提取新地址/RUID -> 广播地址回 ACK -> 切新地址
 *      ▼
 *    WAIT_GO (新地址上等二次握手 GO 包, 30s 窗口)
 *      │  收到 GO 包 -> 新地址回 ACK -> 记录写 Flash -> 配对完成
 *      ▼
 *    IDLE
 *
 *   窗口超时 (PAIR_RX_WINDOW_MS, 由 Pair_ProcessTicks 判定):
 *     有历史记录 -> 回旧配对地址; 无历史 -> 回广播地址 (待对码)
 *
 *   帧区分: 合法协议帧 (AA 55 + 命令字 + XOR 校验) 被消费;
 *           其余按普通数据帧交给上层处理。
 * ======================================================================== */

/* ========================================================================
 *                   对码记录存储 (SPI Flash 最后一个 4KB 扇区)
 * ======================================================================== */

#define PAIR_RECORD_MAGIC       0x50414952u  /* "PAIR" */

/** Flash 上的持久化对码记录 (32 字节固定布局: 4+1+3+4+16+1+3) */
typedef struct {
    uint32_t magic;          /**< 魔数，标识记录有效 */
    uint8_t  addr_h;         /**< 配对发射端地址 高 8bit */
    uint8_t  pad0[3];        /**< 对齐填充 (恒 0) */
    uint32_t addr_l;         /**< 配对发射端地址 低 32bit */
    uint8_t  ruid[16];       /**< 配对发射端 RUID */
    uint8_t  checksum;       /**< 前 28 字节 XOR 校验 */
    uint8_t  pad1[3];        /**< 尾部填充 (恒 0) */
} PairRecord_t;

/* ========================================================================
 *                           内部状态
 * ======================================================================== */

enum {
    PAIR_STATE_IDLE      = 0,   /**< 正常工作状态 */
    PAIR_STATE_WAIT_ADDR = 1,   /**< 对码状态: 默认地址上等地址数据包 */
    PAIR_STATE_WAIT_GO   = 2,   /**< 对码状态: 新地址上等数据包 (二次握手) */
};

static PairRecord_t g_paired;           /**< 当前生效的对码记录 */
static bool         g_paired_valid;     /**< 记录是否有效 (已配对) */
static uint8_t      g_state;            /**< 对码状态机 */
static uint8_t      g_pending_ruid[16]; /**< 本次待确认的 RUID */
static uint32_t     g_pending_addr_l;   /**< 本次待确认的新地址 低 32bit */
static uint8_t      g_pending_addr_h;   /**< 本次待确认的新地址 高 8bit  */
static uint32_t     g_window_start;     /**< 进入对码窗口的时刻 */

/* ========================================================================
 *                           内部辅助
 * ======================================================================== */

/** 对码记录所在的 Flash 扇区 (固定 0x1F000: 128KB Flash 最后一个 4KB 扇区) */
static uint32_t pair_record_flash_addr(void)
{
    return 0x1F000u;
}

/** 计算记录校验字节 (固定前 28 字节 XOR: magic+addr_h+pad0+addr_l+ruid) */
static uint8_t pair_record_checksum(const PairRecord_t *rec)
{
    uint8_t sum = 0;
    const uint8_t *p = (const uint8_t *)rec;
    for (uint8_t i = 0; i < 28; i++) {
        sum ^= p[i];
    }
    return sum;
}

/** 从 Flash 加载对码记录 (SSI0 复位期间必须关中断, 否则 XIP 取指挂死) */
static void pair_record_load(void)
{
    __disable_irq();
    xl_fmc_spi_init_oprt();
    xl_fmc_spi_flash_wake_up();

    uint8_t raw[32];
    memset(raw, 0xFF, sizeof(raw));
    xl_fmc_spi_flash_read(pair_record_flash_addr(), raw, sizeof(raw));
    __enable_irq();

    printf("Flash load dump[32B]: ");
    for (int i = 0; i < 32; i++) {
        printf("%02X ", raw[i]);
        if ((i + 1) % 8 == 0) printf("\r\n");
    }
    printf("\r\n");

    PairRecord_t rec;
    memcpy(&rec, raw, sizeof(rec));

    g_paired_valid = (rec.magic == PAIR_RECORD_MAGIC) &&
                     (pair_record_checksum(&rec) == rec.checksum) &&
                     !((rec.addr_l == PAIR_BROADCAST_L) && (rec.addr_h == PAIR_BROADCAST_H));
    if (g_paired_valid) {
        g_paired = rec;
        printf("Paired with: %02X%08X\r\n", rec.addr_h, rec.addr_l);
    } else {
        printf("Not paired yet\r\n");
    }
}
 
/** 保存对码记录到 Flash (擦除扇区 + 写入 + 回读校验) */
static void pair_record_save(void)
{
    memset(&g_paired, 0, sizeof(g_paired));
    g_paired.magic    = PAIR_RECORD_MAGIC;
    g_paired.addr_h   = g_pending_addr_h;
    g_paired.addr_l   = g_pending_addr_l;
    memcpy(g_paired.ruid, g_pending_ruid, 16);
    g_paired.checksum = pair_record_checksum(&g_paired);

    xl_fmc_spi_flash_erase_sector(pair_record_flash_addr());
    xl_fmc_spi_flash_write(pair_record_flash_addr(), (uint8_t *)&g_paired, sizeof(g_paired));

    /* 回读校验: 逐字节对比写入内容 */
    PairRecord_t rec;
    memset(&rec, 0xFF, sizeof(rec));
    xl_fmc_spi_flash_read(pair_record_flash_addr(), (uint8_t *)&rec, sizeof(rec));

    if (memcmp(&rec, &g_paired, sizeof(g_paired)) == 0) {
        printf("Pair save OK, addr=%02X%08X\r\n", rec.addr_h, rec.addr_l);
    } else {
        printf("Pair save FAIL! magic=%s addr=%02X%08X cks=%02X/%02X\r\n",
               (rec.magic == PAIR_RECORD_MAGIC) ? "PAIR" : "????",
               rec.addr_h, rec.addr_l,
               pair_record_checksum(&rec), rec.checksum);
    }
	
	//=====新增dump Flash回读全部字节=====
printf("Flash PairRecord dump[%d bytes]: ", sizeof(rec));
for(int i = 0; i < (int)sizeof(rec); i++)
{
    printf("0x%02X ", ((uint8_t *)&rec)[i]);
    if((i+1)%8 == 0) printf("\r\n");
}
printf("\r\n");
}

/** 设置本机收发地址 (发送 + 接收管道0) */
static void pair_rf_set_addr(uint32_t addr_l, uint8_t addr_h)
{
    set_rf_pipe0_rxaddr(addr_l, addr_h);
    set_rf_txaddr(addr_l, addr_h);
}

/**
 * 正常模式射频配置:
 *  - pipe0: 配对地址 (数据通信)
 *  - pipe1: 默认广播地址常驻 (随时可被重新对码)
 *  - 发送地址: 配对地址
 * 双管道同时开启: EN_RXADDR = 0x03
 * 注意: 普通包模式(静态负载)下 RX_PW_P1 必须 = 32, 否则收不下 32 字节对码帧
 */
static void pair_rx_setup(uint32_t addr_l, uint8_t addr_h)
{
    set_rf_pipe0_rxaddr(addr_l, addr_h);
    set_rf_txaddr(addr_l, addr_h);
    xl_RF_2_4G->RX_ADDR_P1_L = PAIR_BROADCAST_L;
    xl_RF_2_4G->RX_ADDR_P1_H = (uint32_t)PAIR_BROADCAST_H & 0xFFu;
    set_rf_pipe_rx_payLen(PAIR_FRAME_SIZE, PAIR_FRAME_SIZE,
                          XINCX_2_4G_PIPE2_LEN, XINCX_2_4G_PIPE3_LEN,
                          XINCX_2_4G_PIPE4_LEN, XINCX_2_4G_PIPE5_LEN);
    set_rf_en_pipe(0x03);
}

/** 在指定地址上向发射端回复应答帧 */
static void pair_send_ack(uint32_t addr_l, uint8_t addr_h)
{
    uint8_t frame[PAIR_FRAME_SIZE];
    pair_frame_init(frame, PAIR_CMD_ACK, g_pending_ruid, addr_l, addr_h);

    set_rf_txaddr(addr_l, addr_h);
    rf_switch_mode(TX_MODE, PAIR_CHANNEL);
    rf_tx_event(frame, PAIR_FRAME_SIZE);
    rf_switch_mode(RX_MODE, PAIR_CHANNEL);
}

/** 对码窗口结束: 有历史 -> 旧地址; 无历史 -> 结束 (默认地址) */
static void pair_window_exit(void)
{
    g_state = PAIR_STATE_IDLE;
    if (g_paired_valid) {
        pair_rx_setup(g_paired.addr_l, g_paired.addr_h);
        printf("Pairing window end, use saved addr %02X%08X\r\n",
               g_paired.addr_h, g_paired.addr_l);
    } else {
        pair_rf_set_addr(PAIR_BROADCAST_L, PAIR_BROADCAST_H);
        printf("Pairing window end, no history, addr=%02X%08X\r\n",
               PAIR_BROADCAST_H, PAIR_BROADCAST_L);
    }
}

/* ========================================================================
 *                           公开接口
 * ======================================================================== */

/**
 * @brief  初始化：加载配对记录
 * @note   已配对 -> 直接进入正常工作模式 (pipe0=配对地址, pipe1=默认地址常驻)；
 *         未配对 -> 进入对码状态, 默认地址上开 PAIR_RX_WINDOW_MS 对码窗口。
 */
void Pair_Init(void)
{
    pair_record_load();

    if (g_paired_valid) {
        pair_rx_setup(g_paired.addr_l, g_paired.addr_h);
        g_state = PAIR_STATE_IDLE;
        printf("Normal mode, addr=%02X%08X, pipe1=CC..CC always on\r\n",
               g_paired.addr_h, g_paired.addr_l);
    } else {
        /* 未配对: 广播地址上开 30s 对码窗口, 等发射端发 ADDR 包 */
        pair_rf_set_addr(PAIR_BROADCAST_L, PAIR_BROADCAST_H);
        g_state        = PAIR_STATE_WAIT_ADDR;
        g_window_start = gTmrCnt;
        printf("=== Enter pairing (addr=CCH...CC) ===\r\n");
    }
}

/** 是否已完成配对 */
bool Pair_IsPaired(void)
{
    return g_paired_valid;
}

/**
 * @brief  对码协议帧处理 (主循环每收到一帧调用一次)
 *
 * 返回 1 表示该帧已被协议层消费 (不要再当作普通数据打印)；
 * 返回 0 表示非协议帧，由上层按普通数据继续处理。
 *
 * WAIT_GO    : 收到【新地址数据包】-> 新地址回【应答】-> 存 Flash -> 正常工作
 * IDLE/WAIT_ADDR: 收到【地址数据包】(pipe1 默认地址广播)
 *            -> 保存新地址 -> 默认地址回【应答】-> 设置新地址为收发地址 -> 转 WAIT_GO
 */
uint8_t Pair_Process(uint8_t *buf, uint16_t len)
{
    /* ---- debug: 帧解析明细 ---- */
    printf("PP: len=%d hdr=%02X%02X cmd=%02X cks=%02X/%02X valid=%d state=%d\r\n",
           len, buf[0], buf[1], buf[2],
           (len >= 32) ? pair_frame_checksum(buf) : 0,
           (len >= 32) ? buf[31] : 0,
           (len >= 32) ? pair_frame_valid(buf, buf[2]) : 0,
           g_state);

    if ((len < PAIR_FRAME_SIZE) || (buf[0] != 0xAA) || (buf[1] != 0x55)) {
        return 0;   /* 非协议帧 */
    }

    if (g_state == PAIR_STATE_WAIT_GO) {
        /* WAIT_GO: 新地址上等二次握手 GO 包, 收到即证明发射端已切新地址 */
        if (pair_frame_valid(buf, PAIR_CMD_GO)) {
            printf("GO pkt ok, pairing done\r\n");
            /* 新地址回应答 (回给发射端, 使其确认握手完成) */
            pair_send_ack(g_pending_addr_l, g_pending_addr_h);

            /* 持久化记录 */
            g_paired.addr_l = g_pending_addr_l;
            g_paired.addr_h = g_pending_addr_h;
            memcpy(g_paired.ruid, g_pending_ruid, 16);
            pair_record_save();
            g_paired_valid = true;
            g_state        = PAIR_STATE_IDLE;
            pair_rx_setup(g_paired.addr_l, g_paired.addr_h);
            printf("=== Pairing OK: %02X%08X ===\r\n",
                   g_paired.addr_h, g_paired.addr_l);
            return 1;
        }
        return 1;
    }

    /* IDLE 或 WAIT_ADDR: 收到地址包即进入对码流程
     * (IDLE 下也能收到, 因 pipe1 广播地址常驻, 支持随时重新对码) */
    if (pair_frame_valid(buf, PAIR_CMD_ADDR)) {
        if (g_state != PAIR_STATE_WAIT_ADDR) {
            printf("ADDR pkt in normal mode, re-pairing\r\n");
        }

        /* 提取新地址: [3]=高8bit [4..7]=低32bit(大端) */
        g_pending_addr_l = ((uint32_t)buf[4] << 24) | ((uint32_t)buf[5] << 16) |
                           ((uint32_t)buf[6] << 8)  | (uint32_t)buf[7];
        g_pending_addr_h = buf[3];
        memcpy(g_pending_ruid, &buf[8], 16);

        printf("ADDR pkt ok, new addr=%02X%08X\r\n",
               g_pending_addr_h, g_pending_addr_l);

        /* 默认地址回应答 */
        pair_send_ack(PAIR_BROADCAST_L, PAIR_BROADCAST_H);

        /* 把新地址设置为自己的收发地址 */
        pair_rf_set_addr(g_pending_addr_l, g_pending_addr_h);
        g_state        = PAIR_STATE_WAIT_GO;
        g_window_start = gTmrCnt;
        printf("Now listen on new addr %02X%08X\r\n",
               g_pending_addr_h, g_pending_addr_l);
        return 1;
    }

    if (g_state == PAIR_STATE_WAIT_ADDR) {
        return 1;   /* 对码窗口内其他协议帧一律消费掉 */
    }

    /* 正常工作状态: 协议帧按普通数据处理 */
    return 0;
}

/**
 * @brief  对码状态机周期任务 (主循环每轮调用)
 * @note   对码窗口超时 PAIR_RX_WINDOW_MS 后自动退出对码状态；
 *         建议在 rx 帧处理之前调用。
 */
void Pair_ProcessTicks(void)
{
    if ((g_state == PAIR_STATE_WAIT_ADDR || g_state == PAIR_STATE_WAIT_GO) &&
        (uint32_t)(gTmrCnt - g_window_start) >= PAIR_RX_WINDOW_MS) {
        printf("Pairing window timeout\r\n");
        pair_window_exit();
    }
}
