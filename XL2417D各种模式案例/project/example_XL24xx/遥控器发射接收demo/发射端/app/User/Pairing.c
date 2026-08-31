#include "Pairing.h"
#include "main.h"
#include "XL24xx_rf_2_4g.h"
#include "xl_drv_fmc_spi.h"
#include "userapp.h"
#include "User_TIM0.h"
#include <stdio.h>

/* ========================================================================
 *  对码协议说明 (发射端角色)
 *
 *  与接收端的两阶段握手流程 (两次一收一发的往返, 共 4 个报文):
 *
 *    发射端 (本机)                   接收端
 *    ──────────────────           ──────────────────
 *    [阶段1: 公共广播地址 PAIR_BROADCAST 上]
 *    发 ADDR 包 (载荷=本机RUID+派生地址) ──►  收 ADDR 包
 *          ◄─────────────────── 回 ACK 包 (确认收到新地址)
 *    [阶段2: 本机 RUID 派生地址上]
 *    发 GO 包 (二次握手, 验证新地址双向可达) ─►  收 GO 包
 *          ◄─────────────────── 回 ACK 包 (确认, 写 Flash 持久化)
 *
 *   完成: 双方收发地址固定为本机 RUID 派生地址, 恢复正常工作;
 *         接收端可随时在广播地址上被重新对码 (pipe1 常驻)。
 *
 *   失败回退:
 *     阶段1 超时 (PAIR_MAX_ATTEMPT 轮无应答) -> 恢复本机派生地址发数据;
 *     阶段2 超时 (PAIR_GO_RETRY_MAX 次无应答) -> 回退公共广播地址。
 * ======================================================================== */

/* ========================================================================
 *                           内部数据
 * ======================================================================== */

static uint8_t  g_ruid[16];     /**< 本机 Flash RUID */
static uint32_t g_addr_l;       /**< 本机通信地址 (低 32bit) */
static uint8_t  g_addr_h;       /**< 本机通信地址 (高 8bit)  */

/* ========================================================================
 *                           内部辅助
 * ======================================================================== */

/** 切换射频收发地址为默认地址 */
static void pair_use_broadcast_addr(void)
{
    set_rf_txaddr(PAIR_BROADCAST_L, PAIR_BROADCAST_H);
    set_rf_pipe0_rxaddr(PAIR_BROADCAST_L, PAIR_BROADCAST_H);
}

/** 切换射频收发地址为本机 RUID 派生地址 */
static void pair_use_local_addr(void)
{
    set_rf_txaddr(g_addr_l, g_addr_h);
    set_rf_pipe0_rxaddr(g_addr_l, g_addr_h);
}

/** 在接收模式下等待一帧应答，超时返回 false */
static bool pair_wait_ack(uint8_t *buf)
{
    uint32_t start = gTmrCnt;
    while ((uint32_t)(gTmrCnt - start) < PAIR_ACK_WAIT_MS) {
        if (rf_rx_event(buf)) {
            printf("[wait] got frame: %02X%02X%02X\r\n", buf[0], buf[1], buf[2]);
            return true;
        }
        delay_ms(1);
    }
    printf("[wait] timeout %dms\r\n", PAIR_ACK_WAIT_MS);
    return false;
}

/** debug: 打印射频关键寄存器 */
static void dbg_rf_reg(const char *tag)
{
    printf("[%s] ST=%02X FIFO=%02X EN=%02X CFG=%04X TXA=%02X%08X\r\n",
           tag,
           (unsigned)(xl_RF_2_4G->STATUS & 0xFF),
           (unsigned)(xl_RF_2_4G->STATUS_FIFO & 0xFF),
           (unsigned)(xl_RF_2_4G->EN_RXADDR & 0xFF),
           (unsigned)(xl_RF_2_4G->CFG_TOP & 0xFFFF),
           (unsigned)(xl_RF_2_4G->TX_ADDR_H & 0xFF),
           (unsigned)xl_RF_2_4G->TX_ADDR_L);
}

/* ========================================================================
 *                           公开接口
 * ======================================================================== */

/**
 * @brief  读取本机 RUID 并派生唯一通信地址，配置到射频收发地址
 * @note   上电初始化与对码前各调用一次；地址仅由 RUID 决定。
 */
void Pair_LocalAddressInit(void)
{
    xl_fmc_spi_init_oprt();
    xl_fmc_spi_flash_wake_up();
    xl_fmc_spi_flash_ruid(g_ruid);

    pair_addr_from_ruid(g_ruid, &g_addr_l, &g_addr_h);
    pair_use_local_addr();

    printf("Local RUID: ");
    for (uint8_t i = 0; i < 16; i++) {
        printf("%02X", g_ruid[i]);
    }
    printf("\r\nLocal Addr: %02X%08X\r\n", g_addr_h, g_addr_l);
}

