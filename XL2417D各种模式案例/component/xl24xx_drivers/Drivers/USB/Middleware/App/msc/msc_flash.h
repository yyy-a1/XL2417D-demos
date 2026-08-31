/*!
 * \file      msc_flash.h
 *
 * \brief     Target msc flash implementation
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
#ifndef __MSC_FLASH_H__
#define __MSC_FLASH_H__

#ifdef __cplusplus
extern "C" {
#endif

/*-----------------------------------------------------------------------------------
	                               INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "XL24xx_hal_spi.h"

/*------------------------------------------------------------------------------------
	                                     Macros
 -------------------------------------------------------------------------------------*/
#define  FAT_FLASH_ID                           0x12408500 //0x00136085

#define  FAT_FLASH_PAGE_SIZE                    256U
#define  FAT_FLASH_SECTOR_SIZE                  4096u

#define  FAT_FLASH_START_ADDR                   0x20000 //0x40000
#define  FAT_FLASH_END_ADDR                     0x40000 //0x7FFFF

#define  DISK_UNIT_SIZE                         512U

/*------------------------------------------------------------------------------------
	                                Exported Functions
 ------------------------------------------- -----------------------------------------*/
uint32_t Fat_Flash_ReadID( void );
bool Disk_Init( void );
bool Disk_Erase( void );
uint16_t Disk_UnitSize( void );
uint32_t Disk_UnitCount( void );
bool Disk_UnitRead( uint32_t unitAddr, uint16_t unitCount, uint8_t *data );
bool Disk_UnitWrite( uint32_t unitAddr, uint16_t unitCount, uint8_t *data );

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

