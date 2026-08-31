/*!
 * \file      main.c
 *
 * \brief     Target main implementation
 *
 * \copyright Revised BSD License, see section \ref LICENSE.
 *
 *
 *
 *
 *
 * \author     深圳市芯岭技术有限公司
 *
 * \author     ( xinlinggo.com )
 */

/*-----------------------------------------------------------------------------------
                                   INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "main.h"
#include "userapp.h"
#include "TypeDefine.h"
#include "pwr.h"
#include "rf_config.h"

void gpio_intr_callback(uint64_t intr_sta);

bool rf_tx_timer_flag        = false;
bool rf_trx_rx_timerout_flag = false;

uint32_t rx_cnt              = 0;
uint32_t tx_cnt              = 0;
uint8_t tx_buff[32]         = {0};
uint8_t rx_buff[128]         = {0};



uint8_t gpio_intr_flag = false;
uint64_t intr_val = 0;
#define  KEY1_PIN                  GPIO_2
/*------------------------------------------------------------------------------------
                                     Func Prototype
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                        Functions
 -------------------------------------------------------------------------------------*/

void clock_init(void)
{
    CLOCK_InitCfg_t clock_cfg;
    clock_cfg.hfclk_src = CLOCK_HFCLK_SRC_XTAL;
    clock_cfg.hfclk_in  = CLOCK_HFCLK_IN_32M;
    clock_cb.lfclk_src = CLOCK_LFCLK_SRC_RC;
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

    UART_InitCfg_t uart_cfg      = {0};

    uart_cfg.Parity              = UART_PARITY_DISABLE;
    uart_cfg.StopBits            = UART_STOP_1_BITS;
    uart_cfg.WordLength          = UART_DATA_8_BITS;
    uart_cfg.BaudRate            = UART_BAUDRATE_115200;
    uart_cfg.HardwareFlowControl = UART_HWFC_DISABLE;

    xl_uart_init(UART0_IDX, &uart_cfg);
}

void Send_data(void)
{
	static uint8_t tx_data[32] = 
	{
		'0', '1', '2', '3', '4',
		'5', '6', '7', '8', '9',
		'A', 'B', 'C', 'D', 'E',
		'F', 'G', 'H', 'I', 'J',
		'K', 'L', 'M', 'N', 'O',
		'P', 'Q', 'R', 'S', 'T',
		'U', 'V'                        
	};
	
    rf_tx_event(tx_data, XINCX_2_4G_PIPE0_LEN);
	printf("send_ok\n");
    delay_ms(5);
}

void Receiv_Data(void)
{
    //接收数据
    uint8_t len = rf_rx_event(rx_buff);
    
    if (len != 0) 
	{
        CE_CTL_LOW;
		printf("len: %d\n",len);
		printf("rx_buff: %s\n",rx_buff);
        //清空缓冲区
        memset(rx_buff, 0, len);
		
        //重新进入接收模式
        CE_CTL_HIGH;
    }

}

void key_init(void)
{
    GPIO_InitCfg_t  GPIO_InitCfg = { 0 };

    GPIO_InitCfg.Mux    = GPIO_Mux0;
    GPIO_InitCfg.FunSel = GPIO_Dx;
    GPIO_InitCfg.Pull   = GPIO_PULLUP;

    // Board Key1 Initialization
    GPIO_InitCfg.Dir    = GPIO_DIR_INPUT;
    GPIO_InitCfg.Int    = FAIL_EDGE_INT;
    GPIO_InitCfg.Pin    = KEY1_PIN;
    xl_gpio_init(&GPIO_InitCfg);

    // Gpio NVIC Enable
    NVIC_EnableIRQ(GPIO_IRQn);

}


int main(void)
{
	//初始化系统时钟
    clock_init();

	//初始化串口
    app_uart_init();
	
	//初始化按键
	key_init();

	//初始化2.4G
    rf24g_init();

	//切换到收发一体模式，频道2402MHz
	rf_switch_mode(RX_MODE, 2402);


		while(1) 
		{
			//接收数据
			Receiv_Data();
			
			//无消抖按键触发
			if(gpio_intr_flag == true)
			{
				CE_CTL_LOW;
				rf_switch_mode(TX_MODE, 2402);
				//发送数据
				Send_data();
				gpio_intr_flag = false;
				rf_switch_mode(RX_MODE, 2402);
				CE_CTL_HIGH;
			}

		}
}

__RAM_CODE void gpio_intr_callback(uint64_t intr_sta)
{
    intr_val = intr_sta;
    gpio_intr_flag = true;
}
