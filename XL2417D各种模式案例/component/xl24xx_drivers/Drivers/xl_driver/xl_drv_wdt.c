/*!
 * \file      XL24xx_hal_wdt.c
 *
 * \brief     Target XL24xx hal wdt implementation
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
#include "xl_drv_wdt.h"
#if (WDT_ON)
/*------------------------------------------------------------------------------------
                                    Local Variables
 -------------------------------------------------------------------------------------*/
static uint8_t reload_val ;
/*------------------------------------------------------------------------------------
                                    Func Prototype
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                    Functions
-------------------------------------------------------------------------------------*/

void xl_wdt_init(WDT_InitCfg_t *wdt_cfg)
{
    cpr_ctlapbclken_grctl__wdt_pclk_en__setf(ENABLE);
    cpr_rstctl_ctlapb_sw__wdt_rstn__setf(RSTCTL_ENABLE);
    cpr_rstctl_ctlapb_sw__wdt_rstn__setf(RSTCTL_DISABLE);

    /*
    SYS_DISABLE | M0_ENABLE :    SYS RST, for low-power reset or quick system reset;
    SYS_ENABLE  | M0_DISABLE:    M0 RST,  only for m0 reset;
    SYS_DISABLE | M0_DISABLE:    M0 RST,  m0 reset and low-power reset;
    */
    cpr_rstctl_wdtrst_mask_set(
        (WDT_SYS_RSTN_MASK_DISABLE | WDT_M0_RSTN_MASK_ENABLE));
    cpr_lp_ctl__wdt_pclk_sel__setf(wdt_cfg->PclkSel);
    cpr_lp_ctl__wdt_tclk_en__setf(ENABLE);

    wdt_cr__wdt_rmod__setf(wdt_cfg->WorkMode);
    wdt_torr__wdt_top__setf(wdt_cfg->ReloadValue);
    reload_val = wdt_cfg->ReloadValue;
}

void xl_wdt_start(void)
{
    wdt_cr__wdt_rpl__setf(WDT_CR_RPL_4PCLK);
    wdt_cr__wdt_en__setf(ENABLE);
    wdt_crr__setf(WDT_CRR_CRR_ENABLE);
    cpr_ctlapbclken_grctl__wdt_pclk_en__setf(DISABLE);
}


void xl_ext32k_wdt_init(WDT_InitCfg_t *wdt_cfg)
{
    cpr_rstctl_ctlapb_sw__wdt_rstn__setf(RSTCTL_ENABLE);
    cpr_rstctl_ctlapb_sw__wdt_rstn__setf(RSTCTL_DISABLE);

    /*
    SYS_DISABLE | M0_ENABLE :    SYS RST, for low-power reset or quick system reset;
    SYS_ENABLE  | M0_DISABLE:    M0 RST,  only for m0 reset;
    SYS_DISABLE | M0_DISABLE:    M0 RST,  m0 reset and low-power reset;
    */
//    cpr_rstctl_wdtrst_mask_set(
//        (WDT_SYS_RSTN_MASK_DISABLE | WDT_M0_RSTN_MASK_ENABLE));

        cpr_rstctl_wdtrst_mask_set(
        (WDT_SYS_RSTN_MASK_ENABLE | WDT_M0_RSTN_MASK_DISABLE));
    cpr_lp_ctl__wdt_pclk_sel__setf(wdt_cfg->PclkSel);
    cpr_lp_ctl__wdt_tclk_en__setf(ENABLE);

    wdt_cr__wdt_rmod__setf(wdt_cfg->WorkMode);
    wdt_torr__wdt_top__setf(wdt_cfg->ReloadValue);
    reload_val = wdt_cfg->ReloadValue;
}

void xl_ext32k_wdt_start(void)
{
    wdt_cr__wdt_rpl__setf(WDT_CR_RPL_4PCLK);
    wdt_cr__wdt_en__setf(ENABLE);
    wdt_crr__setf(WDT_CRR_CRR_ENABLE);
}

void xl_wdt_stop(void) 
{
    wdt_cr__wdt_en__setf(DISABLE); 
}

void xl_wdt_refresh(void)
{
    cpr_ctlapbclken_grctl__wdt_pclk_en__setf(ENABLE);
    uint8_t val = wdt_icr_get();

    wdt_torr__wdt_top__setf(val);
    cpr_ctlapbclken_grctl__wdt_pclk_en__setf(DISABLE);
}

void xl_wdt_reload(void)
{
    cpr_ctlapbclken_grctl__wdt_pclk_en__setf(ENABLE);
    uint8_t val = wdt_icr_get();

    wdt_torr__wdt_top__setf(reload_val);

    wdt_crr__setf(WDT_CRR_CRR_ENABLE);
    cpr_ctlapbclken_grctl__wdt_pclk_en__setf(DISABLE);
}

void WDT_Handler()
{
    DEBUG("WDT_Handler\n"); 

#if XTAL_32K 
    cprao_aon_ctl_clk32k_set(0x109);

    WDT_InitCfg_t wdt_cfg ;

    wdt_cfg.WorkMode      = WDT_WORK_MODE0;
    wdt_cfg.ReloadValue   = WDT_CLK_32M_RESET_MODE0_4096US;
    wdt_cfg.PclkSel       = WDT_WORK_32M;
    xl_wdt_init(&wdt_cfg);
    xl_wdt_start();	
    while(1);
#endif
    xl_wdt_refresh();
}

#endif //(WDT_ON)
