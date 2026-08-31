// =========================================================================
// Created by NYIDE.
// User: Administrator
// Date: 3/31/2021
// Description:
// =========================================================================
#include "main.h"
#include "TypeDefine.h"
#include "USERAPP.h"	
#include "XL24xx_rf_2_4g.h"
#include "pwr.h"

uint8_t gkeydata;
uint8_t gkeystate;
uint8_t gKeyBuf;
uint8_t gPiddata;

uint8_t sKeyOld;
uint8_t sKeyDelay;
uint8_t gRecTime;
BYTE RFbuf;
BYTE RFbuf1;
uint8_t gLedPwm;
uint8_t gLedTmr;
uint8_t gLostTmr;
uint8_t gFreqCnt;
uint8_t gLostInterval;

uint8_t gRfBuffer[16];

uint8_t gTxid[3];
uint8_t gRxid[3];

uint8_t gRoll[6];

uint16_t gMatchTime;
/*****************************************************************************
* 函数名称：void IR_Out_Prc(void)
* 功能：   控制红外输出
* 输入参数：无
* 输出参数：无
* 返回参数：无 
******************************************************************************/	
void delayus(uint8_t UsTime)
{
	uint8_t i;
	for (i=0; i<UsTime; i++)
	{
		;
	}
}
/*****************************************************************************
* 函数名称：void IR_Out_Prc(void)
* 功能：   控制红外输出
* 输入参数：无
* 输出参数：无
* 返回参数：无 
******************************************************************************/	
void timer_init(uint8_t timer_id, uint32_t timer_cnt)
{
    LOGI("timer_init\r\n");

    uint32_t timerx_us = timer_cnt * 1000;
    Timer_InitCfg_t timer_cfg;

    timer_cfg.timer_src_clk = TIMER_CLK_SRC_32M_DIV;
    timer_cfg.timer_div_clk = TIMER_DIV_CLK_1MHzOr1K;
    timer_cfg.timer_mode    = TIMER_MODE_CYCLE;

    xl_timer_init(timer_id, &timer_cfg);
    xl_timer_set_value(timer_id, timerx_us);
    xl_timer_start(timer_id);
	
//		Timer_InitCfg_t timer_cfg;

//    timer_cfg.timer_src_clk = TIMER_CLK_SRC_32K;
//    timer_cfg.timer_div_clk = TIMER_DIV_CLK_32000Hz;
//    timer_cfg.timer_mode    = TIMER_MODE_SINGLE;

//    xl_timer_init(timer_id, &timer_cfg);
	
		NVIC_SetPriority(TIMER0_IRQn, 0);
		NVIC_DisableIRQ((IRQn_Type)(TIMER0_IRQn+timer_id));
}
/*****************************************************************************
* 函数名称：void IR_Out_Prc(void)
* 功能：   控制红外输出
* 输入参数：无
* 输出参数：无
* 返回参数：无 
******************************************************************************/	
void get_rollingcode(void)
{
	if(false == xl_unique_identification_read(gRoll))
	{
			uint8_t ruid[16];
			xl_fmc_spi_flash_ruid(ruid);
	//		LOGI("Flash RUID11:");
	//		for(inti=0;i<16;i++)
	//		{
	//			LOGI("%02x",ruid[i]);
	//		}
	//			LOGI("\n");
	//			LOGI("The chip does not have uniquethen use flash RuID\n");
			for(int i=0;i<6;i++)
			{
				gRoll[i] = 0;
			}
			
			for(int i=0;i<16;i++)
			{
				gRoll[i % 6] += ruid[i];
			}
	}
	gTxid[0] = gRoll[0] ^ gRoll[1];
	gTxid[1] = gRoll[2] ^ gRoll[3];
	gTxid[2] = gRoll[4] ^ gRoll[5];
}
/*****************************************************************************
* 函数名称：void IR_Out_Prc(void)
* 功能：   控制红外输出
* 输入参数：无
* 输出参数：无
* 返回参数：无 
******************************************************************************/	
void rf_switch_mode(uint8_t mode, uint16_t channel)
{
    CE_CTL_LOW;
    uint8_t rf_mode = 0;
    switch (mode) {
    case TRX_MODE:
    case TX_MODE:
        break;
    case RX_MODE:
        rf_mode = 1;
        break;

    default:
        LOGI("The mode is set incorrectly\n");
        return;
    }
    set_rf_mode(mode);
    rf_set_channel(channel);

    xl_RF_2_4G->STATUS = MASK_ALL_INTER;
    rf_wr_cmd(FLUSH_RX);
    rf_wr_cmd(FLUSH_TX);

    if (rf_mode) {
        CE_CTL_HIGH;
    }
}
/*****************************************************************************
* 函数名称：void IR_Out_Prc(void)
* 功能：   控制红外输出
* 输入参数：无
* 输出参数：无
* 返回参数：无 
******************************************************************************/	
void KeyScan(void)
{
	gkeydata = 0;
	
	if(xl_gpio_read_pin(GPIO_0) == 0)
	{
		gkeydata |= 0X01;   //前
		//DEBUG("__KEYF DOWN__\n");
	}
	if (xl_gpio_read_pin(GPIO_9) == 0)
	{
		gkeydata |= 0X02;  //后
		//DEBUG("__KEYB DOWN__\n");
	}
	
	if (xl_gpio_read_pin(GPIO_13) == 0)
	{
		gkeydata |= 0x04;  //左
		//DEBUG("__KEYL DOWN__\n");
	}
	
	if (xl_gpio_read_pin(GPIO_2) == 0)
	{
		gkeydata |= 0x08;  //右
		//DEBUG("__KEYR DOWN__\n");
	}
	
	if (xl_gpio_read_pin(GPIO_4) == 0)
	{
		gkeydata |= 0x10;  //DEMO
		//DEBUG("__KEYDEMO DOWN__\n");
	}
}
/*****************************************************************************
* 函数名称：void IR_Out_Prc(void)
* 功能：   控制红外输出
* 输入参数：无
* 输出参数：无
* 返回参数：无 
******************************************************************************/	
void KeyScanhandle(void)
{
	KeyScan();
	
	gkeydata &= 0x0F;
	if(sKeyOld != gkeydata)
    { 
        sKeyDelay = 0;
        sKeyOld = gkeydata;
    }
    else
    {
        if(gkeydata == 0)
        {
        	sKeyDelay = 0;
        	gkeystate = 0;
        }
        else
        {
	        if (++sKeyDelay > 1)
					{
	    	    sKeyDelay = 1;
	    	    gkeystate = gkeydata;
	        }
        }
    }
}

