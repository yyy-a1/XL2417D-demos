/*!
 * \file      XL24xx_conf.h
 *
 * \brief     The header of XL24xx config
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
#ifndef __XL24xx_CONF_H__
#define __XL24xx_CONF_H__

#ifdef __cplusplus
extern "C"
{
#endif

/*------------------------------------------------------------------------------------
                                             Macros
 -------------------------------------------------------------------------------------*/

/* ########################## Module Selection
 * ############################## */
/**
 * @brief This is the list of modules to be used in the HAL driver
 */

#define HAL_CLOCK_MODULE_ENABLED

#define HAL_SYSTICK_MODULE_ENABLED

#define HAL_PWR_MODULE_ENABLED

#define HAL_GPIO_MODULE_ENABLED

#define HAL_AOTIMER_MODULE_ENABLED

#define HAL_TIMER_MODULE_ENABLED

#define HAL_RTC_MODULE_ENABLED

#define HAL_UART_MODULE_ENABLED

#define HAL_UART_DMA_MODULE_ENABLED

#define HAL_QDEC_MODULE_ENABLED

#define HAL_DMAC_MODULE_ENABLED

#define HAL_SPI_MODULE_ENABLED

#define HAL_FMC_SPI_MODULE_ENABLED

#define HAL_FMC_SPI_DMA_MODULE_ENABLED

#define HAL_SPI_DMA_MODULE_ENABLED

#define HAL_I2C_MODULE_ENABLED

#define HAL_WDT_MODULE_ENABLED

#define HAL_ADC_MODULE_ENABLED

#define HAL_CAN_MODULE_ENABLED

#define SW_I2C_MODULE_ENABLED

#define HAL_PWM_MODULE_ENABLED

/*-----------------------------------------------------------------------------------
                                       INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "xl_reg_cpr.h"
#include "xl_reg_cprao.h"
#include "xl_reg_offset.h"
#include "xl_reg_rf.h"

#include "xl_reg_adc.h"
#include "xl_reg_aotimer.h"
#include "xl_reg_dma.h"
#include "xl_reg_fmc.h"
#include "xl_reg_fmc_cache.h"
#include "xl_reg_gpio.h"
#include "xl_reg_i2c.h"
#include "xl_reg_qdec.h"
#include "xl_reg_pwm.h"
#include "xl_reg_pwm_comn.h"
#include "xl_reg_rtc.h"
#include "xl_reg_spi.h"
#include "xl_reg_timer.h"
#include "xl_reg_uart.h"
#include "xl_reg_wdt.h"
#include "xl_reg_pwm_timer.h"
/**
 * @brief Include module's header file
 */

#ifdef HAL_CLOCK_MODULE_ENABLED
#include "xl_drv_calib.h"
#include "xl_drv_clock.h"

#endif /* HAL_CLOCK_MODULE_ENABLED */

#ifdef HAL_SYSTICK_MODULE_ENABLED
#include "xl_drv_systick.h"
#endif /* HAL_SYSTICK_MODULE_ENABLED */

#ifdef HAL_PWR_MODULE_ENABLED
#include "xl_drv_pwr.h"
#endif /* HAL_PWR_MODULE_ENABLED */

#ifdef HAL_GPIO_MODULE_ENABLED
#include "xl_drv_gpio.h"
#endif /* HAL_GPIO_MODULE_ENABLED */

#ifdef HAL_AOTIMER_MODULE_ENABLED
#include "xl_drv_aotimer.h"
#endif

#ifdef HAL_TIMER_MODULE_ENABLED
#include "xl_drv_timer.h"
#endif /* HAL_TIMER_MODULE_ENABLED */

#ifdef HAL_RTC_MODULE_ENABLED

#include "xl_drv_rtc.h"

#endif /* HAL_RTC_MODULE_ENABLED */

#ifdef HAL_UART_MODULE_ENABLED
#include "xl_drv_uart.h"
#endif /* HAL_UART_MODULE_ENABLED */

#ifdef HAL_QDEC_MODULE_ENABLED
#include "xl_reg_qdec.h"
#endif /* HAL_QDEC_MODULE_ENABLED */

#ifdef HAL_DMAC_MODULE_ENABLED
#include "xl_drv_dma.h"
#endif /* HAL_DMAC_MODULE_ENABLED */

#ifdef HAL_SPI_MODULE_ENABLED
#include "xl_drv_spi.h"
#endif /* HAL_SPI_MODULE_ENABLED */

#ifdef HAL_SPI_DMA_MODULE_ENABLED
#include "xl_drv_spi_dma.h"
#endif /* HAL_SPI_DMA_MODULE_ENABLED */

#ifdef HAL_FMC_SPI_MODULE_ENABLED

#if (USE_ROM_FLASH)
#include "XL24xx_fmc_spi.h"
#else
#include "xl_drv_fmc_spi.h"
#endif // (USE_ROM_FLASH)

#endif /* HAL_FMC_SPI_MODULE_ENABLED */

#ifdef HAL_FMC_SPI_DMA_MODULE_ENABLED
#include "xl_drv_fmc_spi_dma.h"
#endif

#ifdef HAL_UART_DMA_MODULE_ENABLED
#include "xl_drv_uart_dma.h"
#endif /* HAL_UART_DMA_MODULE_ENABLED */

#ifdef HAL_I2C_MODULE_ENABLED
#include "xl_drv_i2c.h"
#endif /* HAL_I2C_MODULE_ENABLED */

#ifdef SW_I2C_MODULE_ENABLED
#include "xl_drv_sw_i2c.h"
#endif /* SW_I2C_MODULE_ENABLED */

#ifdef HAL_WDT_MODULE_ENABLED
#include "xl_drv_wdt.h"
#endif /* HAL_WDT_MODULE_ENABLED */

#ifdef HAL_ADC_MODULE_ENABLED
#include "xl_drv_adc.h"
#endif /* HAL_ADC_MODULE_ENABLED */

#ifdef HAL_PWM_MODULE_ENABLED
#include "xl_drv_pwm.h"
#endif

#ifdef __cplusplus
}
#endif

#endif /* __XL24xx_CONF_H__ */
