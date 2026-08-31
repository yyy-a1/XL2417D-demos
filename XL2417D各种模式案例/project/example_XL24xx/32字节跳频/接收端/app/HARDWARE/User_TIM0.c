#include "User_TIM0.h"
#include "xl_drv_timer.h"

uint8_t gTmrCnt;

void User_TIM0_init(void)
{
	//定时周期  1ms
	uint32_t us = 1000*1;
	
	// 定时器初始化配置结构体
	Timer_InitCfg_t timer_cfg;
	
	//timer_cfg.ticks = ;
	//配置定时器时钟源为32KHz
	timer_cfg.timer_src_clk = TIMER_CLK_SRC_32K;
	// 配置时钟分频系数（16分频，，32KHz/16=2KHz实际计数频率）
	timer_cfg.timer_div_clk = TIMER_DIV_CLK_16MHzOr16K;
	//配置定时器工作模式为循环模式（触发后自动重新计数，周期性工作）
	timer_cfg.timer_mode = TIMER_MODE_CYCLE;
	
	//初始化TIMER0
	xl_timer_init(TIMER0_IDX,&timer_cfg);
	//设置定时值为1ms
	xl_timer_set_value(TIMER0_IDX,us);
	//启动定时器0（驱动会自动使能中断)
	xl_timer_start(PWM_TIMER0_IDX);
}

void timer0_callback(void *context)
{
	gTmrCnt++;
}

