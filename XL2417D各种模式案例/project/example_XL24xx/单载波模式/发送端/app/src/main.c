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

/*------------------------------------------------------------------------------------
                                          Macros
  -------------------------------------------------------------------------------------*/
/* SETUP_RF 寄存器 bit 0 置位后进入单载波模式，硬件旁路 GFSK 调制路径 */
#define RF_SINGLE           0x01


bool rf_tx_timer_flag        = false;
bool rf_trx_rx_timerout_flag = false;

uint32_t rx_cnt              = 0;
uint32_t tx_cnt              = 0;
uint8_t tx_buff[32]         = {0};
uint8_t rx_buff[128]         = {0};

//uint8_t recv_len           = 0;
//uint8_t recv_buf[BUFF_LEN] = {0};
bool rf_send_timer_flag    = false;
//bool rf24g_handler_flag    = false;

uint8_t TimeIrqStart = 0;
uint8_t gLoopTime;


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

void KEY_init(void)
{
    GPIO_InitCfg_t gpio_cfg = {0};

    gpio_cfg.Mux            = GPIO_Mux0;
    gpio_cfg.Pull           = GPIO_PULLUP;
    gpio_cfg.Int            = NOT_INT;

    gpio_cfg.Pin            = GPIO_2;
    gpio_cfg.Dir            = GPIO_DIR_INPUT;
	xl_gpio_write_pin(GPIO_2,GPIO_PIN_SET);
    xl_gpio_init(&gpio_cfg);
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




/*
 * 单载波（CW）初始化
 *
 * 常规 GFSK 发射：数据比特 → 高斯滤波 → VCO 频偏调制 → PA
 * 单载波模式：关闭调制，VCO 始终输出 PLL 锁定的单一频率
 *
 * 对比：
 *   正常模式 = 有数据才有载波，频谱随时间隙跳变
 *   单载波   = 持续输出未调制正弦波，频谱上为一根稳定谱线
 */
static void rf_single_init_inline(void)
{
    /* 射频调制解调器时钟与电源初始化 */
    rf24g_modem_init();

    /* 基础 RF 参数配置（AGC、LNA 偏置、PLL 等） */
    rf24g_config();

    /*
     * TXPROC_CFG — 发送处理配置寄存器
     * 控制 VCO 调制灵敏度/频偏大小。
     * 常规发射时非零，数据 0/1 使 VCO 偏离中心频率 ±Δf。
     * 置零后调制输入始终为 0，VCO 无频偏，输出纯载波。
     */
    xl_RF_2_4G->TXPROC_CFG = 0x00;

    /*
     * SETUP_RF — 速率与模式寄存器
     * 低 6 位原本定义数据速率（1M/2M/250k/125k）。
     * bit 0（RF_SINGLE）是单载波标志位：
     * 硬件检测到 bit0=1 后强制旁路调制路径，
     * 速率字段（bit 5:1）此时不起作用。
     */
    set_rf_DR(XINCX_RF_TRANS_RATE | RF_SINGLE);

    /*
     * CFG_TOP — 顶层配置寄存器（含 CE 使能、TX/RX 模式）
     * 0x298272 对应芯片手册的单载波专用配置：
     *   bit 14 (CE) = 1，自动使能发射
     *   bit 13:12   = 10（TX 模式）
     *   其余位为内部 LDO 电压/偏置配置
     */
    xl_RF_2_4G->CFG_TOP = 0x298272;

    /* 设置发射功率（由 rf_config.h 中 XINCX_POWER 决定） */
    set_rf_power(XINCX_POWER);
}

uint8_t key_scan(void)
{
    if(xl_gpio_read_pin(GPIO_2) == 0)
    {
        delay_ms(50);
        if(xl_gpio_read_pin(GPIO_2) == 0)
        {
            while(xl_gpio_read_pin(GPIO_2) == 0);
            delay_ms(50);
            return 1;
        }
    }
    return 0;
}

int main(void)
{
	//初始化系统时钟
    clock_init();
	app_uart_init();
	KEY_init();

	//初始化单载波模式 (CW模式，连续未调制载波)
    rf_single_init_inline();

	//设置载波频率 2402MHz
	rf_set_channel(2402);
	
	printf("power:13dbm\r\n");
	set_rf_power(0x00036);

	//持续输出单载波
	uint8_t AA = 0;
	while(1)
	{
		if(key_scan())
		{
			AA = AA+1;
			if(AA == 1)
			{
				printf("power:3dbm\r\n");
				set_rf_power(0x00008);
			}
			if(AA == 2)
			{	
				AA = 0;
				printf("power:13dbm\r\n");
				set_rf_power(0x00036 );
			}

		}
	}
}
