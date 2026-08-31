/*!
 * \file      time_conv.h
 *
 * \brief     Target time convert implementation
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
#ifndef __TIME_CONV_H__
#define __TIME_CONV_H__

#ifdef __cplusplus
extern "C" {
#endif

/*-----------------------------------------------------------------------------------
	                               INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include <stdint.h>
#include <time.h>

#include "rtc.h"

/*------------------------------------------------------------------------------------
	                                     Macros
 ------------------------------------------- -----------------------------------------*/
#define YEAR_BASE                       2000U
#define TIME_ZONE                       (8)

#define M_JAN                           1U
#define M_FEB                           2U
#define M_MAR                           3U
#define M_APR                           4U
#define M_MAY                           5U
#define M_JUN                           6U
#define M_JUL                           7U
#define M_AUG                           8U
#define M_SEP                           9U
#define M_OCT                           10U
#define M_NOV                           11U
#define M_DEC                           12U

/*------------------------------------------------------------------------------------
	                                  Typedef
 -------------------------------------------------------------------------------------*/
typedef struct tm Utc_Date_t;
typedef struct 
{
    uint8_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t min;
    uint8_t sec;
    uint8_t week;
} DateTime_t;

/*------------------------------------------------------------------------------------
	                                Exported Functions
 ------------------------------------------- -----------------------------------------*/
DateTime_t UTC_SecToDate( uint32_t utc_sec );
DateTime_t UTC_DateToZoneDate(int8_t zone_num, uint16_t year_base, uint8_t u_year, uint8_t u_month, 
                              uint8_t u_day, uint8_t u_hour, uint8_t u_min, uint8_t u_sec, uint8_t u_week);

#ifdef __cplusplus
}
#endif

#endif /* __TIME_CONV_H__ */