/*****************************************************************************
* 函数名称：void IR_Out_Prc(void)
* 功能：   控制红外输出
* 输入参数：无
* 输出参数：无
* 返回参数：无 
******************************************************************************/	
void PackctMatchData(void)
{
//		gRfBuffer[0]=gTxid[0];
//		gRfBuffer[1]=gTxid[1];
//		gRfBuffer[2]=gTxid[2];

//		gRfBuffer[3]=gRxid[0];
//		gRfBuffer[4]=gRxid[1];
//		gRfBuffer[5]=gRxid[2];
//		gRfBuffer[6]=0x5A;
//		gRfBuffer[7]=0;
//		gRfBuffer[8]=0;
//		gRfBuffer[9]=0;
	
gRfBuffer[0] = 'h';  // 'h'
gRfBuffer[1] = 'e';  // 'e'
gRfBuffer[2] = 'l';  // 'l'
gRfBuffer[3] = 'l';  // 'l'
gRfBuffer[4] = 'o';  // 'o'
gRfBuffer[5] = 'w';  // 'w'
gRfBuffer[6] = 'o';  // 'o' (原0x6A位置)
gRfBuffer[7] = 'r';  // 'r' (原状态位)
gRfBuffer[8] = 'l';  // 'l' (原计数位)
gRfBuffer[9] = 'd';  // 'd' (原校验位)
}
/*****************************************************************************
* 函数名称：void IR_Out_Prc(void)
* 功能：   控制红外输出
* 输入参数：无
* 输出参数：无
* 返回参数：无 
******************************************************************************/	
uint8_t gKeyNullCnt;
uint8_t gRecTime;
void TxrxHandler(void)
{
	if(bMatchState)
	{
		if(!bTxRxFlag)
		{
			bTxRxFlag = 1;
			rf_switch_mode(TX_MODE, 2402);
			PackctMatchData();
			
			rf_tx_event(gRfBuffer, RF_PACKET_SIZE);
			delay_ms(1);
			rf_tx_event(gRfBuffer, RF_PACKET_SIZE);
			delay_ms(1);
			
			//DEBUG("__match_data_send__\n");
			rf_switch_mode(RX_MODE, 2402);
			gRecTime = 0;
		}
		else
		{
			if(F_TMR_1MS)
			{
				F_TMR_1MS = 0;
				if(++gRecTime > 30)
					bTxRxFlag = 0;

				if(rf_rx_event(gRfBuffer))
				{
					if(gRfBuffer[6] == 0xAA && gRfBuffer[0] == gTxid[0] && gRfBuffer[1] == gTxid[1] && gRfBuffer[2] == gTxid[2])
					{
						gRxid[0] =  gRfBuffer[3];
						gRxid[1] =  gRfBuffer[4];
						gRxid[2] =  gRfBuffer[5];
//						SaveRfAddr();
						rf_switch_mode(TX_MODE, 2402);
						bMatchState = 0;
						//DEBUG("__match_data_rec__\n");
					}
				}
			}
		}
	}
	else
	{
		if(F_TMR_APP)
		{		
			F_TMR_APP = 0;
			if(gkeystate != 0)
			{
				gKeyNullCnt = 60;
			}
			if(gkeystate != 0 || gKeyNullCnt != 0)
			{
				gKeyNullCnt--;
				if(++gFreqCnt >= 3)
				{
					gFreqCnt = 0;
					RFAPIChannelNext();
					delay_us(200);
				}
				gRfBuffer[0] = gTxid[0];
				gRfBuffer[1] = gTxid[1];
				gRfBuffer[2] = gTxid[2];
				gRfBuffer[3] = gRxid[0];
				gRfBuffer[4] = gRxid[1];
				gRfBuffer[5] = gRxid[2];
				gRfBuffer[6] = 0X55;
				gRfBuffer[7] = gkeystate;
				gRfBuffer[8] = gFreqCnt;
				gRfBuffer[9] = gRfBuffer[0]^gRfBuffer[1]^gRfBuffer[2]^gRfBuffer[3]^gRfBuffer[4]^gRfBuffer[5]^gRfBuffer[6]^gRfBuffer[7]^gRfBuffer[8]^0x5a;
				rf_tx_event(gRfBuffer, RF_PACKET_SIZE);
				//DEBUG("__DATA SEND__\n");
			}
		}
	}
}
/*****************************************************************************
* 函数名称：void IR_Out_Prc(void)
* 功能：   控制红外输出
* 输入参数：无
* 输出参数：无
* 返回参数：无 
******************************************************************************/
void matchtimehanler(void)
{
	if(++gMatchTime > 20000/4)
	{
		gMatchTime = 0;
		bMatchState = 0;
		rf_switch_mode(TX_MODE, 2407);
	}
}
/*****************************************************************************
* 函数名称：void IR_Out_Prc(void)
* 功能：   控制红外输出
* 输入参数：无
* 输出参数：无
* 返回参数：无 
******************************************************************************/
uint8_t gMatchTmr;
void ledhandler(void)
{
		if(bMatchState)
		{
			if(++gMatchTmr < 50)
				LED_ON();
			else if(gMatchTmr < 100)
				LED_OFF();
			else
				gMatchTmr = 0;
		}
		else
		{
			if(gkeydata != 0)
				LED_ON();
			else
				LED_OFF();
		}
}
/*****************************************************************************
* 函数名称：void IR_Out_Prc(void)
* 功能：   控制红外输出
* 输入参数：无
* 输出参数：无
* 返回参数：无 
******************************************************************************/
uint8_t gSleepTime;
void SleepHandler(void)
{
	//DEBUG("__lp_start__\n");
	if(gkeydata == 0 && gKeyNullCnt == 0 && !bMatchState)
	{
		if(++gSleepTime > 100)
		{
			 gSleepTime = 0;
			 timer_stop(RF_RX_TIMERx);
			 //DEBUG("__lp_start__\n");
		#if SLEEP_DEMO == SLEEP_MODE
				// Checks for sleep have to be done with interrupt disabled
				GLOBAL_INT_DISABLE();
		    //LOGI("sleep\n");
			
			  xl_pwr_gpio_lightsleep_wake_config(GPIO_0, FAIL_EDGE_INT);
			  xl_pwr_gpio_lightsleep_wake_config(GPIO_9, FAIL_EDGE_INT); 
			  xl_pwr_gpio_lightsleep_wake_config(GPIO_4, FAIL_EDGE_INT);
			  xl_pwr_gpio_lightsleep_wake_config(GPIO_13, FAIL_EDGE_INT); 
			  xl_pwr_gpio_lightsleep_wake_config(GPIO_2, FAIL_EDGE_INT);
				/* timer start */
				//timer_start(RF_RX_TIMERx, RECV_SLEEP_DURATION);

				xl_rc32k_soft_calib_disable();

				xl_mcu_sleep();
				//DEBUG("__lp_off__\n");
			  xl_rc32k_soft_calib_enable();
				delay_us(200);
				GLOBAL_INT_RESTORE();	
				
				xl_timer_set_value(RF_RX_TIMERx, 1000);
				xl_timer_start(RF_RX_TIMERx);
				NVIC_SetPriority(TIMER0_IRQn, 0);
				NVIC_DisableIRQ((IRQn_Type)(TIMER0_IRQn+RF_RX_TIMERx));

		#elif DEEPSLEEP_DEMO == SLEEP_MODE
				
				wakeup_timer_set(RECV_DEEPSLEEP_DURATION*1000);
						xl_deep_sleep();
		#else
				rf_timer_flag = false;
				/* timer start */
				timer_start(RF_RX_TIMERx, RECV_NOSLEEP_DURATION);
				while(rf_timer_flag == false)
				{
					
				}
		#endif	/* SLEEP MODE */
			 //DEBUG("__lp_off__\n");
		}
	}
	else
		gSleepTime = 0;
	
}
