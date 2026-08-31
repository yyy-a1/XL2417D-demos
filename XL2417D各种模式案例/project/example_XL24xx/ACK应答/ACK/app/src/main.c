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


uint32_t rx_cnt = 0;
uint32_t tx_cnt = 0;
uint8_t rx_buff[128] = {0}; 
uint8_t tx_buff[128] = {0};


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

uint8_t rf_data_config(uint8_t *buff, uint16_t len)
{
    if (len == 0) {
        return FAIL;
    }

    for (uint8_t i = 0; i < len; i++) {
        buff[i] = i;
    }
    return SUCCESS;
}

void rf_buff_info(uint8_t *buff, uint16_t len)
{
    for (uint8_t i = 0; i < len; i++)
        LOGI("%02x ", buff[i]);
    LOGI("\r\n");
}

void loop_tx()//发射
{
    tx_buff[0] = tx_cnt;
    tx_stat    = rf_tx_event(tx_buff, BUFF_LEN);
		if (tx_stat == TX_DATA_OK) 
		{
        LOGI("yes ack txshuzi:%d\n", tx_buff[0]);
        rf_wr_cmd(FLUSH_RX);
    } 
		else if (tx_stat == TX_RETRANS_MAX) 
		{
        LOGI("no ack\n");
    }
		tx_cnt += 1;
    LOGI("tx_cnt:%d\n", tx_cnt);
    delay_ms(100);
}

void loop_rx()//接收
{
	uint8_t len = rf_rx_event(rx_buff);
    /* Receiving end polling data processing */
    if (len != 0) 
		{
        /* Entering standby mode */
        CE_CTL_LOW;
        /* Receive Count */
        rx_cnt += 1;
        // rf_buff_info(rx_buff, len);
				uint8_t received_num = rx_buff[0];
				LOGI("rx: %d, len: %d, rxshuzi: %d\n", rx_cnt, len, received_num);
        /* Receive read data buffer reset */
        memset(rx_buff, 0, len);
        len = 0;
        /* Entering the receiver */
        CE_CTL_HIGH;
    }
}


/*发射端：1.TX_MODE
					2.loop_tx();

  接收端：1.RX_MODE
					2.loop_rx();
*/
int main(void)
{
    clock_init();
    app_uart_init();    
    rf24g_init();
		xl_RF_2_4G->EN_AA = 0x01;
    xl_RF_2_4G->EN_RXADDR = 0x01;
    rf_switch_mode(TX_MODE, XINCX_2_4G_CHANNEL);//发射模式
    while (1) 
		{
			loop_tx();//发射
			//loop_rx();
    }
}

