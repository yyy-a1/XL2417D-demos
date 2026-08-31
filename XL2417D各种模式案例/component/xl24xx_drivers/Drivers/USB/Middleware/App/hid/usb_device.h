/*!
 * \file      usb_device.h
 *
 * \brief     Target usb device implementation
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
#ifndef __USB_DEVICE_H__
#define __USB_DEVICE_H__

#ifdef __cplusplus
extern "C" {
#endif

/*-----------------------------------------------------------------------------------
	                               INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "usbd_def.h"
    
    
extern USBD_HandleTypeDef hUsbDeviceFS;
    
typedef enum {
    KEY_RELEASE = 0,
    KEY_PRESS,
    KEY_HOLD_PRESS
} eKeyState;   


extern USBD_HandleTypeDef hUsbDeviceFS;

/*------------------------------------------------------------------------------------
	                                Exported Functions
 -------------------------------------------------------------------------------------*/ 
void USB_DEVICE_Init( void );

void USB_Mouse_Test_SendReport( void );
void USB_Keyboard_Test_SendReport(eKeyState key_sta);
void USB_Custom_Test_SendReport( void );

void GetPointerData(uint8_t *pbuf);

#ifdef __cplusplus
}
#endif

#endif /* __USB_DEVICE_H__ */

