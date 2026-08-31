/*!
 * \file      usbd_storage_if.c
 *
 * \brief     Memory management layer.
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
#include "usbd_storage_if.h"
#include "msc_flash.h"

/*------------------------------------------------------------------------------------
                                             Macros
 -------------------------------------------
 -----------------------------------------*/
/** @defgroup USBD_STORAGE_Private_Defines
 * @brief Private defines.
 * @{
 */

#define STORAGE_LUN_NBR 1
#define STORAGE_BLK_NBR 0x48
#define STORAGE_BLK_SIZ 0x200

/*------------------------------------------------------------------------------------
                                             Consts
 -------------------------------------------
 -----------------------------------------*/
/* USER CODE BEGIN INQUIRY_DATA_FS */
/** USB Mass storage Standard Inquiry Data. */
const int8_t STORAGE_Inquirydata_FS[] = {
    /* 36 */

    /* LUN 0 */
    0x00, 0x80, 0x02, 0x02, (STANDARD_INQUIRY_DATA_LEN - 5),
    0x00, 0x00, 0x00, 'X',  'i',
    'n',  'C',  'h',  'i',  'p',
    ' ', /* Manufacturer : 8 bytes */
    'P',  'r',  'o',  'd',  'u',
    'c',  't',  ' ', /* Product      : 16 Bytes */
    ' ',  ' ',  ' ',  ' ',  ' ',
    ' ',  ' ',  ' ',  '0',  '.',
    '0',  '1' /* Version      : 4 Bytes */
};

/**
 * @}
 */

/*------------------------------------------------------------------------------------
                                         Global Variables
 -------------------------------------------------------------------------------------*/
/** @defgroup USBD_STORAGE_Exported_Variables
 * @brief Public variables.
 * @{
 */

extern USBD_HandleTypeDef hUsbDeviceFS;

/**
 * @}
 */

/*------------------------------------------------------------------------------------
                                          Func Prototype
 -------------------------------------------------------------------------------------*/
/** @defgroup USBD_STORAGE_Private_FunctionPrototypes
 * @brief Private functions declaration.
 * @{
 */

static int8_t STORAGE_Init_FS(uint8_t lun);
static int8_t STORAGE_GetCapacity_FS(uint8_t lun, uint32_t *block_num,
                                     uint16_t *block_size);
static int8_t STORAGE_IsReady_FS(uint8_t lun);
static int8_t STORAGE_IsWriteProtected_FS(uint8_t lun);
static int8_t STORAGE_Read_FS(uint8_t lun, uint8_t *buf, uint32_t blk_addr,
                              uint16_t blk_len);
static int8_t STORAGE_Write_FS(uint8_t lun, uint8_t *buf, uint32_t blk_addr,
                               uint16_t blk_len);
static int8_t STORAGE_GetMaxLun_FS(void);

/**
 * @}
 */

USBD_StorageTypeDef USBD_Storage_Interface_fops_FS = {
    STORAGE_Init_FS,      STORAGE_GetCapacity_FS,
    STORAGE_IsReady_FS,   STORAGE_IsWriteProtected_FS,
    STORAGE_Read_FS,      STORAGE_Write_FS,
    STORAGE_GetMaxLun_FS, (int8_t *)STORAGE_Inquirydata_FS};

/*------------------------------------------------------------------------------------
                                            Functions
 -------------------------------------------------------------------------------------*/
/**
 * @brief  Initializes the storage unit (medium) over USB FS IP
 * @param  lun: Logical unit number.
 * @retval USBD_OK if all operations are OK else USBD_FAIL
 */
int8_t STORAGE_Init_FS(uint8_t lun)
{
    UNUSED(lun);

    return (USBD_OK);
}

/**
 * @brief  Returns the medium capacity.
 * @param  lun: Logical unit number.
 * @param  block_num: Number of total block number.
 * @param  block_size: Block size.
 * @retval USBD_OK if all operations are OK else USBD_FAIL
 */
int8_t STORAGE_GetCapacity_FS(uint8_t lun, uint32_t *block_num,
                              uint16_t *block_size)
{
    UNUSED(lun);

#if STORAGE_NO_FLASH
    //    STORAGE_BLK_NBR;
    //    STORAGE_BLK_SIZ;
    *block_num  = STORAGE_BLK_NBR;
    *block_size = STORAGE_BLK_SIZ;

#else
    *block_num  = Disk_UnitCount();
    *block_size = Disk_UnitSize();
#endif

    return (USBD_OK);
}

/**
 * @brief   Checks whether the medium is ready.
 * @param  lun:  Logical unit number.
 * @retval USBD_OK if all operations are OK else USBD_FAIL
 */
int8_t STORAGE_IsReady_FS(uint8_t lun)
{
    UNUSED(lun);

    return (USBD_OK);
}

/**
 * @brief  Checks whether the medium is write protected.
 * @param  lun: Logical unit number.
 * @retval USBD_OK if all operations are OK else USBD_FAIL
 */
int8_t STORAGE_IsWriteProtected_FS(uint8_t lun)
{
    UNUSED(lun);

    return (USBD_OK);
}

/**
 * @brief  Reads data from the medium.
 * @param  lun: Logical unit number.
 * @param  buf: data buffer.
 * @param  blk_addr: Logical block address.
 * @param  blk_len: Blocks number.
 * @retval USBD_OK if all operations are OK else USBD_FAIL
 */
int8_t STORAGE_Read_FS(uint8_t lun, uint8_t *buf, uint32_t blk_addr,
                       uint16_t blk_len)
{
    UNUSED(lun);

#if STORAGE_NO_FLASH
    UNUSED(buf);
    UNUSED(blk_addr);
    UNUSED(blk_len);
    //    memcpy(buf, temp + (blk_addr * STORAGE_BLK_SIZ), blk_len *
    //    STORAGE_BLK_SIZ);

#else
    Disk_UnitRead(blk_addr, blk_len, buf);

#endif

    return (USBD_OK);
}

/**
 * @brief  Writes data into the medium.
 * @param  lun: Logical unit number.
 * @param  buf: data buffer.
 * @param  blk_addr: Logical block address.
 * @param  blk_len: Blocks number.
 * @retval USBD_OK if all operations are OK else USBD_FAIL
 */
int8_t STORAGE_Write_FS(uint8_t lun, uint8_t *buf, uint32_t blk_addr,
                        uint16_t blk_len)
{
    UNUSED(lun);

#if STORAGE_NO_FLASH
    UNUSED(buf);
    UNUSED(blk_addr);
    UNUSED(blk_len);
    //     memcpy(temp + (blk_addr * STORAGE_BLK_SIZ), buf, blk_len *
    //     STORAGE_BLK_SIZ);

#else
    Disk_UnitWrite(blk_addr, blk_len, buf);

#endif

    return (USBD_OK);
}

/**
 * @brief  Returns the Max Supported LUNs.
 * @param  None
 * @retval Lun(s) number.
 */
int8_t STORAGE_GetMaxLun_FS(void) { return (STORAGE_LUN_NBR - 1); }

/**
 * @}
 */
