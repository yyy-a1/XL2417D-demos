/*!
 * \file      xl_drv_fmc_spi_dma.h
 *
 * \brief     The header of xl_drv_fmc_spi_dma.c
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
#ifndef __xl_DRV_FMC_SPI_DMA_H_
#define __xl_DRV_FMC_SPI_DMA_H_

/*-----------------------------------------------------------------------------------
                                       INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "XL24xx.h"
#include "xl_drv_flash.h"
/*------------------------------------------------------------------------------------
                                       Macros
 -------------------------------------------------------------------------------------*/
#define FMC_SSI_DMAC_RDMAE_DISABLE     DISABLE
#define FMC_SSI_DMAC_RDMAE_ENABLE      ENABLE

#define FMC_SSI_DMAC_TDMAE_DISABLE     DISABLE
#define FMC_SSI_DMAC_TDMAE_ENABLE      ENABLE

/*------------------------------------------------------------------------------------
                                        Inline Functions
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                        Exported Functions
 -------------------------------------------------------------------------------------*/
__RAM_CODE void xl_fmc_spi_init(void);

__RAM_CODE void xl_fmc_spi_dma_flash_power_down(void);
__RAM_CODE void xl_fmc_spi_dma_flash_wake_up(void);

__RAM_CODE void xl_fmc_spi_dma_flash_erase_sector(uint32_t Dst_Addr);
__RAM_CODE void xl_fmc_spi_dma_flash_erase_page(uint32_t Dst_Addr);
__RAM_CODE void xl_fmc_spi_dma_flash_read_page(uint32_t ReadAddr, uint8_t *data,
                                    uint16_t size);
__RAM_CODE void xl_fmc_spi_dma_flash_write_page(uint32_t WriteAddr, uint8_t *data,
                                     uint16_t size);
__RAM_CODE exl_RESULT xl_fmc_spi_dma_flash_read(uint32_t addr, uint8_t *buff,
                                     uint16_t size);
__RAM_CODE exl_RESULT xl_fmc_spi_dma_flash_write(uint32_t addr, uint8_t *buff,
                                      uint16_t size);
__RAM_CODE void xl_fmc_spi_dma_write_and_read_data(
                                    uint8_t *w_data, uint16_t w_size,
                                    uint8_t *r_data, uint16_t r_size);
__RAM_CODE void xl_fmc_spi_dma_read_and_write_data( 
                                    uint8_t *w_data, uint16_t w_size,
                                    uint8_t *r_data, uint16_t r_size);

__RAM_CODE void xl_fmc_spi_dma_flash_rdid(uint8_t *rdid);
__RAM_CODE void xl_fmc_spi_dma_flash_ruid(uint8_t *ruid);


#endif /* __xl_DRV_FMC_SPI_DMA_H_ */
