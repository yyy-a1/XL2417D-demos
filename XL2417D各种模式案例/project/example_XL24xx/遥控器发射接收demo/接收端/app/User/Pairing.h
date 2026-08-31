#ifndef __PAIRING_H__
#define __PAIRING_H__

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* ========================================================================
 *                           对码协议定义 (两端共用)
 * ======================================================================== */

/** 协议帧长度 (固定 32 字节，与 XINCX_2_4G_PIPE0_LEN 一致) */
#define PAIR_FRAME_SIZE         32

/** 对码固定信道 */
#define PAIR_CHANNEL            2402

/** 默认地址 (进入对码时双方均在此地址上收发) */
#define PAIR_BROADCAST_L        0xCCCCCCCCu
#define PAIR_BROADCAST_H        0xCCu

/** 帧命令字 */
#define PAIR_CMD_ADDR           0x01    /**< 地址数据包 (发射端-->接收端, 默认地址, 载荷=新地址) */
#define PAIR_CMD_ACK            0x02    /**< 应答     (接收端-->发射端, 确认收到地址包/数据包) */
#define PAIR_CMD_GO             0x03    /**< 新地址数据包 (发射端-->接收端, 新地址, 二次握手) */

/** 帧布局: [0]=0xAA [1]=0x55 [2]=CMD
 *          [3]=新地址高8bit  [4..7]=新地址低32bit(大端)
 *          [8..23]=RUID(16B) [24..30]=0x00 [31]=XOR校验 (前31字节) */

/* ========================================================================
 *                             时序参数
 * ======================================================================== */

/** 单轮等待接收端应答的最长时间 (ms) */
#define PAIR_ACK_WAIT_MS        150

/** 阶段1 每轮重试间隔 (ms) */
#define PAIR_REQ_INTERVAL_MS    300

/** 阶段1 最大尝试轮数 (约 20*450ms ≈ 9s) */
#define PAIR_MAX_ATTEMPT        20

/** 阶段2 新地址数据包重试次数 */
#define PAIR_GO_RETRY_MAX       5

/** 接收端: 进入对码后的总超时窗口 (ms)，超时后回退旧地址/结束 */
#define PAIR_RX_WINDOW_MS       30000

/* ========================================================================
 *                            帧工具函数 (inline)
 * ======================================================================== */

/** 计算协议帧校验字节 (前 31 字节 XOR) */
static inline uint8_t pair_frame_checksum(const uint8_t *f)
{
    uint8_t sum = 0;
    for (uint8_t i = 0; i < PAIR_FRAME_SIZE - 1; i++) {
        sum ^= f[i];
    }
    return sum;
}

/** 校验协议帧：帧头 + 命令字 + 校验字节 */
static inline bool pair_frame_valid(const uint8_t *f, uint8_t cmd)
{
    return (f[0] == 0xAA && f[1] == 0x55 && f[2] == cmd &&
            pair_frame_checksum(f) == f[31]);
}

/**
 * @brief  构造协议帧 (ruid/addr 均可为 NULL，对应段填 0)
 * @param  addr_l 新地址低 32bit (大端写入 [4..7])
 * @param  addr_h 新地址高 8bit ([3])
 */
static inline void pair_frame_init(uint8_t *f, uint8_t cmd,
                                   const uint8_t *ruid,
                                   uint32_t addr_l, uint8_t addr_h)
{
    memset(f, 0, PAIR_FRAME_SIZE);
    f[0] = 0xAA;
    f[1] = 0x55;
    f[2] = cmd;
    f[3] = addr_h;
    f[4] = (uint8_t)(addr_l >> 24);
    f[5] = (uint8_t)(addr_l >> 16);
    f[6] = (uint8_t)(addr_l >> 8);
    f[7] = (uint8_t)addr_l;
    if (ruid != NULL) {
        memcpy(&f[8], ruid, 16);
    }
    f[31] = pair_frame_checksum(f);
}

/* ========================================================================
 *                         通信地址派生 (两端算法必须一致)
 * ======================================================================== */

/**
 * @brief  由 16 字节 Flash RUID 派生本机 40bit 通信地址
 * @note   采用 FNV-1a 散列，同一 RUID 永远得到同一地址；
 *         不同 RUID 碰撞概率 ~2^-40，并单独规避默认地址 0xCCCCCCCCCC。
 */
static inline void pair_addr_from_ruid(const uint8_t *ruid,
                                       uint32_t *addr_l, uint8_t *addr_h)
{
    uint32_t h = 2166136261u;
    for (uint8_t i = 0; i < 16; i++) {
        h ^= ruid[i];
        h *= 16777619u;
    }
    uint8_t hb = (uint8_t)((h >> 24) ^ (h >> 16) ^ (h >> 8) ^ h) ^ 0x53u;
    if ((h == PAIR_BROADCAST_L) && (hb == PAIR_BROADCAST_H)) {
        hb ^= 0x80u;   /* 规避与默认地址冲突 */
    }
    *addr_l = h;
    *addr_h = hb;
}

/* ========================================================================
 *                             公开接口
 * ======================================================================== */

void Pair_Init(void);
bool Pair_IsPaired(void);
uint8_t Pair_Process(uint8_t *buf, uint16_t len);
void Pair_ProcessTicks(void);

#endif /* __PAIRING_H__ */
