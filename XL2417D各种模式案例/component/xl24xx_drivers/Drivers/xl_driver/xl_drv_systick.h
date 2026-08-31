
/*!
 * \file      xl_drv_systick.h
 *
 * \brief     The header of xl_drv_systick.c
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

#ifndef _xl_DRV_SYSTICK_H_
#define _xl_DRV_SYSTICK_H_

/*-----------------------------------------------------------------------------------
                                       INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "XL24xx.h"

/*------------------------------------------------------------------------------------
                                        Exported Functions
 -------------------------------------------------------------------------------------*/

void delay_us(uint32_t nus);
void delay_ms(uint32_t nms);

void systick_callback(void);

#endif /* _xl_DRV_SYSTICK_H_ */
