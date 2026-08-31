/*!
 * \file      xl_drv_calib.h
 *
 * \brief     The header of xl_drv_calib.c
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

#ifndef _xl_DRV_CALIB_H_
#define _xl_DRV_CALIB_H_

/*-----------------------------------------------------------------------------------
                                       INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include <stdbool.h>
#include <stdio.h>

#include "XL24xx.h"

/*------------------------------------------------------------------------------------
                                             Macros
 -------------------------------------------------------------------------------------*/
#define RC32K_CALIB_BY_HW 0

/*------------------------------------------------------------------------------------
                                            TypeDef
 -------------------------------------------------------------------------------------*/

typedef enum
{
    LFREQ_GOOD = 0,
    LFREQ_LOWER,
    LFREQ_HIGHER,
    LFREQ_UNKNOW = 0xff
} eLFREQ_Sta;

typedef enum
{
    CLOCK_RC_LFCLK_IN_32K   = 32000,
    CLOCK_XTAL_LFCLK_IN_32K = 32768,
} CLOCK_LowFreq_In_Typedef;

/*------------------------------------------------------------------------------------
                                         Global Variables
 -------------------------------------------------------------------------------------*/
/*------------------------------------------------------------------------------------
                                        Inline Functions
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                        Exported Functions
 -------------------------------------------------------------------------------------*/

void xl_rc32k_calib_by_hw(void);
void xl_rc32k_calib_by_soft(void);
void xl_rc32k_soft_calib_enable(void);
void xl_rc32k_soft_calib_disable(void);
void xl_rc32k_soft_calib_set(void);
#endif // _xl_DRV_AOTIMER_H_
