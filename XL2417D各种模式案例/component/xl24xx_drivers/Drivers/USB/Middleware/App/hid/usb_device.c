/*!
 * \file      usb_device.c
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

/*-----------------------------------------------------------------------------------
                                       INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "usb_device.h"
#include "usbd_core.h"
#include "usbd_desc.h"
#include "usbd_hid.h"

/*------------------------------------------------------------------------------------
                                             Macros
 -------------------------------------------------------------------------------------*/
#if ((HID_CLASS_MODE & HID_MOUSE) == HID_MOUSE)
#define CURSOR_STEP  2U
#define CURSOR_WIDTH 200U
#elif ((HID_CLASS_MODE & HID_KEYBOARD) == HID_KEYBOARD)
#define KEY_CAPS_DATA 0x39
#endif

/*------------------------------------------------------------------------------------
                                         Global Variables
 -------------------------------------------------------------------------------------*/
/* USB Device Core handle declaration. */
USBD_HandleTypeDef hUsbDeviceFS;

/*------------------------------------------------------------------------------------
                                            Functions
 -------------------------------------------------------------------------------------*/
/**
 * @brief     This function handles USB On The Go FS global interrupt.
 * @param     void
 * @retval    void
 */
void USB_Handler(void) { HAL_PCD_IRQHandler(&hpcd_USB_OTG_FS); }

/**
 * @brief     Init USB device Library, add supported class and start the library
 * @param     void
 * @retval    void
 */
void USB_DEVICE_Init(void)
{
    /* Init Device Library, add supported class and start the library. */
    if (USBD_Init(&hUsbDeviceFS, &FS_Desc, DEVICE_FS) != USBD_OK) {
        Error_Handler();
    }
    if (USBD_RegisterClass(&hUsbDeviceFS, &USBD_HID) != USBD_OK) {
        Error_Handler();
    }
    if (USBD_Start(&hUsbDeviceFS) != USBD_OK) {
        Error_Handler();
    }
}

#if ((HID_CLASS_MODE & HID_MOUSE) == HID_MOUSE)
/**
 * @brief       Mouse get pointer datas
 * @param       uint8_t *pbuf
 * @retval      void
 */
void GetPointerData(uint8_t *pbuf)
{
    static int32_t move_cnt = 0;
    static uint8_t step_x_y = 0;
    static int8_t x = 0, y = 0;
    static uint16_t cnt = 0;

    move_cnt++;
    if (move_cnt > CURSOR_WIDTH) {
        step_x_y++;
        step_x_y = step_x_y % 4;
        move_cnt = 0;
    }
    switch (step_x_y) {
    case 0: {
        y = 0;
        x = CURSOR_STEP;

    } break;

    case 1: {
        x = 0;
        y = CURSOR_STEP;

    } break;

    case 2: {

        y = 0;
        x = (int8_t)(-CURSOR_STEP);

    } break;

    case 3: {
        x = 0;
        y = (int8_t)(-CURSOR_STEP);

    } break;
    }
    cnt++;
    pbuf[0] = 0; // 1;
    if (cnt > 1000) {
        pbuf[0] = 16; // 17;
        cnt     = 0;
    }

    pbuf[1] = x;
    pbuf[2] = y;
    pbuf[3] = 0;
}

/**
 * @brief     Usb mouse test send report
 * @param     void
 * @retval    void
 */
void USB_Mouse_Test_SendReport(void)
{
    uint8_t buff[4] = {0};

    USBD_HID_SendReport(&hUsbDeviceFS, HID_EPIN_ADDR, buff, HID_EPIN_SIZE);
}
#endif

#if ((HID_CLASS_MODE & HID_KEYBOARD) == HID_KEYBOARD)
/**
 * @brief     Usb Keyboard test send report
 * @param     void
 * @retval    void
 */
void USB_Keyboard_Test_SendReport(eKeyState key_sta)
{
    uint8_t buff[HID_EPIN_SIZE] = {0};

    if (key_sta == KEY_PRESS) {
        buff[2] = KEY_CAPS_DATA;
        USBD_HID_SendReport(&hUsbDeviceFS, HID_EPIN_ADDR, buff, HID_EPIN_SIZE);
    } else if (key_sta == KEY_RELEASE) {
        USBD_HID_SendReport(&hUsbDeviceFS, HID_EPIN_ADDR, buff, HID_EPIN_SIZE);
    } else if (key_sta == KEY_HOLD_PRESS) {
        return;
    }
}
#endif

#if (HID_CLASS_MODE == HID_CUSTOM)
/**
 * @brief     Usb custom hid test send report
 * @param     void
 * @retval    void
 */
void USB_Custom_Test_SendReport(void)
{
    uint8_t usb_tx_data[64] = {0};
    //    usb_tx_data[0] = 0x01;
    for (uint8_t i = 0; i < 64; i++)
        usb_tx_data[i] = i;

    USBD_HID_SendReport(&hUsbDeviceFS, HID_EPIN_ADDR, usb_tx_data, 64);
}
#endif
