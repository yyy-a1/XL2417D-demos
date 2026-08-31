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
#define CURSOR_STEP  2U
#define CURSOR_WIDTH 200U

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
    if (cnt > 1000) {
        if (pbuf[0] != 16)
            pbuf[0] = 16;
        else
            pbuf[0] = 0;

        cnt = 0;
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
#if (HID_CLASS_MODE == (HID_KEYBOARD | HID_MOUSE))
    USBD_Mouse_HID_SendReport(&hUsbDeviceFS, buff, HID_EP2IN_SIZE);
#elif (HID_CLASS_MODE == (HID_CUSTOM | HID_MOUSE))
    USBD_Mouse_HID_SendReport(&hUsbDeviceFS, buff, HID_EPIN_SIZE);
#endif
}
#endif

#if ((HID_CLASS_MODE & HID_CUSTOM) == HID_CUSTOM)
#define CUSTOM_SR_LEN 64U
/**
 * @brief     Usb custom hid test send report
 * @param     void
 * @retval    void
 */
void USB_Custom_Test_SendReport(void)
{
    uint8_t usb_tx_data[CUSTOM_SR_LEN] = {0};
    for (uint8_t i = 0; i < CUSTOM_SR_LEN; i++)
        usb_tx_data[i] = i;
    USBD_Custom_HID_SendReport(&hUsbDeviceFS, usb_tx_data, CUSTOM_SR_LEN);
}
#endif

#if (HID_CLASS_MODE == HID_DOUBLE_CUSTOM)
/**
 * @brief     Usb custom1 hid test send report
 * @param     void
 * @retval    void
 */
void USB_Custom1_Test_SendReport(void)
{
    uint8_t usb_tx_data[64] = {0};
    usb_tx_data[0]          = 0x81;
    for (uint8_t i = 1; i < 64; i++)
        usb_tx_data[i] = i;
    USBD_Custom1_HID_SendReport(&hUsbDeviceFS, usb_tx_data, 64);
}

/**
 * @brief     Usb custom2 hid test send report
 * @param     void
 * @retval    void
 */
void USB_Custom2_Test_SendReport(void)
{
    uint8_t usb_tx_data[64] = {0};
    usb_tx_data[0]          = 0x82;
    for (uint8_t i = 1; i < 64; i++)
        usb_tx_data[i] = i;
    USBD_Custom2_HID_SendReport(&hUsbDeviceFS, usb_tx_data, 64);
}
#endif
