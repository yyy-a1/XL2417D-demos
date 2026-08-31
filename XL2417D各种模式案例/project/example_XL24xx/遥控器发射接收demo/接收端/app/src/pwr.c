/*!
 * \file      pwr.c
 *
 * \brief     Target pwr implementation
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
#include "pwr.h"
#include "xl_drv_pwr.h"
#include "xl_drv_fmc_spi.h"

/*------------------------------------------------------------------------------------
	                                    Macros
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
	                                 Global Variables
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
	                                    Functions
 -------------------------------------------------------------------------------------*/
void system_sleep_init()
{
    uint32_t wake_it_src;
#if (USE_XIP == 1)
#if (USE_ROM_FLASH)
    FMC_SPI_Init_Oprt();
#else  // (USE_ROM_FLASH)
    xl_fmc_spi_init_oprt();
#endif // (USE_ROM_FLASH)
#endif

#if (USE_XIP != 1)
    SPI_InitCfg_t spi_cfg = {0};
    spi_cfg.Mode                 = SPI_MODE_MASTER;
    spi_cfg.DataSize             = SSI_CTRL0_DFS_LEN_8BIT;
    spi_cfg.Direction            = SSI_CTRL0_TMOD_WR;    
    spi_cfg.BaudRatePrescaler    = SPI_BAUDRATEPRESCALER_2;
    spi_cfg.CLKPolarity          = SSI_CTRL0_SCPOL_LOW;
    spi_cfg.CLKPhase             = SPI_CPHA_LEAD;
    spi_cfg.FirstBit             = SPI_FirstBit_MSB;
    
    xl_spi_init(xl_SPI0, &spi_cfg);  
    SPI_Flash_PowerDown(xl_SPI0);
#endif
	xl_pwr_gpio_sleep_config();  
    wake_it_src = GPIO_IRQn_WAKE  | TIMER_AO0_IRQn_WAKE | MPU_IRQn_WAKE;
    xl_pwr_wake_it_set(wake_it_src);
}

void system_lightsleep_cfg()
{
#if (USE_XIP != 1)
    cprao_aon_puctrl1_set(0x4); /* puctrl1= 0x4 , SSI0RX must pulldown*/
#endif
    cprao_aon_sys_time_set((RST_READY_TIME << 12) | (OSC32_STABLE_TIME));

    xl_pwr_pd_lightsleep_set();
    xl_pwr_sleepsrc_mask_set(0x1e001e);
    xl_pwr_osc_off();
}

void system_deepsleep_cfg()
{
    #if (USE_XIP!=1)
    cprao_aon_puctrl1_set(0xf);
    #endif 
   cprao_aon_sys_time_set((RST_READY_TIME<<12) | (OSC32_STABLE_TIME));
   xl_pwr_pd_deepsleep_set(); 
   delay_us(100);    
   xl_pwr_sleepsrc_mask_set(0x1e001e);
   xl_pwr_osc_off();
}

void DeepSleep_Demo()
{
  
    system_sleep_init();
   // PWRKEY Initialization is required after deep sleep wakeup
    xl_pwr_pwrkey_init();
    xl_pwr_pwrkey_deepsleep_wake_config(GPIO_2, DEEP_SLEEP_GPIO_WAKE_HIGH_LEVEL);
    xl_pwr_pwrkey_deepsleep_wake_config(GPIO_3, DEEP_SLEEP_GPIO_WAKE_LOW_LEVEL);   
    system_deepsleep_cfg();
  
    while(1)
    {
       xl_deep_sleep();
    }
}

void sleep_init(void)
{
    system_sleep_init();
    system_lightsleep_cfg();
    /* Timer for sleep-wake*/
    Timer_InitCfg_t timer_cfg;

    timer_cfg.timer_src_clk = TIMER_CLK_SRC_32K;
    timer_cfg.timer_div_clk = TIMER_DIV_CLK_32000Hz;
    timer_cfg.timer_mode    = TIMER_MODE_SINGLE;

    xl_timer_init(TIMER0_IDX, &timer_cfg);
}

