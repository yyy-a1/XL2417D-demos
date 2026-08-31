/*!
 * \file      main.c
 *
 * \brief     Target main implementation
 *
 * \author    深圳市芯岭技术有限公司
 */




/*
**********动态数据包模式**********
·使能动态数据长度
·开启长载荷功能
·打开动态通道
*********************************
*/

#include "main.h"
#include "XL24xx_rf_2_4g.h"  
#include "TypeDefine.h"
#include "User_TIM0.h"


uint32_t rx_cnt = 0;
uint8_t rx_buff[128] = {0};


uint8_t tx_buff[8]= {0};
uint8_t tx_buff1[128] = {0};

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









static void data_packet(void)
{
	for(int i = 0;i<sizeof(tx_buff);i++)
	{
		tx_buff[i] = i;
	}
	
	
	for(int i = 0;i<sizeof(tx_buff1);i++)
	{
		tx_buff1[i] = i;
	}

}



void Send_program(void)
{
	data_packet();

	//发送不同包长数据
	rf_tx_event(tx_buff,8);
	delay_ms(50);
	rf_tx_event(tx_buff1,128);
	
	//printf("send ok\n");
}




int main(void)
{
    // 初始化时钟
    clock_init();
	// 初始化串口
    app_uart_init();
	
    // 初始化2.4g
    rf24g_init();
    
    //设置为发送模式
    rf_switch_mode(TX_MODE, 2402);
    delay_ms(50);
    

    while (1) 
	{
		//发送不同包长数据
        Send_program();
		delay_ms(1000);	
    }
}

