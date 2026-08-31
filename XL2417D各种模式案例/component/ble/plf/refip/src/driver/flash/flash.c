
/**
 ****************************************************************************************
 *
 * @file flash.c
 *
 * @brief Flash memory driver.
 *
 * Copyright (C) RivieraWaves 2009-2015
 *
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup FLASH
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include <stdint.h>        // standard integer definition
#include <string.h>        // string manipulation
#include "flash.h"         // flash definition
#include "co_error.h"      // error definition


/*
 * DEFINES
 ****************************************************************************************
 */

/// Specific to INTEL 28F320C3 FLASH  (type 1)
#define FLASH_INTEL_28F320C3     0x88C5
#define FLASH_MEM_SIZE_28F320C3  0x400000

/// Specific to INTEL 28F800C3 FLASH  (type 1)
#define FLASH_INTEL_28F800C3     0x88C1
#define FLASH_MEM_SIZE_28F800C3  0x100000

/// Common for INTEL 28FXXXC3 FLASH Family (type 1)
#define FLASH_MAN_INTEL          0x0089
#define FLASH_SECT_SIZE1         0x02000  // 8 KByte
#define FLASH_SECT_SIZE2         0x10000  // 64 KByte
#define FLASH_BOUNDARY4K         0x10000  // 64 KByte

#define FLASH_ERASE_SETUP        0x0020
#define FLASH_ERASE_CONFIRM      0x00D0
#define FLASH_PROGRAM_SETUP      0x0040
#define FLASH_CONFIG_SETUP       0x0060
#define FLASH_UNLOCK             0x00D0
#define FLASH_READ_CONFIG        0x0090
#define FLASH_READ_ARRAY         0x00FF
#define FLASH_READ_STATUS_REG    0x0070
#define FLASH_INTELLIGENT_ID     0x0090

/// Sector to unlock
#define FLASH_PARAM_BLOCK_OFFSET 0x0E0000        // 896 KByte (1Mo - 128KB)

/*
 * STRUCT DEFINITIONS
 ****************************************************************************************
 */

/// Flash environment structure
struct flash_env_tag
{
    /// base address
    uint32_t    base_addr;
    /// length
    uint32_t    length;
    /// type
    uint8_t     type;
};

/*
 * GLOBAL VARIABLE DECLARATION
 ****************************************************************************************
 */
/// Flash environment structure variable
static struct flash_env_tag flash_env;


/*
 * LOCAL FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Write to the flash.
 *
 * @param[in] Address    memory address
 * @param[in] NewValue   value to be written
 ****************************************************************************************
 */
static void writeword(uint32_t Address, uint16_t NewValue);

/**
 ****************************************************************************************
 * @brief Read from the flash.
 *
 * @param[in] Address    memory address
 *
 * @return value read in the specified memory location
 ****************************************************************************************
 */
static uint16_t readword(uint32_t Address);

/**
 ****************************************************************************************
 * @brief Write word in Flash.
 *
 * @param[in] Offset    Address offset to write
 * @param[in] Data      Content to write
 ****************************************************************************************
 */
static void flash_writeword(uint32_t Offset, uint16_t Data);

/**
 ****************************************************************************************
 * @brief Unlock a sector.
 *
 * @param[in] SectorOffset    area or sector
 ****************************************************************************************
 */
static void flash_unlocksector(uint32_t SectorOffset);

/**
 ****************************************************************************************
 * @brief Erase a sector of the flash.
 *
 * @param[in] SectorOffset    area or sector
 ****************************************************************************************
 */
static void flash_erasesector(int SectorOffset);

/**
 ****************************************************************************************
 * @brief Unlock the flash
 ****************************************************************************************
 */
static void flash_unlock(void);

/*
 * LOCAL FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

static void writeword(uint32_t Address, uint16_t NewValue)
{
    /* Write                                                                            */
    *((volatile short *) (Address)) = NewValue;
}

static uint16_t readword(uint32_t Address)
{
    /* Read                                                                             */
    return *((volatile short *) (Address));
}

static void flash_writeword(uint32_t Offset, uint16_t Data)
{
    uint16_t status;
    uint32_t Address = flash_env.base_addr + Offset;

    /* Write the data                                                                   */
    writeword(Address, FLASH_READ_ARRAY);
    writeword(Address, FLASH_PROGRAM_SETUP);
    writeword(Address, Data);
    do
    {
        status = readword(Address);
    } while ((status & 0x0080) == 0);

    writeword(Address, FLASH_READ_ARRAY);
}

static void flash_unlocksector(uint32_t SectorOffset)
{
    uint16_t status;
    int RetryCounter = 500;

    SectorOffset += flash_env.base_addr;
    do
    {
        writeword(SectorOffset, FLASH_CONFIG_SETUP);
        writeword(SectorOffset, FLASH_UNLOCK);
        writeword(SectorOffset, FLASH_READ_STATUS_REG);
        status = readword(SectorOffset);
        RetryCounter--;
        if(RetryCounter == 0)
        {
            break;
        }
    } while ((status & 0x0030) == 0x0030);

    /* Set Flash in Read mode */
    writeword(flash_env.base_addr, FLASH_READ_ARRAY);
}

static void flash_erasesector(int SectorOffset)
{
    uint16_t status;

    SectorOffset += flash_env.base_addr;

    writeword(SectorOffset, FLASH_READ_ARRAY);
    writeword(SectorOffset, FLASH_ERASE_SETUP);
    writeword(SectorOffset, FLASH_ERASE_CONFIRM);
    do
    {
        status = readword(SectorOffset);
    } while ((status & 0x0080) == 0);

    writeword(SectorOffset, FLASH_READ_ARRAY);
}

