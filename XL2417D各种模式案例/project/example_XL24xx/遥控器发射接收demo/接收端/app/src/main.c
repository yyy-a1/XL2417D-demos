#include "main.h"
#include "XL24xx_rf_2_4g.h"
#include "TypeDefine.h"
#include "USERAPP.h"
#include "User_TIM0.h"
#include "Pairing.h"
#include <string.h>

void NoSignalHandler(void);
extern void rf_switch_mode(uint8_t mode, uint16_t channel);


uint8_t rx_buff[128] = {0};

void LED_init(void)
{
    GPIO_InitCfg_t gpio_cfg = {0};

    gpio_cfg.Mux            = GPIO_Mux0;
    gpio_cfg.Pull           = GPIO_PULLUP;
    gpio_cfg.Int            = NOT_INT;

    gpio_cfg.Pin            = GPIO_1;
    gpio_cfg.Dir            = GPIO_DIR_OUTPUT;
	xl_gpio_write_pin(GPIO_1,GPIO_PIN_SET);
    xl_gpio_init(&gpio_cfg);
}

void clock_init(void)
{
    CLOCK_InitCfg_t clock_cfg;
    clock_cfg.hfclk_src = CLOCK_HFCLK_SRC_XTAL;
    clock_cfg.hfclk_in  = CLOCK_HFCLK_IN_32M;
    clock_cfg.lfclk_src = CLOCK_LFCLK_SRC_RC;
    clock_cfg.lfclk_in = CLOCK_LFCLK_IN_32K;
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

void main_loop(void)
{
    /* 对码状态机周期任务 (确认超时回退) */
    Pair_ProcessTicks();

    /* 接收数据 */
    uint16_t len = rf_rx_event(rx_buff);

    if (len != 0)
    {
        /* ---- debug: 原始帧 dump + 当前监听地址 ---- */
        printf("RX len=%d addr=%02X%08X\r\n rx_buff = ",
               len,
               (unsigned)(xl_RF_2_4G->RX_ADDR_P0_H & 0xFF),
               (unsigned)xl_RF_2_4G->RX_ADDR_P0_L);
        for (uint16_t i = 0; i < len; i++) {
            printf("%02X", rx_buff[i]);
        }
        printf("\r\n");

        /* 对码协议帧由协议层处理 */
        if (Pair_Process(rx_buff, len)) {
            memset(rx_buff, 0, sizeof(rx_buff));
            return;
        }

        /* 普通数据帧 */
		xl_gpio_toggle_pin(GPIO_1);
		printf("rx_buff: %s\n",rx_buff);
        //清空接收缓冲区
        memset(rx_buff, 0, sizeof(rx_buff));
    }
}

int main(void)
{
    clock_init();
    app_uart_init();
    rf24g_init();
    rf_switch_mode(RX_MODE, 2402);

	LED_init();
    Pair_Init();        /* 先读 Flash 对码记录 (期间 SSI0 会被复位, 必须无中断) */
    User_TIM0_init();   /* flash 读取完成后再开 1ms 定时器中断 */

    printf("=== XL24xx Remote RX Demo ===\r\n");

    while (1)
    {
        main_loop();
    }
}