void xl_adc_powerdown(void);
void xl_adc_wakeup(void);
void xl_rc32k_soft_calib_disable(void);
void xl_rc32k_soft_calib_enable(void);

 void wakeup_timer_set(uint32_t time)
{
    cprao_aon_reg1__timer_ao_sleep_clksw__setf(0);

    AOTimer_InitCfg_t aotimer_cfg;
    aotimer_cfg.aotimer_mode    = AOTIMER_MODE_CYCLE;

    // Timer0 Config & Start
    xl_aotimer_init(AOTIMER0_IDX, &aotimer_cfg);
    xl_aotimer_set_value(AOTIMER0_IDX, time);
    xl_aotimer_start(AOTIMER0_IDX);

}

__RAM_CODE void xl_mcu_sleep(void)
{
    xl_adc_powerdown();
    xl_pwr_usb_off();
    xl_pwr_rc16m_off();

    xl_pwr_rc32k_calib_off();

    xl_pwr_opa_tempsensor_off();
    xl_pwr_opa_volr_off();
    xl_pwr_revddldo_off();

    xl_pwr_dcdc_close();
    xl_pwr_rfdigital_off();
    xl_pwr_rc32k_calib_off();
    cprao_aon_reg4__bb_coreldo_normal_sw_mux__setf(1);
    xl_pwr_modem_off();
    xl_pwr_pd_lightsleep_set();

#if (USE_XIP == 1)

#if (USE_ROM_FLASH)
    FMC_SPI_Flash_PowerDown();
#else  // (USE_ROM_FLASH)
    // xl_fmc_spi_flash_power_down();
#endif // (USE_ROM_FLASH)
    xl_pwr_rom_off();

    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    //    cpr_fmc_ctl_set(0x3000 | (1 << 9)); // close FMC

    for (int i = 0; i < 10; i++) {
        __NOP();
        __NOP();
        __NOP();
    }
#endif

    // __disable_irq();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();

    __WFI();

    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();

    //    cpr_fmc_ctl_set(0x3503);

    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();

    xl_pwr_rom_on();
    for (int i = 0; i < 10; i++) {
        __NOP();
        __NOP();
        __NOP();
    }
#if (USE_ROM_FLASH)
    FMC_SPI_Flash_WakeUp();
#else  // (USE_ROM_FLASH)
    // xl_fmc_spi_flash_wake_up();
#endif // (USE_ROM_FLASH)

    xl_pwr_ao_timer_pclk32m_Set();

    // __enable_irq();

#ifdef USED_DCDC
    xl_pwr_dcdc_open();
#endif

    xl_pwr_modem_on();

    xl_pwr_rfdigital_on();

    xl_adc_wakeup();
}

void Sleep_Demo()
{
	uint32_t duration_timer = (500*1000); //500ms

	xl_rc32k_calib_by_soft();
	sleep_init();
    
	xl_fmc_spi_init_oprt();
    xl_fmc_spi_flash_wake_up();
	
	while(1){
	     // Checks for sleep have to be done with interrupt disabled
	     GLOBAL_INT_DISABLE();
	     xl_timer_set_value(TIMER0_IDX, duration_timer);
	     xl_timer_start(TIMER0_IDX);
	     
	     // Before you sleep, turn off the peripheral to make sure it doesn't generate interrupts,
	     // and then turn it on again after you sleep up. 
	     // For example, timer interrupts
	     
         xl_rc32k_soft_calib_disable();
	     
         xl_mcu_sleep();
	     
         xl_timer_stop(TIMER0_IDX);
         xl_rc32k_soft_calib_enable();
	     
         GLOBAL_INT_RESTORE();	
         // The delay can be omitted, rc32k will calibrate every time it wakes up, and it takes 2ms.		
         delay_ms(3);
	}
}

void timer_stop(uint8_t timer_id)
{
	xl_timer_stop(timer_id);
}
