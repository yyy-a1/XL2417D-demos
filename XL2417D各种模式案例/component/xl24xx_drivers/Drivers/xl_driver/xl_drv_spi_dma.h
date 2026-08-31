/*!
 * \file      xl_drv_spi_dma.h
 *
 * \brief     The header of xl_drv_spi_dma.c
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

#ifndef	__xl_DRV_SPI_DMA_H_
#define	__xl_DRV_SPI_DMA_H_

/*-----------------------------------------------------------------------------------
	                               INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include "XL24xx.h"
#include "xl_drv_flash.h"
/*------------------------------------------------------------------------------------
                                       Macros
 -------------------------------------------------------------------------------------*/
#define SPI1_BASE_OFFSET               0x1000
#define SPI2_BASE_OFFSET               0x1800

#define SSIx_DATA_OFFSET               0x60

/*------------------------------------------------------------------------------------
	                                Exported Functions
 -------------------------------------------------------------------------------------*/
void xl_spi_dma_deinit(uint8_t spi_idx);

void xl_spi_dma_read_data(uint8_t spi_idx, uint8_t *data, uint16_t size);
void xl_spi_dma_write_data(uint8_t spi_idx, uint8_t *data, uint16_t size);
void xl_spi_dma_write_and_read_data(uint8_t spi_idx, 
                                    uint8_t *w_data, uint16_t w_size,
                                    uint8_t *r_data, uint16_t r_size);
void xl_spi_dma_read_and_write_data(uint8_t spi_idx, 
                                    uint8_t *w_data, uint16_t w_size,
                                    uint8_t *r_data, uint16_t r_size);

void xl_spi_dma_flash_power_down(uint8_t spi_idx);
void xl_spi_dma_flash_wakeup(uint8_t spi_idx);
void xl_spi_dma_flash_wait_busy(uint8_t spi_idx);
void xl_spi_dma_flash_erase_sector(uint8_t spi_idx, uint32_t Dst_Addr);
void xl_spi_dma_flash_erase_page(uint8_t spi_idx, uint32_t Dst_Addr);
void xl_spi_dma_flash_write_page(uint8_t spi_idx, uint32_t WriteAddr, uint8_t *data, uint16_t size);
void xl_spi_dma_flash_read_page(uint8_t spi_idx, uint32_t ReadAddr, uint8_t *data, uint16_t size);
void xl_spi_dma_flash_rdid(uint8_t spi_idx, uint8_t *rdid);
void xl_spi_dma_flash_ruid(uint8_t spi_idx, uint8_t *ruid);

exl_RESULT xl_spi_dma_flash_write(uint8_t spi_idx, uint32_t addr, uint8_t *buff, uint16_t size);
exl_RESULT xl_spi_dma_flash_read(uint8_t spi_idx, uint32_t addr, uint8_t *buff, uint16_t size);

#endif  /* __xl_DRV_SPI_DMA_H_ */

