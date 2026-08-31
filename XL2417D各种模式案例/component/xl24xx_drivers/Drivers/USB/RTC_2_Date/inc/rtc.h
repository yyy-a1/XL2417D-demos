/*!
 * \file      rtc.h
 *
 * \brief     Target rtc implementation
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
#ifndef __RTC_H__
#define __RTC_H__

#ifdef __cplusplus
extern "C" {
#endif

/*-----------------------------------------------------------------------------------
	                               INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include <stdint.h>

#include "XL24xx.h"

/*------------------------------------------------------------------------------------
	                                 Global Variables
 -------------------------------------------------------------------------------------*/
extern volatile uint32_t Utc_TotalSec;
// Test val
extern uint8_t Sec_Flag;

/*------------------------------------------------------------------------------------
	                                Exported Functions
 ------------------------------------------- -----------------------------------------*/
void rtc_sec_handler(void);
void RTC_Config( void );

#ifdef __cplusplus
}
#endif

#endif /* __RTC_H__ */
