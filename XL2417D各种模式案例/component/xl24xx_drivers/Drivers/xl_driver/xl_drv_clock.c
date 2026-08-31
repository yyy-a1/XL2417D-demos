/*!
 * \file      xl_drv_clock.c
 *
 * \brief     Target xinchip clock driver implementation
 *
 * \copyright Revised BSD License, see section \ref LICENSE.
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
#include "xl_drv_clock.h"

/*------------------------------------------------------------------------------------
                                          Local Variables
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                     Global Variables
 -------------------------------------------------------------------------------------*/
 CLOCK_InitCfg_t clock_cb;

/*------------------------------------------------------------------------------------
                                         Func Prototype
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                            Functions
 -------------------------------------------------------------------------------------*/
#define RF_ANA25_REG   (*(volatile uint32_t *)(0x53021064))
#define RF_ANA25_ADDR   0x53021064
#define RF_ANA25_OFFSET 0x00000064

#if defined(xl24XX_CLOCK_CONFIG)
__INLINE void rf_ana25_bit11_12_setf(uint8_t bit11_12_val)
{
    ASSERT_ERR(((bit11_12_val << 11) & ~0x00001800) == 0);
    RF_ANA25_REG = (RF_ANA25_REG & ~0x00001800) | (bit11_12_val << 11);
}
#endif

void xl_clock_bbpll_lock_delay()
{
    for(int i=0;i<300;i++);
}

/**
 ****************************************************************************************
 * @brief 		xl_clock_bbpll_common_cfg
 * @details     Common Settings for frequency doubling
 * @param[in]  	void
 * @param[in]	void
 * @param[out]	void
 * @retval      void
 ****************************************************************************************
 */
void xl_clock_bbpll_common_cfg(void)
{
    cpr_bt_clk_ctl__bt_clk_en__setf(ENABLE);
    cpr_ctlapbclken_grctl__bt_pclk_en__setf(ENABLE);
    bt_rf_pm_reg__bt_en_pm__setf(ENABLE);
    cprao_aon_coreldo_en_set(ENABLE);
}

/**
 ****************************************************************************************
 * @brief		xl_clock_bbpll_freq_cfg
 * @details     Initializes the frequency doubling clock
 * @param[in]	hfclk_src	:Source clock
 * @param[in]	loopdiv		:clock multiplier factor
 * @param[in]	clk_div		:Frequency division coefficient
 * @param[out]	void
 * @retval      void
 ****************************************************************************************
 */
void xl_clock_bbpll_freq_cfg(CLOCK_HFCLK_Src_Typedef hfclk_src, uint16_t loopdiv,
                          uint8_t clk_div)
{   
    if (CLOCK_HFCLK_SRC_RC == hfclk_src) {
        cprao_aon_rf_aonreg__da_ldo_en__setf(0);
        /* delay than 10us */
        for (int i = 0; i < 0x800; i++);
        cprao_aon_rf_aonreg__da_ldo_en__setf(1);
        rf_ana27__bbpll_16m_sel__setf(ENABLE);
    } else{
        rf_ana27__bbpll_16m_sel__setf(DISABLE);
    }

    /* 2 div, must be opened */
    rf_ana27__bbpll_core_96m_en__setf(ENABLE);
    #if !defined(xl24XX_CLOCK_CONFIG)
    #else
    rf_ana25_bit11_12_setf(3);
    #endif
    rf_ana26__bbpll_loopdiv__setf(loopdiv);
    rf_ana26__clk_bbpll_en__setf(ENABLE);
    rf_ana26__clk_bbpll_rstn__setf(ENABLE);
    rf_ana26__bbpll_en__setf(ENABLE);
    rf_ana26__bbpll_core_64m_en__setf(ENABLE);
    if(loopdiv <= 6){
        rf_ana26__bbpll_res__setf(0);
    }else if(loopdiv == 8){
        rf_ana26__bbpll_res__setf(2);
    }else if(loopdiv == 9){
        rf_ana26__bbpll_res__setf(3);
    }else if(loopdiv == 10 || loopdiv == 11){
        rf_ana26__bbpll_res__setf(4);
    }else if(loopdiv == 12){
        rf_ana26__bbpll_res__setf(5);
    }

    cpr_rf_reg4__bbpll_clk_div__setf(clk_div);
    cpr_rf_reg4__bbpll_clk_en__setf(ENABLE);
}

#if !defined(NO_SUPPORT_HFCLK_RC_16M)
/**
 ****************************************************************************************
 * @brief		xl_clock_set_rc16m
 * @details     The clock is set to RC16M
 * @param[in]	CLOCK_InitCfg_t *cb 
 * @param[in]
 * @param[out]	void
 * @retval      void
 ****************************************************************************************
 */
