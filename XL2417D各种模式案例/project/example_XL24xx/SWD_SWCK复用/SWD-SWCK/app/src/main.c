/*!
 * \file      main.c
 *
 * \brief     Target main implementation
 *
 * \author    深圳市芯岭技术有限公司
 */


#include "main.h"
#include "XL24xx_rf_2_4g.h"  
#include "TypeDefine.h"



void NoSignalHandler(void);

extern void rf_switch_mode(uint8_t mode, uint16_t channel);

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








void SWD_Init(void)
{
	GPIO_InitCfg_t GPIO_InitCfg = {0};// 初始化配置结构体
	
	
	GPIO_InitCfg.Mux = GPIO_Mux1;	// 复用1为GPIO功能
	GPIO_InitCfg.FunSel = GPIO_Dx;	// 选择GPIO功能
	GPIO_InitCfg.Pull = GPIO_PULLUP;// 启用上拉电阻
	
	GPIO_InitCfg.Dir	= GPIO_DIR_OUTPUT;  	//输出模式
	GPIO_InitCfg.Int	= NOT_INT;
	GPIO_InitCfg.Pin	= GPIO_13;		
	
	xl_gpio_init(&GPIO_InitCfg);			// 执行初始化
}

void SWCK_Init(void)
{
	GPIO_InitCfg_t GPIO_InitCfg = {0};// 初始化配置结构体
	
	
	GPIO_InitCfg.Mux = GPIO_Mux1;	// 复用1为GPIO功能
	GPIO_InitCfg.FunSel = GPIO_Dx;	// 选择GPIO功能
	GPIO_InitCfg.Pull = GPIO_PULLUP;// 启用上拉电阻
	
	GPIO_InitCfg.Dir	= GPIO_DIR_OUTPUT;  	//输出模式
	GPIO_InitCfg.Int	= NOT_INT;
	GPIO_InitCfg.Pin	= GPIO_12;		
	
	xl_gpio_init(&GPIO_InitCfg);			// 执行初始化
}







int main(void)
{
    // Initialize system
    clock_init();
    app_uart_init();
	
	SWCK_Init();
    SWD_Init();

    while (1) 
	{
		xl_gpio_toggle_pin(GPIO_12);
		xl_gpio_toggle_pin(GPIO_13);
		delay_ms(1000);
		
		

    }
}

