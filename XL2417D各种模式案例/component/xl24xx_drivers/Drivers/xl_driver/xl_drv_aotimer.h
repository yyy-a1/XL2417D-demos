/*!
 * \file      xl_drv_aotimer.h
 *
 * \brief     The header of xl_drv_aotimer.c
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

#ifndef _xl_DRV_AOTIMER_H_
#define _xl_DRV_AOTIMER_H_

/*-----------------------------------------------------------------------------------
                                       INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "XL24xx.h"
/*------------------------------------------------------------------------------------
                                             Macros
 -------------------------------------------------------------------------------------*/

#define AOTIMER_MIN_TLC_VAL     0x04

#define AOTIMER_TCR_TIM_DISABLE (0x00UL)
#define AOTIMER_TCR_TIM_ENABLE  (0x01UL)

#define AOTIMER_TCR_TES_ENABLE  (0x01UL)
#define AOTIMER_TCR_TES_DISABLE (0x00UL)

#define AOTIMER_TICK_CAL(us)    ((CLOCK_RC_LFCLK_IN_32K / 1000) * us / 1000)

/*------------------------------------------------------------------------------------
                                            TypeDef
 -------------------------------------------------------------------------------------*/

typedef enum
{
    AOTIMER_MODE_SINGLE = 0,
    AOTIMER_MODE_CYCLE  = 1,
} AOTimer_ModeTypeDef;

typedef struct
{
    AOTimer_ModeTypeDef aotimer_mode;

} AOTimer_InitCfg_t;

/*------------------------------------------------------------------------------------
                                         Global Variables
 -------------------------------------------------------------------------------------*/
typedef void (*aotimer_handler_callback)(void *context);

/*------------------------------------------------------------------------------------
                                        Exported Functions
 -------------------------------------------------------------------------------------*/
void xl_aotimer_init(uint8_t reg_idx, AOTimer_InitCfg_t *init_cfg);
void xl_aotimer_set_value(uint8_t reg_idx, uint32_t us);
void xl_aotimer_start(uint8_t reg_idx);
void xl_aotimer_stop(uint8_t reg_idx);

void aotimer0_callback(void *context);
void aotimer1_callback(void *context);

#endif