void xl_clock_set_rc16m(CLOCK_InitCfg_t *cb)
{
    cpr_rf_reg3__mclk_src_sel__setf(CLOCK_SRC_RC16M);
    cb->hfclk_in = CLOCK_HFCLK_IN_16M;
    cb->systick_unit = SYSTICK_UNIT_IN_16M;
    xl_clock_bbpll_lock_delay();
}

/**
 ****************************************************************************************
 * @brief		xl_clock_set_rc16m_bbpll_32m
 * @details     RC16M clock overclocked to 32M
 * @param[in]	CLOCK_InitCfg_t *cb
 * @param[in]
 * @param[out]	void
 * @retval      void
 ****************************************************************************************
 */
void xl_clock_set_rc16m_bbpll_32m(CLOCK_InitCfg_t *cb)
{
    xl_clock_bbpll_common_cfg();
    xl_clock_bbpll_freq_cfg(cb->hfclk_src, 0x08, 0x01);

    cpr_rf_reg3__mclk_src_sel__setf(CLOCK_SRC_BBPLL_DIV);
    cb->hfclk_in = CLOCK_HFCLK_IN_32M;
    cb->systick_unit = SYSTICK_UNIT_IN_32M;
    xl_clock_bbpll_lock_delay();
}

/**
 ****************************************************************************************
 * @brief		xl_clock_set_rc16m_bbpll_48m
 * @details     RC16M clock overclocked to 48M
 * @param[in]	CLOCK_InitCfg_t *cb
 * @param[in]
 * @param[out]	void
 * @retval      void
 ****************************************************************************************
 */
void xl_clock_set_rc16m_bbpll_48m(CLOCK_InitCfg_t *cb)
{
    xl_clock_bbpll_common_cfg();
    xl_clock_bbpll_freq_cfg(cb->hfclk_src, 0x0C, 0x01);

    cpr_rf_reg3__mclk_src_sel__setf(CLOCK_SRC_BBPLL_DIV);
    cb->hfclk_in = CLOCK_HFCLK_IN_48M;
    cb->systick_unit = SYSTICK_UNIT_IN_48M;
    xl_clock_bbpll_lock_delay();
}

/**
 ****************************************************************************************
 * @brief		xl_clock_set_rc16m_bbpll_64m
 * @details     RC16M clock overclocked to 64M
 * @param[in]	CLOCK_InitCfg_t *cb
 * @param[in]
 * @param[out]	void
 * @retval      void
 ****************************************************************************************
 */
void xl_clock_set_rc16m_bbpll_64m(CLOCK_InitCfg_t *cb)
{
    xl_clock_bbpll_common_cfg();
    xl_clock_bbpll_freq_cfg(cb->hfclk_src, 0x08, 0x01);

    cpr_rf_reg3__mclk_src_sel__setf(CLOCK_SRC_BBPLL);
    cb->hfclk_in = CLOCK_HFCLK_IN_64M;
    cb->systick_unit = SYSTICK_UNIT_IN_64M;
    xl_clock_bbpll_lock_delay();
}

/**
 ****************************************************************************************
 * @brief		xl_clock_set_rc16m_bbpll_96m
 * @details     RC16M clock overclocked to 96M
 * @param[in]	CLOCK_InitCfg_t *cb
 * @param[in]
 * @param[out]	void
 * @retval      void
 ****************************************************************************************
 */
void xl_clock_set_rc16m_bbpll_96m(CLOCK_InitCfg_t *cb)
{
    xl_clock_bbpll_common_cfg();
    xl_clock_bbpll_freq_cfg(cb->hfclk_src, 0x0C, 0x01);

    cpr_rf_reg3__mclk_src_sel__setf(CLOCK_SRC_BBPLL);
    cb->hfclk_in = CLOCK_HFCLK_IN_96M;
    cb->systick_unit = SYSTICK_UNIT_IN_96M;
    xl_clock_bbpll_lock_delay();
}
#endif

/**
 ****************************************************************************************
 * @brief		xl_clock_set_osc32m_bbpll_16m
 * @details     osc32M Clock overclocked to 16M
 * @param[in]	CLOCK_InitCfg_t *cb
 * @param[in]
 * @param[out]	void
 * @retval      void
 ****************************************************************************************
 */
