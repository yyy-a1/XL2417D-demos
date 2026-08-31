/*!
 * \file      qdec.c
 *
 * \brief     Target qdec implementation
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
/*------------------------------------------------------------------------------------
                                  INCLUDE HEADE FILES
--------------------------------------------------------------------------------------*/
#include "qdec.h"
#include "XL24xx_hal_qdec.h"

/*------------------------------------------------------------------------------------
                                            Functions
 -------------------------------------------------------------------------------------*/
/**
 ****************************************************************************************
 * @brief
 *
 * @param[in]
 * @param[in]
 ****************************************************************************************
 */
void qdec_demo(void) {
  DEBUG("__QDEC_DEMO__\n");

  DEBUG("0_xl_QDEC->QDEC_CTL[0x%08x]: %08x\n", &xl_QDEC->QDEC_CTL,
        xl_QDEC->QDEC_CTL);
  QDEC_InitCfg qdec_config;
  qdec_config.Auto_Clr_En = DISABLE;
  qdec_config.Single_Sample_Rst_En = DISABLE;
  qdec_config.DB_Filter_En = ENABLE;
  qdec_config.Acc_Sample_Div = QDEC_DIVIDE_DIV_1024;
  qdec_config.Pts_Sampled = QDEC_PTS_NUM_80;
  qdec_config.DB_Sample_Div = QDEC_DB_SAMP_DIV_32;

  QDEC_Init(xl_QDEC, &qdec_config);
  //    xl_QDEC->QDEC_CTL = 0x01;
  DEBUG("1_xl_QDEC->QDEC_CTL[0x%08x]: %08x\n", &xl_QDEC->QDEC_CTL,
        xl_QDEC->QDEC_CTL);
  DEBUG("xl_QDEC->SAMP_CTL[0x%08x]: %08x\n", &xl_QDEC->SAMP_CTL,
        xl_QDEC->SAMP_CTL);
  // NVIC_EnableIRQ(QDEC_IRQn);

  __QDEC_Enable();
  __QDEC_Start_Count();

  DEBUG("2_xl_QDEC->QDEC_CTL[0x%08x]: %08x\n", &xl_QDEC->QDEC_CTL,
        xl_QDEC->QDEC_CTL);
  NVIC_EnableIRQ(QDEC_IRQn);
}
