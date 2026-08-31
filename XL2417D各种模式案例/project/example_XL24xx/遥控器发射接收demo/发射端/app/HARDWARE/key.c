/**
 * @file    key.c
 * @brief   多路独立按键驱动 — 周期轮询 / 软件消抖 / 短按·长按·释放识别
 * @note    依赖 TIMER0 的全局计数器 gTmrCnt 作为时基 (1ms 分辨率)
 */

#include "main.h"
#include "key.h"
#include "xl_drv_gpio.h"
#include "User_TIM0.h"

/* ========================================================================
 *                           内部常量
 * ======================================================================== */

/** 所有按键 GPIO 引脚号 (按 key_id 索引) */
static const uint32_t g_key_pin_table[KEY_NUM] = {
    KEY1_PIN,
    KEY2_PIN,
    KEY3_PIN,
    KEY4_PIN,
};

/* ========================================================================
 *                           内部类型
 * ======================================================================== */

/** 按键状态机状态 */
enum {
    KEY_ST_IDLE          = 0,  /**< 释放态 (稳定)            */
    KEY_ST_DEBOUNCE_DOWN = 1,  /**< 按下消抖中               */
    KEY_ST_PRESSED       = 2,  /**< 按下态 (稳定)            */
    KEY_ST_DEBOUNCE_UP   = 3,  /**< 释放消抖中               */
};

/** 单键通道控制块 */
typedef struct {
    uint8_t  state;              /**< 当前状态机状态          */
    uint8_t  debounce_cnt;       /**< 消抖采样计数器 (1~3)   */
    uint32_t press_start_tick;   /**< 按下时刻 gTmrCnt 快照  */
    bool     long_press_reported;/**< 长按事件是否已上报      */
} KeyChannel_t;

/* ========================================================================
 *                           内部变量
 * ======================================================================== */

static KeyChannel_t        g_key_ch[KEY_NUM];        /**< 按键通道表           */
static KeyEventCallback_t  g_key_cb[KEY_NUM];        /**< 每键专用回调表        */
static KeyEventCallback_t  g_global_cb;              /**< 全局回调 (KEY_ALL_ID) */

/* ========================================================================
 *                           内部辅助
 * ======================================================================== */

/**
 * @brief  计算自 press_start_tick 到当前时刻的经过时间
 * @note   uint32_t 减法天然处理回绕，前提是单次按下不超过 ~49.7 天
 */
static inline uint32_t elapsed_ms(uint32_t start_tick)
{
    return gTmrCnt - start_tick;
}

/**
 * @brief  选择生效回调：单键专用 > 全局 > NULL
 */
static inline KeyEventCallback_t resolve_callback(uint8_t key_id)
{
    if (g_key_cb[key_id] != NULL) {
        return g_key_cb[key_id];
    }
    return g_global_cb;
}

/**
 * @brief  触发回调 (如果已注册)
 */
static void fire_event(uint8_t key_id, KeyEventType_t event, uint32_t duration_ms)
{
    KeyEventCallback_t cb = resolve_callback(key_id);
    if (cb != NULL) {
        cb(key_id, event, duration_ms);
    }
}

/* ========================================================================
 *                           公开接口
 * ======================================================================== */

/**
 * @brief  多路按键模块初始化
 */
void Key_Init(void)
{
    GPIO_InitCfg_t gpio_cfg = { 0 };

    gpio_cfg.Mux    = GPIO_Mux0;
    gpio_cfg.Dir    = GPIO_DIR_INPUT;
    gpio_cfg.Pull   = GPIO_PULLUP;
    gpio_cfg.Int    = NOT_INT;
    gpio_cfg.FunSel = GPIO_Dx;

    for (uint8_t i = 0; i < KEY_NUM; i++) {
        /* --- GPIO 硬件初始化 --- */
        gpio_cfg.Pin = g_key_pin_table[i];
        xl_gpio_init(&gpio_cfg);

        /* --- 软件状态初始化 --- */
        g_key_ch[i].state               = KEY_ST_IDLE;
        g_key_ch[i].debounce_cnt        = 0;
        g_key_ch[i].press_start_tick    = 0;
        g_key_ch[i].long_press_reported = false;

        g_key_cb[i] = NULL;
    }

    g_global_cb = NULL;
}