void xl_clock_set_osc32m_bbpll_16m(CLOCK_InitCfg_t *cb)
{
    xl_clock_bbpll_common_cfg();
    xl_clock_bbpll_freq_cfg(cb->hfclk_src, 0x04, 0x03);

    cpr_rf_reg3__mclk_src_sel__setf(CLOCK_SRC_BBPLL_DIV);
    cb->hfclk_in = CLOCK_HFCLK_IN_16M;
    cb->systick_unit = SYSTICK_UNIT_IN_16M;
    xl_clock_bbpll_lock_delay();
}

/**
 ****************************************************************************************
 * @brief		xl_clock_set_osc32m_div_16m
 * @details     osc32M Clock divided into 16M
 * @param[in]	CLOCK_InitCfg_t *cb
 * @param[in]
 * @param[out]	void
 * @retval      void
 ****************************************************************************************
 */
void xl_clock_set_osc32m_div_16m(CLOCK_InitCfg_t *cb)
{
    //M0_FCLK
    cpr_m0_fclk_ctl__m0_fclk_div_p__setf(0x1);
    cpr_m0_fclk_ctl__m0_fclk_direct_sw__setf(0x1);
	//CTL_PCLK
    cpr_ctl_pclk_grctl__ctl_pclk_gr__setf(0x8);      
    cpr_ctl_pclk_grctl__ctl_pclk_gr_upd__setf(0x1);
    
    cprao_aon_bbldo_adj_set(0x3c);
    /* The value needs to be configured to 7, 
       otherwise the current drop will be slower during sleep 
       and the clock accuracy of the rc32k will be affected.
    */
    cprao_aon_lpoldo_adj_set(0x7);

    cb->hfclk_in = CLOCK_HFCLK_IN_16M;
    cb->systick_unit = SYSTICK_UNIT_IN_16M;
    xl_clock_bbpll_lock_delay();
}

/**
 ****************************************************************************************
 * @brief		xl_clock_set_osc32m
 * @details     The clock is set to osc32M
 * @param[in]	CLOCK_InitCfg_t *cb
 * @param[in]
 * @param[out]	void
 * @retval      void
 ****************************************************************************************
 */
void xl_clock_set_osc32m(CLOCK_InitCfg_t *cb)
{
    cpr_rf_reg3__mclk_src_sel__setf(CLOCK_SRC_OSC32M); 
    cb->hfclk_in = CLOCK_HFCLK_IN_32M;
    cb->systick_unit = SYSTICK_UNIT_IN_32M;
    xl_clock_bbpll_lock_delay();
}

#if (CONFIG_HFCLK_IS_OSC32M_PLL_32M)
/**
 ****************************************************************************************
 * @brief		xl_clock_set_osc32m_bbpll_32m
 * @details     osc32M Clock overclocked to 64M and hflck is 32M
 * @param[in]	CLOCK_InitCfg_t *cb
 * @param[in]
 * @param[out]	void
 * @retval      void
 ****************************************************************************************
 */
void xl_clock_set_osc32m_bbpll_32m(CLOCK_InitCfg_t *cb)
{
    xl_clock_bbpll_common_cfg();
    xl_clock_bbpll_freq_cfg(cb->hfclk_src, 0x04, 0x01);

    cpr_rf_reg3__mclk_src_sel__setf(CLOCK_SRC_BBPLL_DIV);
    cb->hfclk_in = CLOCK_HFCLK_IN_32M;
    cb->systick_unit = SYSTICK_UNIT_IN_32M;
    xl_clock_bbpll_lock_delay();
}
#endif

/**
 ****************************************************************************************
 * @brief		xl_clock_set_osc32m_bbpll_48m
 * @details     osc32M Clock overclocked to 48M
 * @param[in]	CLOCK_InitCfg_t *cb
 * @param[in]
 * @param[out]	void
 * @retval      void
 ****************************************************************************************
 */
void xl_clock_set_osc32m_bbpll_48m(CLOCK_InitCfg_t *cb)
{
    xl_clock_bbpll_common_cfg();
    xl_clock_bbpll_freq_cfg(cb->hfclk_src, 0x03, 0x01);
    cpr_rf_reg3__mclk_src_sel__setf(CLOCK_SRC_BBPLL);
    cb->hfclk_in = CLOCK_HFCLK_IN_48M;
    cb->systick_unit = SYSTICK_UNIT_IN_48M;
    xl_clock_bbpll_lock_delay();
}

/**
 ****************************************************************************************
 * @brief		xl_clock_set_osc32m_bbpll_64m
 * @details     osc32M Clock overclocked to 64M
 * @param[in]	CLOCK_InitCfg_t *cb
 * @param[in]
 * @param[out]	void
 * @retval      void
 ****************************************************************************************
 */
