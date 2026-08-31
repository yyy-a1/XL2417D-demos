/*!
 * \file      msc_flash.c
 *
 * \brief     Target fatfs flash implementation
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
#include "msc_flash.h"

/*------------------------------------------------------------------------------------
                                          Local Variables
 -------------------------------------------
 -----------------------------------------*/
uint8_t spim_init = false;

#define FLASH_SECTOR_ALIGN(address)                                            \
    ((uint32_t)(address) & ~(FAT_FLASH_SECTOR_SIZE - 1))
#define FLASH_SECTOR_OFFSET(address)                                           \
    ((uint32_t)(address) & (FAT_FLASH_SECTOR_SIZE - 1))

static uint8_t dataBuffer[FAT_FLASH_SECTOR_SIZE] = {0};

/*------------------------------------------------------------------------------------
                                            Functions
 -------------------------------------------
 -----------------------------------------*/
/**
 * @brief       FatFs flash read id
 * @param       void
 * @retval      uint32_t - id
 */
uint32_t Fat_Flash_ReadID(void)
{
    uint32_t id = 0;
    DEBUG("id\r");
    if (XR_OK == spi_flash_rdid(xl_SPI0, (uint8_t *)&id)) {
        DEBUG("read id :0x%08x\r\n", id);
        return id;
    }

    return id;
}

/**
 * @brief       FatFs flash chip erase
 * @param       void
 * @retval      bool - true or false
 */
bool Fat_Flash_ChipErase(void)
{
    uint32_t offset_cnt =
        (FAT_FLASH_END_ADDR - FAT_FLASH_START_ADDR + 1) / FAT_FLASH_SECTOR_SIZE;

    for (uint32_t i = 0; i < offset_cnt; i++) {
        if (XR_OK !=
            xl_spi_flash_erase_sector(xl_SPI0, FAT_FLASH_START_ADDR +
                                                i * FAT_FLASH_SECTOR_SIZE))
            return false;
    }

    return true;
}

/**
 * @brief       FatFs flash sector erase
 * @param       void
 * @retval      bool - true or false
 */
bool Fat_Flash_SectorErase(uint32_t address)
{
    if (XR_OK == xl_spi_flash_erase_sector(xl_SPI0, address))
        return true;

    return false;
}

/**
 * @brief       FatFs flash write data
 * @param       void
 * @retval      bool - true or false
 */
bool Fat_Flash_WriteData(uint32_t address, uint8_t *buffer, uint16_t length)
{
    uint16_t writeLen, pageOff;

    while (length > 0) {
        pageOff  = FLASH_PAGE_SIZE - (address % FLASH_PAGE_SIZE);
        writeLen = length > pageOff ? pageOff : length;

        if (XR_OK == spi_write_bytes(xl_SPI0, address, buffer, writeLen)) {
            length  -= writeLen;
            address += writeLen;
            buffer  += writeLen;
        } else
            return false;
    }

    return true;
}

/**
 * @brief       FatFs flash read data
 * @param       void
 * @retval      bool - true or false
 */
bool Fat_Flash_ReadData(uint32_t address, uint8_t *buffer, uint16_t length)
{
    if (XR_OK == spi_flash_read(xl_SPI0, address, buffer, length))
        return true;

    return false;
}

/**
 * @brief       FatFs flash data are write in units of 512 bytes
 * @param       void
 * @retval      bool - true or false
 */
bool Fat_Flash_Write_512B(uint32_t address, uint8_t count, uint8_t *data)
{
    uint32_t sectorAddress;
    uint32_t sectorOffset;

    address += FAT_FLASH_START_ADDR;
    if (address >= FAT_FLASH_END_ADDR)
        return false;

    //    count *= 2;
    while (count > 0) {
        sectorAddress = FLASH_SECTOR_ALIGN(address);
        sectorOffset  = FLASH_SECTOR_OFFSET(address);

        Fat_Flash_ReadData(sectorAddress, dataBuffer, FAT_FLASH_SECTOR_SIZE);
        Fat_Flash_SectorErase(address);

        while (count > 0) {
            memcpy(dataBuffer + sectorOffset, data, DISK_UNIT_SIZE);
            data         += DISK_UNIT_SIZE;
            address      += DISK_UNIT_SIZE;
            count        -= 1;
            sectorOffset += DISK_UNIT_SIZE;

            if ((sectorOffset & (FAT_FLASH_SECTOR_SIZE - 1)) == 0) {
                break;
            }
        }

        if (false == Fat_Flash_WriteData(sectorAddress, dataBuffer,
                                         FAT_FLASH_SECTOR_SIZE))
            return false;
    }

    return true;
}

/**
 * @brief       FatFs flash data are read in units of 512 bytes
 * @param       void
 * @retval      bool - true or false
 */
bool Fat_Flash_Read_512B(uint32_t address, uint8_t count, uint8_t *data)
{
    address += FAT_FLASH_START_ADDR;
    if (address >= FAT_FLASH_END_ADDR)
        return false;

    //    count *= 2;
    while (count--) {
        if (true == Fat_Flash_ReadData(address, data, (DISK_UNIT_SIZE))) {
            data    += (DISK_UNIT_SIZE);
            address += (DISK_UNIT_SIZE);
        } else {
            return false;
        }
    }

    return true;
}

/*----------------------------- Disk Map -----------------------------------*/
/**
 * @brief       Disk init
 * @param       void
 * @retval      bool - true or false
 */
bool Disk_Init(void)
{
    if (spim_init == false) {
        SPI_Flash_Init();
        spim_init = true;
    }
    return true;
}

/**
 * @brief       Disk erase
 * @param       void
 * @retval      bool - true or false
 */
bool Disk_Erase(void)
{
    if (true == Fat_Flash_ChipErase())
        return true;

    return false;
}

/**
 * @brief       Disk unit size
 * @param       void
 * @retval      uint16_t - size
 */
uint16_t Disk_UnitSize(void) { return DISK_UNIT_SIZE; }

/**
 * @brief       Disk unit count
 * @param       void
 * @retval      uint32_t - count
 */
uint32_t Disk_UnitCount(void)
{
    uint32_t count = 0;

    count          = (FAT_FLASH_END_ADDR - FAT_FLASH_START_ADDR + 1) /
            FAT_FLASH_PAGE_SIZE / 2;
    return count;
}

/**
 * @brief       Disk unit data read
 * @param       void
 * @retval      bool - true or false
 */
bool Disk_UnitRead(uint32_t unitAddr, uint16_t unitCount, uint8_t *data)
{
    if (true == Fat_Flash_Read_512B(unitAddr * 512, unitCount, data))
        return true;

    return false;
}

/**
 * @brief       Disk unit data write
 * @param       void
 * @retval      bool - true or false
 */
bool Disk_UnitWrite(uint32_t unitAddr, uint16_t unitCount, uint8_t *data)
{
    if (true == Fat_Flash_Write_512B(unitAddr * 512, unitCount, data))
        return true;

    return false;
}
/*--------------------------------------------------------------------------*/
