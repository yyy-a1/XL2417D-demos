#include "User_TIM0.h"
#include "xl_drv_timer.h"

volatile uint32_t gTmrCnt;

void User_TIM0_init(void)
{
	//定时周期  1ms
	uint32_t us = 1000 * 1;

	// 定时器初始化结构体
	Timer_InitCfg_t timer_cfg;

	// 设置定时器时钟源为32KHz
	timer_cfg.timer_src_clk = TIMER_CLK_SRC_32K;
	// 时钟分频系数 16MHzOr16K, 实际计数频率为 32KHz/16 = 2KHz? (按 SDK 配置的 1ms 周期)
	timer_cfg.timer_div_clk = TIMER_DIV_CLK_16MHzOr16K;
	// 循环模式：溢出自动重装载
	timer_cfg.timer_mode = TIMER_MODE_CYCLE;

	// 初始化 TIMER0
	xl_timer_init(TIMER0_IDX, &timer_cfg);
	// 定时值为 1ms
	xl_timer_set_value(TIMER0_IDX, us);
	// 启动定时器 0 (启动后自动使能中断)
	xl_timer_start(TIMER0_IDX);
}

void timer0_callback(void *context)
{
	gTmrCnt++;
}