void xl_clock_set_osc32m_bbpll_64m(CLOCK_InitCfg_t *cb)
{
    xl_clock_bbpll_common_cfg();
    xl_clock_bbpll_freq_cfg(cb->hfclk_src, 0x04, 0x01);

    cpr_rf_reg3__mclk_src_sel__setf(CLOCK_SRC_BBPLL);
    cb->hfclk_in = CLOCK_HFCLK_IN_64M;
    cb->systick_unit = SYSTICK_UNIT_IN_64M;
    xl_clock_bbpll_lock_delay();
}

#if !defined(NO_SUPPORT_HFCLK_BBPLL_96M)
/**
 ****************************************************************************************
 * @brief		xl_clock_set_osc32m_bbpll_96m
 * @details     osc32M Clock overclocked to 96M
 * @param[in]	CLOCK_InitCfg_t *cb
 * @param[in]
 * @param[out]	void
 * @retval      void
 ****************************************************************************************
 */
void xl_clock_set_osc32m_bbpll_96m(CLOCK_InitCfg_t *cb)
{
    xl_clock_bbpll_common_cfg();
    xl_clock_bbpll_freq_cfg(cb->hfclk_src, 0x06, 0x01);
    cpr_rf_reg3__mclk_src_sel__setf(CLOCK_SRC_BBPLL);
    cb->hfclk_in = CLOCK_HFCLK_IN_96M;
    cb->systick_unit = SYSTICK_UNIT_IN_96M;
    xl_clock_bbpll_lock_delay();
}
#endif

/**
 ****************************************************************************************
 * @brief		xl_clock_hfclk_set
 * @details     High speed clock setting
 * @param[in]	CLOCK_HFCLK_Src_Typedef hfclk_src
 * @param[in]	CLOCK_HFCLK_In_Typedef hfclk_in
 * @param[out]	void
 * @retval      void
 ****************************************************************************************
 */
void xl_clock_hfclk_set(CLOCK_HFCLK_Src_Typedef hfclk_src,
                     CLOCK_HFCLK_In_Typedef hfclk_in)
{
    uint32_t baudrate, uart_clk, div, mul, clk_ctl, adj_div, m0_fclk_div;
    CLOCK_InitCfg_t *pclock_cb = &clock_cb;
    pclock_cb->hfclk_src       = hfclk_src;

    switch (hfclk_src) {
    #if !defined(NO_SUPPORT_HFCLK_RC_16M)
    case CLOCK_HFCLK_SRC_RC: {
        if (CLOCK_HFCLK_IN_16M == hfclk_in) {
            xl_clock_set_rc16m(pclock_cb);
        } else if (CLOCK_HFCLK_IN_32M == hfclk_in) {
            xl_clock_set_rc16m_bbpll_32m(pclock_cb);
        } else if (CLOCK_HFCLK_IN_48M == hfclk_in) {
            xl_clock_set_rc16m_bbpll_48m(pclock_cb);
        } else if (CLOCK_HFCLK_IN_64M == hfclk_in) {
            xl_clock_set_rc16m_bbpll_64m(pclock_cb);
        } else if (CLOCK_HFCLK_IN_96M == hfclk_in) {
            xl_clock_set_rc16m_bbpll_96m(pclock_cb);
        }
    } break;
    #endif

    case CLOCK_HFCLK_SRC_XTAL: {
        if (CLOCK_HFCLK_IN_16M == hfclk_in) {
            xl_clock_set_osc32m_bbpll_16m(pclock_cb);
        } else if (CLOCK_HFCLK_IN_32M == hfclk_in) {
            #if (CONFIG_HFCLK_IS_OSC32M_PLL_32M)
            xl_clock_set_osc32m_bbpll_32m(pclock_cb);
            #else
            xl_clock_set_osc32m(pclock_cb);
            #endif
        } else if (CLOCK_HFCLK_IN_48M == hfclk_in) {
            xl_clock_set_osc32m_bbpll_48m(pclock_cb);
        } else if (CLOCK_HFCLK_IN_64M == hfclk_in) {
            xl_clock_set_osc32m_bbpll_64m(pclock_cb);
        } 
        #if !defined(NO_SUPPORT_HFCLK_BBPLL_96M)
        else if (CLOCK_HFCLK_IN_96M == hfclk_in) {
            xl_clock_set_osc32m_bbpll_96m(pclock_cb);
        }
        #endif
    } break;
    }        
        m0_fclk_div = cpr_m0_fclk_ctl__m0_fclk_div__getf( );
        uart_clk = xl_clock_hfclk_in_get() * (m0_fclk_div+1);
        baudrate = cpr_uart0_clk_ctl_get();
        mul = (baudrate >> 16) & 0xFFFF;
        div = (baudrate & 0xFFFF);

        adj_div = uart_clk / 1000000;
        clk_ctl = (mul << 16) | (div * adj_div / 32);
        cpr_uart0_clk_ctl_set(clk_ctl);
}

