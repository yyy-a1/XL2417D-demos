/*
 * @Descripttion:
 * @version:
 * @Author: sueRimn
 * @Date: 2023-12-12 14:23:55
 * @LastEditors: sueRimn
 * @LastEditTime: 2024-06-07 13:46:09
 */
/*!
 * \file      main.h
 *
 * \brief     The head file of main.c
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H__
#define __MAIN_H__

#ifdef __cplusplus
extern "C"
{
#endif

/*-----------------------------------------------------------------------------------
                                       INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "rf_config.h"
#include "XL24xx.h"
#include "XL24xx_rf_2_4g.h"

/*------------------------------------------------------------------------------------
                                             Macros
 -------------------------------------------------------------------------------------*/
#define DEBUG_LOG

#define RECV_TIMERMS_OUT   1000
#define SEND_TIMERMS_CNT   1
#define xl_SEND_NUM        1000U

#define RF_TX_TIMERx       TIMER0_IDX
#define RF_RX_TIMERx       TIMER0_IDX

#define RF_CONFIRMED_VALUE 5

#define NO_SLEEP_DEMO 					0
#define SLEEP_DEMO    					1
#define DEEPSLEEP_DEMO					2

#define SLEEP_MODE						SLEEP_DEMO

/*------------------------------------------------------------------------------------
                                        TypeDef
-------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                        Global Variables
-------------------------------------------------------------------------------------*/

extern bool rf_send_timer_flag;
extern bool rf24g_handler_flag;
/*------------------------------------------------------------------------------------
                                    Exported Functions
-------------------------------------------------------------------------------------*/


//void rf_buff_info(uint8_t *buff, uint16_t len);
void rf_2M_reg_info(void);
void rf_dump_log(void);
//uint8_t rf_data_config(uint8_t *buff, uint16_t len);


void Send_program(void);

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H__ */
