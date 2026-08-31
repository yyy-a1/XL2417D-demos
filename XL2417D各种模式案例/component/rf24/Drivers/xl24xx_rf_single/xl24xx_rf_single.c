/*!
 * \file      rf_2_4g.c
 *
 * \brief     Target RF 2.4g implementation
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

#include "XL24xx_rf_single.h"
#include "XL24xx.h"

/*------------------------------------------------------------------------------------
                                         Macros
 -------------------------------------------------------------------------------------*/
#define RF_SINGLE           0x01
/*------------------------------------------------------------------------------------
                                        Functions
 -------------------------------------------------------------------------------------*/

/**
 * @brief       RF single initialization
 * @param       void
 *
 * @retval      void
 */
void rf_single_init(void)
{
    /* Rf modem init*/
    rf24g_modem_init();

    /* Set up 2.4G RF modem*/
    rf24g_config();

    /* Set modulation frequency offset to 0 */
    xl_RF_2_4G->TXPROC_CFG = 0x00;

    /* Set to enter single carrier mode */
    set_rf_DR(XINCX_RF_TRANS_RATE | RF_SINGLE);
    /* Set configuration register */
    xl_RF_2_4G->CFG_TOP = 0x298272;
    /* Set transmission power */
    set_rf_power(XINCX_POWER);
}
