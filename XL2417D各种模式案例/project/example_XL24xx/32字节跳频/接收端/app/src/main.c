/*!
 * \file      main.c
 *
 * \brief     Target main implementation
 *
 * \author    深圳市芯岭技术有限公司
 */

/*-----------------------------------------------------------------------------------
                                   INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "main.h"
#include "XL24xx_rf_2_4g.h"  
#include "TypeDefine.h"
#include "User_TIM0.h"

/*------------------------------------------------------------------------------------
                                     Global Variables
 -------------------------------------------------------------------------------------*/
uint32_t rx_cnt = 0;
uint8_t rx_buff[128] = {0};


uint8_t data[16];
/*------------------------------------------------------------------------------------
                                        Functions

 -------------------------------------------------------------------------------------*/
void NoSignalHandler(void);

extern void rf_switch_mode(uint8_t mode, uint16_t channel);
/**
 * @brief       Clock Initialization
 ****************************************************************************************
 */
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

/**
 * @brief       UART Initialization
 ****************************************************************************************
 */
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
    //接收数据
    uint8_t len = rf_rx_event(rx_buff);
    
    if (len != 0) 
	{
        CE_CTL_LOW;
		
		printf("Channel: %d,rx_buff: %s\n", RX_gRFChnl,rx_buff);
        //清空缓冲区
        memset(rx_buff, 0, len);

        //重新进入接收模式
        CE_CTL_HIGH;
    }
	else//跳频
	{
		NoSignalHandler();
		CE_CTL_HIGH;
	}
}

void NoSignalHandler(void)
{
	//40ms触发跳频
	if(gTmrCnt > 40)
	{
		gTmrCnt = 0;
		reset_rf2_4g();		//复位
		rf24g_init();		//重新初始化
		set_rf_mode(RX_MODE);//设置模式为接收模式
		
		RFAPIChannelNext();	//跳频
		xl_RF_2_4G->STATUS = MASK_ALL_INTER;	//清除所有中断状态
		rf_wr_cmd(FLUSH_RX);	//清空接收FIFO
		rf_wr_cmd(FLUSH_TX);	//清空发送FIFO
	}
}




int main(void)
{
    //初始化时钟
    clock_init();
	//初始化串口
    app_uart_init();
    //初始化RF
    rf24g_init();
    //设置为接收模式
	set_rf_mode(RX_MODE);
	//初始化定时器0
	User_TIM0_init();
	


    while (1) 
	{
        main_loop();
    }
}

