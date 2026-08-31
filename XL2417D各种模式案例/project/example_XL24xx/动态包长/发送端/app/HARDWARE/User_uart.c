#include "user_uart.h"

#define UART0_BUFFER_LEN   128

typedef struct
{
    uint8_t r_buff[26];
    uint8_t w_buff[26];
    uint8_t r_len;
    bool rx_done;
} uart_user_t;

uint8_t uart0_buff[UART0_BUFFER_LEN];
uart_user_t uart_user_ctl;
ring_buffer_t uart0_ring_buff;


void uart_receive_cb(uint8_t *buff, uint16_t len)
{

        
    
}




void User_Uart_Init(void)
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
	
	
	ring_buffer_create(&uart0_ring_buff, uart0_buff, UART0_BUFFER_LEN);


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