/**
 * @brief  按键扫描主函数 (每 10ms 调用一次)
 */
void Key_Scan(void)
{
    for (uint8_t id = 0; id < KEY_NUM; id++) {
        KeyChannel_t *ch = &g_key_ch[id];

        /* 读取当前 GPIO 电平：0=按下, 1=释放 */
        uint8_t raw = (xl_gpio_read_pin(g_key_pin_table[id]) == GPIO_PIN_RESET) ? 0 : 1;

        switch (ch->state) {

        /* ---- 释放态 ---- */
        case KEY_ST_IDLE:
            if (raw == 0) {
                ch->state         = KEY_ST_DEBOUNCE_DOWN;
                ch->debounce_cnt  = 1;
            }
            break;

        /* ---- 按下消抖中 ---- */
        case KEY_ST_DEBOUNCE_DOWN:
            if (raw == 0) {
                ch->debounce_cnt++;
                if (ch->debounce_cnt >= KEY_DEBOUNCE_CNT) {
                    /* 消抖完成 → 确认按下 */
                    ch->state               = KEY_ST_PRESSED;
                    ch->press_start_tick     = gTmrCnt;
                    ch->long_press_reported  = false;
                }
            } else {
                /* 抖动回退 */
                ch->state = KEY_ST_IDLE;
            }
            break;

        /* ---- 按下态 ---- */
        case KEY_ST_PRESSED:
            if (raw == 0) {
                /* 仍在按下：检查长按阈值 */
                if (!ch->long_press_reported) {
                    if (elapsed_ms(ch->press_start_tick) >= KEY_LONG_PRESS_MS) {
                        ch->long_press_reported = true;
                        fire_event(id, KEY_EVENT_LONG_PRESS,
                                   elapsed_ms(ch->press_start_tick));
                    }
                }
            } else {
                /* 检测到释放 → 进入释放消抖 */
                ch->state        = KEY_ST_DEBOUNCE_UP;
                ch->debounce_cnt = 1;
            }
            break;

        /* ---- 释放消抖中 ---- */
        case KEY_ST_DEBOUNCE_UP:
            if (raw == 1) {
                ch->debounce_cnt++;
                if (ch->debounce_cnt >= KEY_DEBOUNCE_CNT) {
                    /* 消抖完成 → 确认释放 */
                    uint32_t dur = elapsed_ms(ch->press_start_tick);

                    if (ch->long_press_reported) {
                        /* 长按后释放 → RELEASE 事件 */
                        fire_event(id, KEY_EVENT_RELEASE, dur);
                    } else {
                        /* 短按释放 → SHORT_PRESS 事件 */
                        fire_event(id, KEY_EVENT_SHORT_PRESS, dur);
                    }

                    ch->state = KEY_ST_IDLE;
                }
            } else {
                /* 释放消抖期间又按下 → 回到按下态 */
                ch->state = KEY_ST_PRESSED;
            }
            break;

        default:
            /* 异常状态 → 复位到 IDLE */
            ch->state = KEY_ST_IDLE;
            break;
        }
    }
}

/**
 * @brief  读取按键消抖后稳定状态
 */
bool Key_ReadState(uint8_t key_id)
{
    if (key_id >= KEY_NUM) {
        return false;
    }
    return (g_key_ch[key_id].state == KEY_ST_PRESSED ||
            g_key_ch[key_id].state == KEY_ST_DEBOUNCE_UP);
}

/**
 * @brief  获取按键已按下持续时间 (ms)
 */
uint32_t Key_GetPressDuration(uint8_t key_id)
{
    if (key_id >= KEY_NUM) {
        return 0;
    }
    KeyChannel_t *ch = &g_key_ch[key_id];
    if (ch->state == KEY_ST_PRESSED || ch->state == KEY_ST_DEBOUNCE_UP) {
        return elapsed_ms(ch->press_start_tick);
    }
    return 0;
}

/**
 * @brief  注册按键事件回调
 */
void Key_RegisterCallback(KeyEventCallback_t cb, uint8_t key_id)
{
    if (key_id == KEY_ALL_ID) {
        g_global_cb = cb;
    } else if (key_id < KEY_NUM) {
        g_key_cb[key_id] = cb;
    }
}
