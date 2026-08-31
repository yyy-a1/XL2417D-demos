#include "main.h"
#include <stdio.h>
#include "XL24xx_rf_2_4g.h"
#include "userapp.h"
#include "key.h"
#include "led.h"
#include "User_TIM0.h"
#include "Pairing.h"


/* ========================================================================
 *                           RF 发包函数
 * ======================================================================== */

void Send_program(void)
{
    static uint8_t data[64] =
    {
        '0', '1', '2', '3', '4',
        '5', '6', '7', '8', '9',
        'A', 'B', 'C', 'D', 'E',
        'F', 'G', 'H', 'I', 'J',
        'K', 'L', 'M', 'N', 'O',
        'P', 'Q', 'R', 'S', 'T',
        'U', 'V'
    };
    uint8_t cnt = 3;
    while (cnt--)
    {
        delay_ms(50);
        rf_tx_event(data, 32);
    }
}

/* ========================================================================
 *                           按键事件回调
 * ======================================================================== */

static void on_key_event(uint8_t key_id, KeyEventType_t event, uint32_t duration_ms)
{
    switch (event) {
    case KEY_EVENT_SHORT_PRESS:		//短按: 发送数据
		LED_ON();
        printf("Key %d short (%lu ms) -> Send\r\n", key_id, duration_ms);
        Send_program();//发射数据
        printf("Send OK\r\n");
        LED_OFF();
        break;
	
    case KEY_EVENT_LONG_PRESS:		//长按: 进入对码
        LED_ON();
        printf("Key %d long (%lu ms) -> Pairing\r\n", key_id, duration_ms);
        if (Pairring()) {
            printf("Pairing success\r\n");
        } else {
            printf("Pairing failed\r\n");
        }
        LED_OFF();
        break;

    case KEY_EVENT_RELEASE:			//长按释放
        printf("Key %d release (%lu ms)\r\n", key_id, duration_ms);
        break;
    }
}

/* ========================================================================
 *                           时钟与外设初始化
 * ======================================================================== */

void clock_init(void)
{
    CLOCK_InitCfg_t clock_cfg;
    clock_cfg.hfclk_src = CLOCK_HFCLK_SRC_XTAL;
    clock_cfg.hfclk_in  = CLOCK_HFCLK_IN_32M;
    clock_cfg.lfclk_src = CLOCK_LFCLK_SRC_RC;
    clock_cfg.lfclk_in  = CLOCK_LFCLK_IN_32K;
    xl_clock_init_cfg(&clock_cfg);

    SysTick_Config(xl_clock_hfclk_in_get() / 100);
    SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;
}

void app_uart_init(void)
{
    GPIO_InitCfg_t gpio_cfg = {0};

    gpio_cfg.Mux            = GPIO_Mux0;
    gpio_cfg.Pull           = GPIO_PULLUP;
    gpio_cfg.Int            = NOT_INT;
    gpio_cfg.FunSel         = UART0_TX;

    gpio_cfg.Pin            = GPIO_18;
    gpio_cfg.Dir            = GPIO_DIR_OUTPUT;
    xl_gpio_init(&gpio_cfg);

    gpio_cfg.FunSel = UART0_RX;
    gpio_cfg.Pin    = GPIO_19;
    gpio_cfg.Dir    = GPIO_DIR_INPUT;
    xl_gpio_init(&gpio_cfg);

    UART_InitCfg_t uart_cfg = {0};
    uart_cfg.Parity              = UART_PARITY_DISABLE;
    uart_cfg.StopBits            = UART_STOP_1_BITS;
    uart_cfg.WordLength          = UART_DATA_8_BITS;
    uart_cfg.BaudRate            = UART_BAUDRATE_115200;
    uart_cfg.HardwareFlowControl = UART_HWFC_DISABLE;

    xl_uart_init(UART0_IDX, &uart_cfg);
}

/* ========================================================================
 *                              主函数
 * ======================================================================== */

int main(void)
{
    /* ---- 平台初始化 ---- */
    clock_init();
    app_uart_init();
    rf24g_init();
    rf_switch_mode(TX_MODE, 2402);
    Pair_LocalAddressInit();    /* 本机地址: RUID 派生, 每次上电固定 */

    /* ---- 外设初始化 ---- */
    Key_Init();
    Key_RegisterCallback(on_key_event, KEY_ALL_ID);  /* 注册全局回调 */
    LED_Init();
    User_TIM0_init();

    printf("=== XL24xx Remote TX Demo ===\r\n");

    /* ---- 上一次扫描时刻 (用于 10ms 分频) ---- */
    uint32_t last_scan_tick = 0;

    while (1)
    {
        /* 10ms 周期按键扫描 (uint32 减法天然处理回绕) */
        if ((gTmrCnt - last_scan_tick) >= KEY_SCAN_PERIOD_MS) {
            last_scan_tick = gTmrCnt;
            Key_Scan();
        }

        /* 其他后台任务可在此扩展 */
    }
}
