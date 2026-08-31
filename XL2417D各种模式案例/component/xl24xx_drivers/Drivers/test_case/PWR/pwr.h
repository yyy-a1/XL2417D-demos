/*!
 * \file      pwr.h
 *
 * \brief     The head file of pwr.c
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
#ifndef __PWR_H__
#define __PWR_H__

#ifdef __cplusplus
extern "C" {
#endif

/*-----------------------------------------------------------------------------------
                                       INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include <stdint.h>
#include <stdio.h>
#include <string.h>


/*------------------------------------------------------------------------------------
                                             Macros
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                            TypeDef
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                         Global Variables
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                        Exported Functions
 -------------------------------------------------------------------------------------*/
void pwr_demo(void);
void wakeup_timer_set(uint32_t time);
void system_sleep_init(void);
void system_lightsleep_cfg(void);
void xl_mcu_sleep(void);
void timer_stop(uint8_t timer_id);
void system_deepsleep_cfg(void);

#ifdef __cplusplus
}
#endif

#endif /* __PWR_H__ */
