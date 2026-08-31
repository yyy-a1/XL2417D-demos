/*!
 * \file      system_it_xinc.h
 *
 * \brief     The header of system_it_xinc.c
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
#ifndef __SYSTEM_IT_XINC_H__
#define __SYSTEM_IT_XINC_H__

#ifdef __cplusplus
extern "C" {
#endif

/*-----------------------------------------------------------------------------------
	                               INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "XL24xx.h"

/*------------------------------------------------------------------------------------
	                                Exported Functions
 -------------------------------------------------------------------------------------*/
void NMI_Handler( void );
void HardFault_Handler( void );
void MemManage_Handler( void );
void BusFault_Handler( void );
void UsageFault_Handler( void );
void SVC_Handler( void );
void DebugMon_Handler( void );
void PendSV_Handler( void );

void HardFault_Handler_c(unsigned int * HardFault_args);


#ifdef __cplusplus
}
#endif

#endif /* __SYSTEM_IT_XINC_H__ */

