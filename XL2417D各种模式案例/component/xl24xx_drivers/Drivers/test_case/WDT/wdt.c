/*!
 * \file      wdt.c
 *
 * \brief     Target wdt(watch dog) implementation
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

/*-----------------------------------------------------------------------------------
                                       INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "wdt.h"
#include "XL24xx_hal_wdt.h"

/*------------------------------------------------------------------------------------
                                            Macros
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                         Global Variables
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                            Functions
 -------------------------------------------------------------------------------------*/
/**
 * @brief       wdt_demo
 * @details
 * @param       void
 * @retval      void
 */
void wdt_demo() {
  DEBUG("__WDT_TEST_DEMO__\r");

  WDT_InitTypeDef WDT_InitStruct;

  NVIC_EnableIRQ(WDT_IRQn);

  WDT_InitStruct.WorkMode = WDT_WORK_MODE1;
  WDT_InitStruct.ReloadValue = WDT_ReloadValue_0x7FFFFF;

  WDT_Init(xl_WDT, &WDT_InitStruct);
  WDT_Start(xl_WDT);
}
