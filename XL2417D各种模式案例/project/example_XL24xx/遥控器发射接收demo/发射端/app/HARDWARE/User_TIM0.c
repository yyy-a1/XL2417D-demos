#include "User_TIM0.h"
#include "xl_drv_timer.h"

volatile uint32_t gTmrCnt;

void User_TIM0_init(void)
{
	uint32_t us = 1000 * 1;
	Timer_InitCfg_t timer_cfg;

	timer_cfg.timer_src_clk = TIMER_CLK_SRC_32K;
	timer_cfg.timer_div_clk = TIMER_DIV_CLK_16MHzOr16K;
	timer_cfg.timer_mode = TIMER_MODE_CYCLE;

	xl_timer_init(TIMER0_IDX, &timer_cfg);
	xl_timer_set_value(TIMER0_IDX, us);
	xl_timer_start(TIMER0_IDX);
}

void timer0_callback(void *context)
{
	gTmrCnt++;
}