static void flash_unlock(void)
{
    uint32_t StartOffset = 0;

    // Unlock all sectors
    while(StartOffset < flash_env.length)
    {
        // Unlock sector
        flash_unlocksector(StartOffset);

        // Jump to next sector
        if (StartOffset >= FLASH_BOUNDARY4K)
        {
            StartOffset += FLASH_SECT_SIZE2;
        }
        else
        {
            StartOffset += FLASH_SECT_SIZE1;
        }
    }
}


/*
 * EXPORTED FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

void flash_init(void)
{
    // Init flash environment
    flash_env.base_addr = FLASH_BASE_ADDR;
    flash_env.length    = 0;
    flash_env.type      = FLASH_TYPE_UNKNOWN;

    // Identify flash
    flash_identify(&flash_env.type, NULL);

    // Unlock flash
    flash_unlock();
}

uint8_t flash_identify(uint8_t* id, void (*callback)(void))
{
    uint16_t manuf_code;
    uint16_t device_code;

    flash_env.type = FLASH_TYPE_UNKNOWN;

    writeword(flash_env.base_addr, FLASH_READ_ARRAY);

    /* Enter Software Product Identification Mode                                       */
    writeword(flash_env.base_addr, FLASH_INTELLIGENT_ID);
    manuf_code = readword(flash_env.base_addr);
    writeword(flash_env.base_addr, FLASH_READ_ARRAY);
    writeword(flash_env.base_addr, FLASH_INTELLIGENT_ID);
    device_code = readword(flash_env.base_addr + 2);
    writeword(flash_env.base_addr, FLASH_READ_ARRAY);

    /* Check the Manufacturer                                                           */
    if(manuf_code == FLASH_MAN_INTEL)
    {
        switch (device_code & 0x0000FFFF)
        {
            case FLASH_INTEL_28F320C3 :
                /* Found INTEL_28F320C3                                                     */
                flash_env.type = FLASH_TYPE_INTEL_28F320C3;
                flash_env.length = FLASH_MEM_SIZE_28F320C3;
                break;

            case FLASH_INTEL_28F800C3 :
                /* Found INTEL_28F800C3                                                     */
                flash_env.type = FLASH_TYPE_INTEL_28F800C3;
                flash_env.length = FLASH_MEM_SIZE_28F800C3;
                break;

            default:
                flash_env.type = FLASH_TYPE_UNKNOWN;
                break;
        }
    }

    *id = flash_env.type;

    return CO_ERROR_NO_ERROR;
}

uint8_t flash_erase(uint8_t flash_type, uint32_t offset, uint32_t size, void (*callback)(void))
{
    uint32_t EndOffset;

    EndOffset = offset + size;

    // Check parameters
    if ( (flash_type != flash_env.type) || (EndOffset >= flash_env.length) )
    {
        return (CO_ERROR_INVALID_HCI_PARAM);
    }

    if (offset >= FLASH_BOUNDARY4K)
    {
        /* Erase sectors beyond 0x010000 */
        offset = offset & ~(FLASH_SECT_SIZE2 - 1);
    }
    else
    {
        /* Erase sectors below  0x010000 */
        offset = offset & ~(FLASH_SECT_SIZE1 - 1);
    }

    while((offset < EndOffset) && (offset < flash_env.length))
    {
        flash_unlocksector(offset);

        flash_erasesector(offset);

        if (offset >= FLASH_BOUNDARY4K)
        {
            /* Calculate next sector address (beyond 0x010000)                          */
            offset += FLASH_SECT_SIZE2;
        }
        else
        {
            /* Calculate next sector address (below 0x010000)                       */
            offset += FLASH_SECT_SIZE1;
        }
    }

    return CO_ERROR_NO_ERROR;
}

uint8_t flash_write(uint8_t flash_type, uint32_t offset, uint32_t length, uint8_t *buffer, void (*callback)(void))
{
    uint16_t Data;

    // Check parameters
    if ( (flash_type != flash_env.type) || ((offset + length) >= flash_env.length) )
    {
        return (CO_ERROR_INVALID_HCI_PARAM);
    }

    if((offset & 1) != 0)
    { /* offset odd : write a single byte first */
        Data = ((buffer[0]<<8) | 0x00FF);

        offset--; /* Align to the even boundary */

        flash_writeword(offset, Data);

        buffer++;
        offset += 2;
        length--;
    }

    while(length > 1)
    {
        Data = (buffer[0] | (buffer[1] << 8));

        flash_writeword(offset, Data);

        offset += 2;
        buffer += 2;
        length -= 2;
    }

    if(length == 1)
    { /* write last byte */
        Data = (buffer[0] | 0xFF00);

        flash_writeword(offset, Data);
    }

    return CO_ERROR_NO_ERROR;
}

uint8_t flash_read(uint8_t flash_type, uint32_t offset, uint32_t length, uint8_t *buffer, void (*callback)(void))
{
    uint16_t data;

    // Check parameters
    if ( (flash_type != flash_env.type) || ((offset + length) >= flash_env.length) )
    {
        return (CO_ERROR_INVALID_HCI_PARAM);
    }

    offset += flash_env.base_addr;

    if((offset & 1) != 0)
    {
        offset -= 1;
        data = readword(offset);
        *buffer = ((data >> 8) & 0xFF);

        buffer++;
        offset += 2;
        length--;
    }

    while(length > 1)
    {
        data = readword(offset);
        memcpy(buffer, &data, 2);

        offset += 2;
        buffer += 2;
        length -= 2;
    }

    if(length == 1)
    {
        /* read last byte */
        data = readword(offset);
        *buffer = (data & 0xFF);
    }

    return CO_ERROR_NO_ERROR;
}
/// @} FLASH
