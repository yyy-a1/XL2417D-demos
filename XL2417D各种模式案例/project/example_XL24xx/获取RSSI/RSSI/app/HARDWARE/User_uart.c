#include "main.h"
#include "uart_transparent.h"
#include "xl_drv_uart.h"
#include "XL24xx_rf_2_4g.h"
#include "USERAPP.h"	



void uart_receive_cb(uint8_t *buff, uint16_t len) 
{  
    static uint8_t rf_tx_buf[128] = {0};  			//静态缓冲区：存储累积的32字节数据
    static uint8_t rx_count = 0;  					// 计数器：记录已接收的字节数

    if (rx_count < 128) 
	{
        rf_tx_buf[rx_count++] = buff[0]; // 累计字节  
    }  


        rf_tx_event(rf_tx_buf, 32);  
        rx_count = 0;  
        memset(rf_tx_buf, 0, 32);   
}

/**
 * @brief       uart_transparent_mode
 * @details     串口初始化
 * @param       void
 * @retval      void
 */
void uart_transparent_mode(void)
{
  
    uint8_t uart_handle = UART0_IDX;

    // 初始化UART硬件
    if (uart_handle == UART0_IDX) 
	{
        // 配置UART0 GPIO引脚
        GPIO_InitCfg_t gpio_cfg = {0};

        gpio_cfg.Mux            = GPIO_Mux0;
        gpio_cfg.Pull           = GPIO_PULLUP;
        gpio_cfg.Int            = NOT_INT;

        gpio_cfg.Pin            = GPIO_18;
        gpio_cfg.Dir            = GPIO_DIR_OUTPUT;
        gpio_cfg.FunSel         = UART0_TX;
        xl_gpio_init(&gpio_cfg);

        gpio_cfg.Pin    = GPIO_19;
        gpio_cfg.Dir    = GPIO_DIR_INPUT;
        gpio_cfg.FunSel = UART0_RX;
        xl_gpio_init(&gpio_cfg);

        // 配置UART参数
        UART_InitCfg_t uart_cfg      = {0};

        uart_cfg.Parity              = UART_PARITY_DISABLE;
        uart_cfg.StopBits            = UART_TCR_STOP_1BITS;
        uart_cfg.WordLength          = UART_DATA_8_BITS;
        uart_cfg.BaudRate            = UART_BAUDRATE_115200;
        uart_cfg.HardwareFlowControl = UART_HWFC_DISABLE;

        xl_uart_init(uart_handle, &uart_cfg);
    }

    // 注册接收回调函数
    xl_uart_register_receive_cb(uart_receive_cb);
    
    // 启用接收中断
    xl_uart_enable_rx_it(uart_handle);
    
    // 启用NVIC中断
    if (uart_handle == UART0_IDX) 
	{
        NVIC_EnableIRQ(UART0_IRQn);
    }

}
