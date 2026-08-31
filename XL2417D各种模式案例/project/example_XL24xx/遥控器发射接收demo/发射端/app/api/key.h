#ifndef __KEY_H__
#define __KEY_H__

#include <stdint.h>
#include <stdbool.h>

/* ========================================================================
 *                         硬件配置区 (用户可修改)
 * ======================================================================== */

/** 按键通道总数 */
#define KEY_NUM              4

/** 消抖确认次数 (连续 N 次采样一致即有效，N 次 × 10ms = 消抖时间) */
#define KEY_DEBOUNCE_CNT     3

/** 扫描周期 (ms)，需与主循环中 Key_Scan() 调用间隔一致 */
#define KEY_SCAN_PERIOD_MS   10

/** 长按判定阈值 (ms) */
#define KEY_LONG_PRESS_MS    500

/** GPIO 引脚映射表 */
#define KEY1_PIN    GPIO_0
#define KEY2_PIN    GPIO_9
#define KEY3_PIN    GPIO_10
#define KEY4_PIN    GPIO_2

/* ========================================================================
 *                             类型定义
 * ======================================================================== */

/** 按键事件类型 */
typedef enum {
    KEY_EVENT_SHORT_PRESS = 0,  /**< 短按：按下 < 500ms 后释放时触发 */
    KEY_EVENT_LONG_PRESS  = 1,  /**< 长按：按下 ≥ 500ms 时立即触发 */
    KEY_EVENT_RELEASE     = 2,  /**< 释放：按键弹起消抖完成时触发 */
} KeyEventType_t;

/**
 * @brief 按键事件回调函数原型
 * @param key_id      触发事件的按键编号 (0 ~ KEY_NUM-1)
 * @param event       事件类型 @see KeyEventType_t
 * @param duration_ms 按下持续时间 (ms)，RELEASE 事件时为释放前的完整按下时长
 */
typedef void (*KeyEventCallback_t)(uint8_t key_id,
                                   KeyEventType_t event,
                                   uint32_t duration_ms);

/** 全局回调标识 — 注册时传此值表示接收所有按键事件 */
#define KEY_ALL_ID   0xFF

/* ========================================================================
 *                             公开接口
 * ======================================================================== */

/**
 * @brief  多路按键模块初始化
 * @note   配置所有按键 GPIO 为上拉输入，初始化内部状态机
 *         应在 clock_init() 之后、主循环之前调用
 */
void Key_Init(void);

/**
 * @brief  按键扫描主函数
 * @note   每 10ms 在主循环中调用一次
 *         → 遍历所有通道 → 读取 GPIO → 消抖状态机 → 事件判定 → 回调分发
 */
void Key_Scan(void);

/**
 * @brief  读取指定按键消抖后的稳定状态
 * @param  key_id  按键编号 (0 ~ KEY_NUM-1)
 * @return true   按键按下
 *         false  按键释放
 */
bool Key_ReadState(uint8_t key_id);

/**
 * @brief  获取按键当前已按下的持续时间
 * @param  key_id  按键编号
 * @return 持续时间 (ms)；若当前未按下返回 0
 */
uint32_t Key_GetPressDuration(uint8_t key_id);

/**
 * @brief  注册按键事件回调
 * @param  cb      回调函数指针，传 NULL 表示注销
 * @param  key_id  目标按键编号 (0 ~ KEY_NUM-1)，或 KEY_ALL_ID 注册全局回调
 * @note   每键独立回调优先级高于全局回调：
 *         若某键注册了专用回调，仅调用专用回调，不调用全局回调
 *         若未注册专用回调但注册了全局回调，则调用全局回调
 *         两者均未注册，事件直接丢弃
 */
void Key_RegisterCallback(KeyEventCallback_t cb, uint8_t key_id);

#endif /* __KEY_H__ */