/**
 ****************************************************************************************
 * @brief		xl_clock_lfclk_set
 * @details     Low speed clock setting
 * @param[in]	CLOCK_LFCLK_Src_Typedef lfclk_src
 * @param[in]	CLOCK_LFCLK_In_Typedef lfclk_in
 * @param[out]	void
 * @retval      void
 ****************************************************************************************
 */
void xl_clock_lfclk_set(CLOCK_LFCLK_Src_Typedef lfclk_src,
                     CLOCK_LFCLK_In_Typedef lfclk_in)
{
    clock_cb.lfclk_src = lfclk_src;    
    clock_cb.lfclk_in = lfclk_in;

    #if !defined(NO_SUPPORT_LFCLK_XTAL_32768)
    if (lfclk_src == CLOCK_LFCLK_SRC_XTAL)
    {
        GPIO_InitCfg_t gpio_cfg = {0};

        gpio_cfg.Mux = GPIO_Mux0;
        gpio_cfg.FunSel = GPIO_Dx;
        gpio_cfg.Dir = GPIO_DIR_INPUT;
        gpio_cfg.Pull = GPIO_NOPULL;
        gpio_cfg.Int = NOT_INT;
        gpio_cfg.Pin = 20;
        xl_gpio_init(&gpio_cfg);
        gpio_cfg.Pin = 21;
        xl_gpio_init(&gpio_cfg);

        cprao_aon_xtl32k_val__xtl32k_v__setf(0x01);
        cprao_aon_xtl32k_val__xtl32k_en__setf(ENABLE);
        cprao_aon_ctl_clk32k__osc32k_sel__setf(2);
    }
    else if (lfclk_src == CLOCK_LFCLK_SRC_RC)
    {
    }
    #endif
}
/**
 ****************************************************************************************
 * @brief		xl_clock_init_cfg
 * @details     Configure the clock initially
 * @param[in]	CLOCK_InitCfg_t *clock_cfg
 * @param[out]	void
 * @retval      void
 ****************************************************************************************
 */
void xl_clock_init_cfg(CLOCK_InitCfg_t *clock_cfg)
{
    xl_clock_hfclk_set(clock_cfg->hfclk_src, clock_cfg->hfclk_in);
    xl_clock_lfclk_set(clock_cfg->lfclk_src, clock_cfg->lfclk_in);
    xl_pwr_vol_set();
}

/**
 ****************************************************************************************
 * @brief		xl_clock_hfclk_in_get
 * @details     Gets the current high speed clock ( system clock )
 * @param[in]	
 * @param[out]	void
 * @retval      clock_cb.hfclk_in
 ****************************************************************************************
 */
CLOCK_HFCLK_In_Typedef xl_clock_hfclk_in_get(void) { return clock_cb.hfclk_in; }

/**
 ****************************************************************************************
 * @brief		xl_clock_lfclk_in_get
 * @details     Gets the current low speed clock ( Low power clock )
 * @param[in]	
 * @param[out]	void
 * @retval      clock_cb.lfclk_in
 ****************************************************************************************
 */
CLOCK_LFCLK_In_Typedef xl_clock_lfclk_in_get(void) { return clock_cb.lfclk_in; }

/**
 ****************************************************************************************
 * @brief		xl_clock_hfclk_src_get
 * @details     Obtain the current high-speed source clock
 * @param[in]	
 * @param[out]	void
 * @retval      clock_cb.hfclk_src
 ****************************************************************************************
 */
CLOCK_HFCLK_Src_Typedef xl_clock_hfclk_src_get(void) { return clock_cb.hfclk_src; }

/**
 ****************************************************************************************
 * @brief		xl_clock_lfclk_src_get
 * @details     Obtain the current low-speed source clock
 * @param[in]	
 * @param[out]	void
 * @retval      clock_cb.lfclk_src 
 ****************************************************************************************
 */
CLOCK_LFCLK_Src_Typedef xl_clock_lfclk_src_get(void) { return clock_cb.lfclk_src; }

/**
 ****************************************************************************************
 * @brief		xl_systick_unit_get
 * @details     Obtain the current systick unit
 * @param[in]	
 * @param[out]	void
 * @retval      clock_cb.lfclk_src 
 ****************************************************************************************
 */
Systick_Unit_Typedef xl_systick_unit_get(void) { return clock_cb.systick_unit; }
