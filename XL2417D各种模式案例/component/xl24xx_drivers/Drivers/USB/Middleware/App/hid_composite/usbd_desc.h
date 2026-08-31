/*!
 * \file      usbd_desc.h
 *
 * \brief     Target the USB device descriptors implementation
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
#ifndef __USBD_DESC__C__
#define __USBD_DESC__C__

#ifdef __cplusplus
 extern "C" {
#endif

/*-----------------------------------------------------------------------------------
	                               INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
 #include "usbd_def.h"

/*------------------------------------------------------------------------------------
	                                    Macros
 -------------------------------------------------------------------------------------*/
/** @defgroup USBD_DESC_Exported_Constants USBD_DESC_Exported_Constants
  * @brief Constants.
  * @{
  */
#if (HID_CLASS_MODE == HID_MOUSE)
#define  VID_VAL                     1155
#define  LANG_ID_STR                 1033
#define  PID_FS_VAL                  17799

#define  DEVICE_ID1                  0x20220000
#define  DEVICE_ID2                  0x1D0000
#define  DEVICE_ID3                  0x1122
#elif (HID_CLASS_MODE == HID_KEYBOARD)
#define  VID_VAL                     1155
#define  LANG_ID_STR                 1033
#define  PID_FS_VAL                  17780

#define  DEVICE_ID1                  0x20220000
#define  DEVICE_ID2                  0x1F0000
#define  DEVICE_ID3                  0x1123
#elif (HID_CLASS_MODE == HID_CUSTOM)
#define  VID_VAL                     1155
#define  LANG_ID_STR                 1033
#define  PID_FS_VAL                  17781

#define  DEVICE_ID1                  0x20220000
#define  DEVICE_ID2                  0x1F0000
#define  DEVICE_ID3                  0x1124
#elif (HID_CLASS_MODE == (HID_MOUSE | HID_CUSTOM))
#define  VID_VAL                     1156
#define  LANG_ID_STR                 1033
#define  PID_FS_VAL                  22353

#define  DEVICE_ID1                  0x20220000
#define  DEVICE_ID2                  0x1E0000
#define  DEVICE_ID3                  0x1123
#elif (HID_CLASS_MODE == (HID_KEYBOARD | HID_CUSTOM))
#define  VID_VAL                     1156
#define  LANG_ID_STR                 1033
#define  PID_FS_VAL                  22354

#define  DEVICE_ID1                  0x20220000
#define  DEVICE_ID2                  0x200000
#define  DEVICE_ID3                  0x1215
#elif (HID_CLASS_MODE == (HID_KEYBOARD | HID_MOUSE))
#define  VID_VAL                     1157
#define  LANG_ID_STR                 1033
#define  PID_FS_VAL                  22355

#define  DEVICE_ID1                  0x20230000
#define  DEVICE_ID2                  0x210000
#define  DEVICE_ID3                  0x0228
#elif (HID_CLASS_MODE == HID_DOUBLE_CUSTOM)
#define  VID_VAL                     1158
#define  LANG_ID_STR                 1033
#define  PID_FS_VAL                  22356

#define  DEVICE_ID1                  0x20230000
#define  DEVICE_ID2                  0x210000
#define  DEVICE_ID3                  0x0816
#endif

#define  DEV_CLASS                   0x00
#define  DEV_SUB_CLASS               0x00
#define  DEV_PROTOCOL                0x00

#define  USB_SIZ_STRING_SERIAL       0x1A

/**
  * @}
  */

/*------------------------------------------------------------------------------------
	                                 Global Variables
 -------------------------------------------------------------------------------------*/
/** Descriptor for the Usb device. */
extern USBD_DescriptorsTypeDef FS_Desc;

/**
  * @}
  */

#ifdef __cplusplus
}
#endif

#endif /* __USBD_DESC__C__ */