/**
 * @brief  对码流程 (长按触发)
 *
 * 阶段1: 默认地址上周期发送【地址数据包】(载荷携带本机新地址), 等【应答】;
 *        全局超时 PAIR_MAX_ATTEMPT 轮 -> 结束配对。
 * 阶段2: 收到应答后改用本机新地址发送【数据包】, 等【应答】;
 *        最多重试 PAIR_GO_RETRY_MAX 次, 都失败 -> 结束配对。
 * 两次握手均完成 -> 设置新收发地址, 进入正常工作。
 *
 * @return true  对码成功
 *         false 对码失败
 */
bool Pairring(void)
{
    uint8_t frame[PAIR_FRAME_SIZE];
    uint8_t ack[PAIR_FRAME_SIZE];

    Pair_LocalAddressInit();   /* 重新确认 RUID/地址 */

    printf("=== Pairing start ===\r\n");

    /* ---- 阶段1: 默认地址上发地址数据包, 等应答 ----
     * 每轮约 450ms (等 150ms + 间隔 300ms), 共 PAIR_MAX_ATTEMPT 轮。
     * 若接收端未配对/处于对码窗口, 其在广播地址上持续监听, 必能收到。 */
    pair_use_broadcast_addr();
    dbg_rf_reg("bcast");

    bool ack_ok = false;
    for (uint8_t attempt = 0; attempt < PAIR_MAX_ATTEMPT; attempt++) {
        printf("Attempt %d: send ADDR pkt...\r\n", attempt + 1);
        pair_frame_init(frame, PAIR_CMD_ADDR, g_ruid, g_addr_l, g_addr_h);
        rf_switch_mode(TX_MODE, PAIR_CHANNEL);
        dbg_rf_reg("to-tx");
        {
            eRF_Tx_Status st = rf_tx_event(frame, PAIR_FRAME_SIZE);
            printf("ADDR pkt st=%d\r\n", st);
        }
        dbg_rf_reg("after-tx");

        rf_switch_mode(RX_MODE, PAIR_CHANNEL);
        dbg_rf_reg("to-rx");
        if (pair_wait_ack(ack) &&
            pair_frame_valid(ack, PAIR_CMD_ACK)) {
            printf("Attempt %d: ACK ok, enter stage2\r\n", attempt + 1);
            ack_ok = true;
            break;
        }
        delay_ms(PAIR_REQ_INTERVAL_MS);
    }

    if (!ack_ok) {
        /* 恢复本机地址 + TX 模式，数据发送不受影响 */
        pair_use_local_addr();
        rf_switch_mode(TX_MODE, PAIR_CHANNEL);
        printf("=== Pairing timeout (no ACK) ===\r\n");
        return false;
    }

    /* ---- 阶段2: 新地址上发数据包, 等应答 ----
     * 只有阶段1 收到 ACK 才执行; 此包验证接收端已切到本机新地址。 */
    pair_use_local_addr();
    dbg_rf_reg("stage2");

    for (uint8_t i = 0; i < PAIR_GO_RETRY_MAX; i++) {
        printf("Stage2 try %d: send GO pkt...\r\n", i + 1);
        pair_frame_init(frame, PAIR_CMD_GO, g_ruid, g_addr_l, g_addr_h);
        rf_switch_mode(TX_MODE, PAIR_CHANNEL);
        {
            eRF_Tx_Status st = rf_tx_event(frame, PAIR_FRAME_SIZE);
            printf("GO pkt st=%d\r\n", st);
        }
        rf_switch_mode(RX_MODE, PAIR_CHANNEL);
        if (pair_wait_ack(ack) &&
            pair_frame_valid(ack, PAIR_CMD_ACK)) {
            printf("Stage2 try %d: ACK ok\r\n", i + 1);

            /* 恢复 TX 模式 + 本机新地址，进入正常工作状态 */
            pair_use_local_addr();
            rf_switch_mode(TX_MODE, PAIR_CHANNEL);
            printf("=== Pairing OK ===\r\n");
            return true;
        }
    }

    /* 阶段2 失败: 恢复默认地址 + TX 模式，结束配对状态 */
    pair_use_broadcast_addr();
    rf_switch_mode(TX_MODE, PAIR_CHANNEL);
    printf("=== Pairing failed (stage2) ===\r\n");
    return false;
}
