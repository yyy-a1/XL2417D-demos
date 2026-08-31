/*!
 * \file      usbd_hid.c
 *
 * \brief     This file provides the HID core functions.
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
 *
 *
 *  @verbatim
 *
 *          ===================================================================
 *                                HID Class  Description
 *          ===================================================================
 *           This module manages the HID class V1.11 following the "Device Class
 * Definition for Human Interface Devices (HID) Version 1.11 Jun 27, 2001". This
 * driver implements the following aspects of the specification:
 *             - The Boot Interface Subclass
 *             - The Mouse protocol
 *             - Usage Page : Generic Desktop
 *             - Usage : Keyboard
 *             - Collection : Application
 *
 * @note     In HS mode and when the DMA is used, all variables and data
 * structures dealing with the DMA during the transaction process should be
 * 32-bit aligned.
 *
 *  @endverbatim
 *
 */

/*-----------------------------------------------------------------------------------
                                       INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "usbd_hid.h"
#include "usbd_ctlreq.h"

/*-----------------------------------------------------------------------------------
                                         Func Prototype
 ------------------------------------------------------------------------------------*/
/** @defgroup USBD_HID_Private_FunctionPrototypes
 * @{
 */

static uint8_t USBD_HID_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx);
static uint8_t USBD_HID_DeInit(USBD_HandleTypeDef *pdev, uint8_t cfgidx);
static uint8_t USBD_HID_Setup(USBD_HandleTypeDef *pdev,
                              USBD_SetupReqTypedef *req);
static uint8_t USBD_HID_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum);

static uint8_t *USBD_HID_GetFSCfgDesc(uint16_t *length);
static uint8_t *USBD_HID_GetHSCfgDesc(uint16_t *length);
static uint8_t *USBD_HID_GetOtherSpeedCfgDesc(uint16_t *length);
static uint8_t *USBD_HID_GetDeviceQualifierDesc(uint16_t *length);

#if (HID_CLASS_MODE == (HID_MOUSE | HID_KEYBOARD))
static uint8_t USBD_HID_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum);
void HID_Switch_Mouse(USBD_HandleTypeDef *pdev);
static uint8_t USBD_Mouse_HID_Setup(USBD_HandleTypeDef *pdev,
                                    USBD_SetupReqTypedef *req);
void HID_Switch_Keyboard(USBD_HandleTypeDef *pdev);
static uint8_t USBD_Keyboard_HID_Setup(USBD_HandleTypeDef *pdev,
                                       USBD_SetupReqTypedef *req);
#elif (HID_CLASS_MODE == (HID_MOUSE | HID_CUSTOM))
static uint8_t USBD_HID_EP0_RxReady(USBD_HandleTypeDef *pdev);
static uint8_t USBD_HID_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum);

void HID_Switch_Mouse(USBD_HandleTypeDef *pdev);
static uint8_t USBD_Mouse_HID_Setup(USBD_HandleTypeDef *pdev,
                                    USBD_SetupReqTypedef *req);

void HID_Switch_Custom(USBD_HandleTypeDef *pdev);
static uint8_t USBD_Custom_HID_Setup(USBD_HandleTypeDef *pdev,
                                     USBD_SetupReqTypedef *req);
uint8_t USBD_Custom_HID_ReceivePacket(USBD_HandleTypeDef *pdev);
#elif (HID_CLASS_MODE == HID_DOUBLE_CUSTOM)
static uint8_t USBD_HID_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum);
static uint8_t USBD_HID_EP0_RxReady(USBD_HandleTypeDef *pdev);
#endif

/*------------------------------------------------------------------------------------
                                          Local Variables
 -------------------------------------------------------------------------------------*/
/** @defgroup USBD_HID_Private_Variables
 * @{
 */

USBD_ClassTypeDef USBD_HID = {
    USBD_HID_Init,
    USBD_HID_DeInit,
    USBD_HID_Setup,
    NULL, /* EP0_TxSent */
#if (HID_CLASS_MODE == (HID_MOUSE | HID_KEYBOARD))
    NULL,             /* EP0_RxReady */
    USBD_HID_DataIn,  /* DataIn */
    USBD_HID_DataOut, /* DataOut */
#elif ((HID_CLASS_MODE == HID_DOUBLE_CUSTOM) ||                                \
       (HID_CLASS_MODE == (HID_MOUSE | HID_CUSTOM)))
    USBD_HID_EP0_RxReady, /*EP0_RxReady*/
    USBD_HID_DataIn,      /* DataIn */
    USBD_HID_DataOut,     /* DataOut */
#endif
    NULL, /* SOF */
    NULL,
    NULL,
    USBD_HID_GetHSCfgDesc,
    USBD_HID_GetFSCfgDesc,
    USBD_HID_GetOtherSpeedCfgDesc,
    USBD_HID_GetDeviceQualifierDesc,
};

#if (HID_CLASS_MODE == (HID_MOUSE | HID_KEYBOARD))
/* USB HID device FS Configuration Descriptor */
__ALIGN_BEGIN static uint8_t
    USBD_HID_CfgDesc[USB_HID_CONFIG_DESC_SIZ] __ALIGN_END = {
        0x09, /* bLength: Configuration Descriptor size */
        USB_DESC_TYPE_CONFIGURATION, /* bDescriptorType: Configuration */
        USB_HID_CONFIG_DESC_SIZ,     /* wTotalLength: Bytes returned */
        0x00, 0x02,                  /* bNumInterfaces: 2 interface */
        0x01, /* bConfigurationValue: Configuration value */
        0x00, /* iConfiguration: Index of string descriptor
                 describing the configuration */
#if (USBD_SELF_POWERED == 1U)
        0xE0, /* bmAttributes: Bus Powered according to user configuration */
#else
        0xA0, /* bmAttributes: Bus Powered according to user configuration */
#endif                  /* USBD_SELF_POWERED */
        USBD_MAX_POWER, /* MaxPower (mA) */

        /************** Descriptor of Keyboard interface ****************/
        /* 09 */
        0x09,                    /* bLength: Interface Descriptor size */
        USB_DESC_TYPE_INTERFACE, /* bDescriptorType: Interface descriptor type
                                  */
        0x00,                    /* bInterfaceNumber: Number of Interface */
        0x00,                    /* bAlternateSetting: Alternate setting */
        0x02,                    /* bNumEndpoints */
        0x03,                    /* bInterfaceClass: HID */
        0x01,                    /* bInterfaceSubClass : 1=BOOT, 0=no boot */
        0x01, /* nInterfaceProtocol : 0=none, 1=keyboard, 2=mouse */
        0,    /* iInterface: Index of string descriptor */
        /******************** Descriptor of Keyboard HID ********************/
        /* 18 */
        0x09,                /* bLength: HID Descriptor size */
        HID_DESCRIPTOR_TYPE, /* bDescriptorType: HID */
        0x11,                /* bcdHID: HID Class Spec release number */
        0x01, 0x00,          /* bCountryCode: Hardware target country */
        0x01, /* bNumDescriptors: Number of HID class descriptors to follow */
        0x22, /* bDescriptorType */
        HID_KEYBOARD_REPORT_DESC_SIZE, /* wItemLength: Total length of Report
                                          descriptor */
        0x00,
        /******************** Descriptor of Keyboard endpoint
         ********************/
        /* 27 */
        0x07,                     /* bLength: Endpoint Descriptor size */
        USB_DESC_TYPE_ENDPOINT,   /* bDescriptorType:*/
        HID_EP1IN_ADDR,           /* bEndpointAddress: Endpoint Address (IN) */
        0x03,                     /* bmAttributes: Interrupt endpoint */
        HID_EP1IN_SIZE,           /* wMaxPacketSize: 4 Byte max */
        0x00, HID_FS_K_BINTERVAL, /* bInterval: Polling Interval */
        /* 34 */
        0x07,                     /* bLength: Endpoint Descriptor size */
        USB_DESC_TYPE_ENDPOINT,   /* bDescriptorType:*/
        HID_EP1OUT_ADDR,          /* bEndpointAddress: Endpoint Address (IN) */
        0x03,                     /* bmAttributes: Interrupt endpoint */
        HID_EP1OUT_SIZE,          /* wMaxPacketSize: 4 Byte max */
        0x00, HID_FS_K_BINTERVAL, /* bInterval: Polling Interval */
        /* 41 */
        /************** Descriptor of Joystick Mouse interface ****************/
        /* 09 */
        0x09,                    /* bLength: Interface Descriptor size */
        USB_DESC_TYPE_INTERFACE, /* bDescriptorType: Interface descriptor type
                                  */
        0x01,                    /* bInterfaceNumber: Number of Interface */
        0x00,                    /* bAlternateSetting: Alternate setting */
        0x01,                    /* bNumEndpoints */
        0x03,                    /* bInterfaceClass: HID */
        0x01,                    /* bInterfaceSubClass : 1=BOOT, 0=no boot */
        0x02, /* nInterfaceProtocol : 0=none, 1=keyboard, 2=mouse */
        0,    /* iInterface: Index of string descriptor */
        /******************** Descriptor of Joystick Mouse HID
         ********************/
        /* 18 */
        0x09,                /* bLength: HID Descriptor size */
        HID_DESCRIPTOR_TYPE, /* bDescriptorType: HID */
        0x11,                /* bcdHID: HID Class Spec release number */
        0x01, 0x00,          /* bCountryCode: Hardware target country */
        0x01, /* bNumDescriptors: Number of HID class descriptors to follow */
        0x22, /* bDescriptorType */
        HID_MOUSE_REPORT_DESC_SIZE, /* wItemLength: Total length of Report
                                       descriptor */
        0x00,
        /******************** Descriptor of Mouse endpoint ********************/
        /* 27 */
        0x07,                     /* bLength: Endpoint Descriptor size */
        USB_DESC_TYPE_ENDPOINT,   /* bDescriptorType:*/
        HID_EP2IN_ADDR,           /* bEndpointAddress: Endpoint Address (IN) */
        0x03,                     /* bmAttributes: Interrupt endpoint */
        HID_EP2IN_SIZE,           /* wMaxPacketSize: 4 Bytes max */
        0x00, HID_FS_M_BINTERVAL, /* bInterval: Polling Interval */
                                  /* 34 */
};
#endif /* HID_MOUSE | HID_KEYBOARD */

#if (HID_CLASS_MODE == (HID_MOUSE | HID_CUSTOM))
/* USB HID device FS Configuration Descriptor */
__ALIGN_BEGIN static uint8_t
    USBD_HID_CfgDesc[USB_HID_CONFIG_DESC_SIZ] __ALIGN_END = {
        0x09, /* bLength: Configuration Descriptor size */
        USB_DESC_TYPE_CONFIGURATION, /* bDescriptorType: Configuration */
        USB_HID_CONFIG_DESC_SIZ,     /* wTotalLength: Bytes returned */
        0x00, 0x02,                  /* bNumInterfaces: 1 interface */
        0x01, /* bConfigurationValue: Configuration value */
        0x00, /* iConfiguration: Index of string descriptor
                 describing the configuration */
#if (USBD_SELF_POWERED == 1U)
        0xE0, /* bmAttributes: Bus Powered according to user configuration */
#else
  0xA0,                                               /* bmAttributes: Bus Powered according to user configuration */
#endif                  /* USBD_SELF_POWERED */
        USBD_MAX_POWER, /* MaxPower (mA) */
#if ((HID_CLASS_MODE & HID_MOUSE) == HID_MOUSE)
        /************** Descriptor of Joystick Mouse interface ****************/
        /* 09 */
        0x09,                    /* bLength: Interface Descriptor size */
        USB_DESC_TYPE_INTERFACE, /* bDescriptorType: Interface descriptor type
                                  */
        0x00,                    /* bInterfaceNumber: Number of Interface */
        0x00,                    /* bAlternateSetting: Alternate setting */
        0x01,                    /* bNumEndpoints */
        0x03,                    /* bInterfaceClass: HID */
        0x01,                    /* bInterfaceSubClass : 1=BOOT, 0=no boot */
        0x02, /* nInterfaceProtocol : 0=none, 1=keyboard, 2=mouse */
        0,    /* iInterface: Index of string descriptor */
        /******************** Descriptor of Joystick Mouse HID
         ********************/
        /* 18 */
        0x09,                /* bLength: HID Descriptor size */
        HID_DESCRIPTOR_TYPE, /* bDescriptorType: HID */
        0x11,                /* bcdHID: HID Class Spec release number */
        0x01, 0x00,          /* bCountryCode: Hardware target country */
        0x01, /* bNumDescriptors: Number of HID class descriptors to follow */
        0x22, /* bDescriptorType */
        HID_MOUSE_REPORT_DESC_SIZE, /* wItemLength: Total length of Report
                                       descriptor */
        0x00,
        /******************** Descriptor of Mouse endpoint ********************/
        /* 27 */
        0x07,                   /* bLength: Endpoint Descriptor size */
        USB_DESC_TYPE_ENDPOINT, /* bDescriptorType:*/

        HID_EPIN_ADDR,          /* bEndpointAddress: Endpoint Address (IN) */
        0x03,                   /* bmAttributes: Interrupt endpoint */
        HID_EPIN_SIZE,          /* wMaxPacketSize: 4 Bytes max */
        0x00, HID_FS_BINTERVAL, /* bInterval: Polling Interval */
/* 34 */
#endif /* HID_MOUSE */
#if ((HID_CLASS_MODE & HID_CUSTOM) == HID_CUSTOM)
        /************** Descriptor of CUSTOM HID interface ****************/
        0x09,                    /* bLength: Interface Descriptor size*/
        USB_DESC_TYPE_INTERFACE, /* bDescriptorType: Interface descriptor type
                                  */
        0x01,                    /* bInterfaceNumber: Number of Interface */
        0x00,                    /* bAlternateSetting: Alternate setting */
        0x02,                    /* bNumEndpoints*/
        0x03,                    /* bInterfaceClass: CUSTOM_HID */
        0x00,                    /* bInterfaceSubClass : 1=BOOT, 0=no boot */
        0x00, /* nInterfaceProtocol : 0=none, 1=keyboard, 2=mouse */
        0x00, /* iInterface: Index of string descriptor */
        /******************** Descriptor of CUSTOM_HID
         *************************/
        /* 43 */
        0x09,                /* bLength: CUSTOM_HID Descriptor size */
        HID_DESCRIPTOR_TYPE, /* bDescriptorType: CUSTOM_HID */
        0x11, /* bCUSTOM_HIDUSTOM_HID: CUSTOM_HID Class Spec release number */
        0x01, 0x00, /* bCountryCode: Hardware target country */
        0x01,       /* bNumDescriptors: Number of CUSTOM_HID class descriptors
                       to follow */
        0x22,       /* bDescriptorType */
        USBD_CUSTOM_REPORT_DESC_SIZE, /* wItemLength: Total length of Report
                                         descriptor */
        0x00,
        /******************** Descriptor of Custom HID endpoints
         ********************/
        /* 52 */
        0x07,                   /* bLength: Endpoint Descriptor size */
        USB_DESC_TYPE_ENDPOINT, /* bDescriptorType: */

        CUSTOM_HID_EPIN_ADDR, /* bEndpointAddress: Endpoint Address (IN) */
        0x03,                 /* bmAttributes: Interrupt endpoint */
        CUSTOM_HID_EPIN_SIZE, /* wMaxPacketSize: 64 Bytes max */
        0x00, CUSTOM_HID_FS_BINTERVAL, /* bInterval: Polling Interval */
        /* 59 */
        0x07,                   /* bLength: Endpoint Descriptor size */
        USB_DESC_TYPE_ENDPOINT, /* bDescriptorType: */
        CUSTOM_HID_EPOUT_ADDR,  /* bEndpointAddress: Endpoint Address (OUT) */
        0x03,                   /* bmAttributes: Interrupt endpoint */
        CUSTOM_HID_EPOUT_SIZE,  /* wMaxPacketSize: 2 Bytes max  */
        0x00, CUSTOM_HID_FS_BINTERVAL, /* bInterval: Polling Interval */
/* 66 */
#endif /* HID_CUSTOM */
};
#endif /* HID_MOUSE | HID_CUSTOM  */

#if (HID_CLASS_MODE == HID_DOUBLE_CUSTOM)
/* USB HID device FS Configuration Descriptor */
__ALIGN_BEGIN static uint8_t
    USBD_HID_CfgDesc[USB_HID_CONFIG_DESC_SIZ] __ALIGN_END = {
        0x09, /* bLength: Configuration Descriptor size */
        USB_DESC_TYPE_CONFIGURATION, /* bDescriptorType: Configuration */
        USB_HID_CONFIG_DESC_SIZ,     /* wTotalLength: Bytes returned */
        0x00,
        0x02, /* bNumInterfaces: 2 interface */
        0x01, /* bConfigurationValue: Configuration value */
        0x00, /* iConfiguration: Index of string descriptor
                 describing the configuration */
#if (USBD_SELF_POWERED == 1U)
        0xE0, /* bmAttributes: Bus Powered according to user configuration */
#else
        0xA0, /* bmAttributes: Bus Powered according to user configuration */
#endif /* USBD_SELF_POWERED */
        USBD_MAX_POWER,
        /************** Descriptor of CUSTOM HID interface ****************/
        0x09,                    /* bLength: Interface Descriptor size*/
        USB_DESC_TYPE_INTERFACE, /* bDescriptorType: Interface descriptor type
                                  */
        0x00,                    /* bInterfaceNumber: Number of Interface */
        0x00,                    /* bAlternateSetting: Alternate setting */
        0x02,                    /* bNumEndpoints*/
        0x03,                    /* bInterfaceClass: CUSTOM_HID */
        0x00,                    /* bInterfaceSubClass : 1=BOOT, 0=no boot */
        0x00, /* nInterfaceProtocol : 0=none, 1=keyboard, 2=mouse */
        0x00, /* iInterface: Index of string descriptor */
        /******************** Descriptor of CUSTOM_HID
         *************************/
        0x09,                /* bLength: CUSTOM_HID Descriptor size */
        HID_DESCRIPTOR_TYPE, /* bDescriptorType: CUSTOM_HID */
        0x11, /* bCUSTOM_HIDUSTOM_HID: CUSTOM_HID Class Spec release number */
        0x01,
        0x00, /* bCountryCode: Hardware target country */
        0x01, /* bNumDescriptors: Number of CUSTOM_HID class descriptors to
                 follow */
        0x22, /* bDescriptorType */
        USBD_CUSTOM_REPORT_DESC_SIZE, /* wItemLength: Total length of Report
                                         descriptor */
        0x00,
        /******************** Descriptor of Custom HID endpoints
         ********************/

        0x07,                   /* bLength: Endpoint Descriptor size */
        USB_DESC_TYPE_ENDPOINT, /* bDescriptorType: */

        HID_EPIN_ADDR, /* bEndpointAddress: Endpoint Address (IN) */
        0x03,          /* bmAttributes: Interrupt endpoint */
        HID_EPIN_SIZE, /* wMaxPacketSize: 64 Bytes max */
        0x00,
        HID_FS_BINTERVAL, /* bInterval: Polling Interval */

        0x07,                   /* bLength: Endpoint Descriptor size */
        USB_DESC_TYPE_ENDPOINT, /* bDescriptorType: */
        HID_EPOUT_ADDR,         /* bEndpointAddress: Endpoint Address (OUT) */
        0x03,                   /* bmAttributes: Interrupt endpoint */
        HID_EPOUT_SIZE,         /* wMaxPacketSize: 2 Bytes max  */
        0x00,
        HID_FS_BINTERVAL,

        /******************** Descriptor of CUSTOM HID interface
         ********************/
        0x09,                    /* bLength: Interface Descriptor size*/
        USB_DESC_TYPE_INTERFACE, /* bDescriptorType: Interface descriptor type
                                  */
        0x01,                    /* bInterfaceNumber: Number of Interface */
        0x00,                    /* bAlternateSetting: Alternate setting */
        0x02,                    /* bNumEndpoints*/
        0x03,                    /* bInterfaceClass: CUSTOM_HID */
        0x00,                    /* bInterfaceSubClass : 1=BOOT, 0=no boot */
        0x00, /* nInterfaceProtocol : 0=none, 1=keyboard, 2=mouse */
        0x00, /* iInterface: Index of string descriptor */
        /******************** Descriptor of CUSTOM_HID
         *************************/

        0x09,                /* bLength: CUSTOM_HID Descriptor size */
        HID_DESCRIPTOR_TYPE, /* bDescriptorType: CUSTOM_HID */
        0x11, /* bCUSTOM_HIDUSTOM_HID: CUSTOM_HID Class Spec release number */
        0x01,
        0x00, /* bCountryCode: Hardware target country */
        0x01, /* bNumDescriptors: Number of CUSTOM_HID class descriptors to
                 follow */
        0x22, /* bDescriptorType */
        USBD_CUSTOM_REPORT_DESC_SIZE, /* wItemLength: Total length of Report
                                         descriptor */
        0x00,
        /******************** Descriptor of Custom HID endpoints
         ********************/

        0x07,                   /* bLength: Endpoint Descriptor size */
        USB_DESC_TYPE_ENDPOINT, /* bDescriptorType: */

        HID_EP2IN_ADDR, /* bEndpointAddress: Endpoint Address (IN) */
        0x03,           /* bmAttributes: Interrupt endpoint */
        HID_EP2IN_SIZE, /* wMaxPacketSize: 64 Bytes max */
        0x00,
        HID_FS_BINTERVAL, /* bInterval: Polling Interval */

        0x07,                   /* bLength: Endpoint Descriptor size */
        USB_DESC_TYPE_ENDPOINT, /* bDescriptorType: */
        HID_EP2OUT_ADDR,        /* bEndpointAddress: Endpoint Address (OUT) */
        0x03,                   /* bmAttributes: Interrupt endpoint */
        HID_EP2OUT_SIZE,        /* wMaxPacketSize: 2 Bytes max  */
        0x00,
        HID_FS_BINTERVAL,
};

#endif /* HID_DOUBLE_CUSTOM  */

#if ((HID_CLASS_MODE & HID_MOUSE) == HID_MOUSE)
/* USB HID device Configuration Descriptor */
__ALIGN_BEGIN static uint8_t USBD_Mouse_HID_Desc[USB_HID_DESC_SIZ] __ALIGN_END =
    {
        /* 18 */
        0x09,                /* bLength: HID Descriptor size */
        HID_DESCRIPTOR_TYPE, /* bDescriptorType: HID */
        0x11,                /* bcdHID: HID Class Spec release number */
        0x01,
        0x00, /* bCountryCode: Hardware target country */
        0x01, /* bNumDescriptors: Number of HID class descriptors to follow */
        0x22, /* bDescriptorType */
        HID_MOUSE_REPORT_DESC_SIZE, /* wItemLength: Total length of Report
                                       descriptor */
        0x00,
};
#endif

#if ((HID_CLASS_MODE & HID_KEYBOARD) == HID_KEYBOARD)
/* USB HID device Configuration Descriptor */
__ALIGN_BEGIN static uint8_t
    USBD_Keyboard_HID_Desc[USB_HID_DESC_SIZ] __ALIGN_END = {
        /* 18 */
        0x09,                /* bLength: HID Descriptor size */
        HID_DESCRIPTOR_TYPE, /* bDescriptorType: HID */
        0x11,                /* bcdHID: HID Class Spec release number */
        0x01,
        0x00, /* bCountryCode: Hardware target country */
        0x01, /* bNumDescriptors: Number of HID class descriptors to follow */
        0x22, /* bDescriptorType */
        HID_KEYBOARD_REPORT_DESC_SIZE, /* wItemLength: Total length of Report
                                          descriptor */
        0x00,
};
#endif

#if ((HID_CLASS_MODE & HID_CUSTOM) == HID_CUSTOM)
/* USB HID device Configuration Descriptor */
__ALIGN_BEGIN static uint8_t
    USBD_CUSTOM_HID_Desc[USB_HID_DESC_SIZ] __ALIGN_END = {
        /* 18 */
        0x09,                /* bLength: HID Descriptor size */
        HID_DESCRIPTOR_TYPE, /* bDescriptorType: HID */
        0x11,                /* bcdHID: HID Class Spec release number */
        0x01,
        0x00, /* bCountryCode: Hardware target country */
        0x01, /* bNumDescriptors: Number of HID class descriptors to follow */
        0x22, /* bDescriptorType */
        USBD_CUSTOM_REPORT_DESC_SIZE, /* wItemLength: Total length of Report
                                         descriptor */
        0x00,
};
#endif

#if ((HID_CLASS_MODE & HID_KEYBOARD) == HID_KEYBOARD)
__ALIGN_BEGIN static uint8_t
    HID_Keyboard_ReportDesc[HID_KEYBOARD_REPORT_DESC_SIZE] __ALIGN_END = {
        0x05,
        0x01, // Usage Page (Generic Desktop Ctrls)
        0x09,
        0x06, // Usage (Keyboard)
        0xA1,
        0x01, // Collection (Application)
        0x05,
        0x07, //   Usage Page (Kbrd/Keypad)
        0x19,
        0xE0, //   Usage Minimum (0xE0)
        0x29,
        0xE7, //   Usage Maximum (0xE7)
        0x15,
        0x00, //   Logical Minimum (0)
        0x25,
        0x01, //   Logical Maximum (1)
        0x75,
        0x01, //   Report Size (1)
        0x95,
        0x08, //   Report Count (8)
        0x81,
        0x02, //   Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null
              //   Position)
        0x95,
        0x01, //   Report Count (1)
        0x75,
        0x08, //   Report Size (8)
        0x81,
        0x03, //   Input (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null
              //   Position)
        0x95,
        0x05, //   Report Count (5)
        0x75,
        0x01, //   Report Size (1)
        0x05,
        0x08, //   Usage Page (LEDs)
        0x19,
        0x01, //   Usage Minimum (Num Lock)
        0x29,
        0x05, //   Usage Maximum (Kana)
        0x91,
        0x02, //   Output (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null
              //   Position,Non-volatile)
        0x95,
        0x01, //   Report Count (1)
        0x75,
        0x03, //   Report Size (3)
        0x91,
        0x03, //   Output (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null
              //   Position,Non-volatile)
        0x95,
        0x06, //   Report Count (6)
        0x75,
        0x08, //   Report Size (8)
        0x15,
        0x00, //   Logical Minimum (0)
        0x25,
        0x65, //   Logical Maximum (101)
        0x05,
        0x07, //   Usage Page (Kbrd/Keypad)
        0x19,
        0x00, //   Usage Minimum (Reserved (no event indicated))
        0x29,
        0x65, //   Usage Maximum (0x65)
        0x81,
        0x00, //   Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null
              //   Position)
        0xC0, // End Collection

        // 63 bytes
};
#endif /* HID_KEYBOARD */

#if ((HID_CLASS_MODE & HID_MOUSE) == HID_MOUSE)
__ALIGN_BEGIN static uint8_t
    HID_MOUSE_ReportDesc[HID_MOUSE_REPORT_DESC_SIZE] __ALIGN_END = {
        0x05, 0x01, /* Usage Page (Generic Desktop Ctrls)     */
        0x09, 0x02, /* Usage (Mouse)                          */
        0xA1, 0x01, /* Collection (Application)               */
        0x09, 0x01, /*   Usage (Pointer)                      */
        0xA1, 0x00, /*   Collection (Physical)                */
        0x05, 0x09, /*     Usage Page (Button)                */
        0x19, 0x01, /*     Usage Minimum (0x01)               */
        0x29, 0x05, // 0x03,        /*     Usage Maximum (0x03)               */
        0x15, 0x00, /*     Logical Minimum (0)                */
        0x25, 0x01, /*     Logical Maximum (1)                */
        0x95, 0x05, // 0x03,        /*     Report Count (3)                   */
        0x75, 0x01, /*     Report Size (1)                    */
        0x81, 0x02, /*     Input (Data,Var,Abs)               */
        0x95, 0x01, /*     Report Count (1)                   */
        0x75, 0x03, // 0x05,        /*     Report Size (5)                    */
        0x81, 0x01, /*     Input (Const,Array,Abs)            */
        0x05, 0x01, /*     Usage Page (Generic Desktop Ctrls) */
        0x09, 0x30, /*     Usage (X)                          */
        0x09, 0x31, /*     Usage (Y)                          */
        0x09, 0x38, /*     Usage (Wheel)                      */
        0x15, 0x81, /*     Logical Minimum (-127)             */
        0x25, 0x7F, /*     Logical Maximum (127)              */
        0x75, 0x08, /*     Report Size (8)                    */
        0x95, 0x03, /*     Report Count (3)                   */
        0x81, 0x06, /*     Input (Data,Var,Rel)               */
        0xC0,       /*   End Collection                       */
        0x09, 0x3C, /*   Usage (Motion Wakeup)                */
        0x05, 0xFF, /*   Usage Page (Reserved 0xFF)           */
        0x09, 0x01, /*   Usage (0x01)                         */
        0x15, 0x00, /*   Logical Minimum (0)                  */
        0x25, 0x01, /*   Logical Maximum (1)                  */
        0x75, 0x01, /*   Report Size (1)                      */
        0x95, 0x02, /*   Report Count (2)                     */
        0xB1, 0x22, /*   Feature (Data,Var,Abs,NoWrp)         */
        0x75, 0x06, /*   Report Size (6)                      */
        0x95, 0x01, /*   Report Count (1)                     */
        0xB1, 0x01, /*   Feature (Const,Array,Abs,NoWrp)      */
        0xC0        /* End Collection                         */
};
#endif /* HID_MOUSE */

#if ((HID_CLASS_MODE & HID_CUSTOM == HID_CUSTOM) ||                            \
     (HID_CLASS_MODE == HID_DOUBLE_CUSTOM))
__ALIGN_BEGIN static uint8_t
    CUSTOM_HID_ReportDesc_FS[USBD_CUSTOM_REPORT_DESC_SIZE] __ALIGN_END = {
        0x06, 0x00,
        0xff, // USAGE_PAGE(Vendor Defined Page 1) ��ʾһ�����ı�ǩ֮�����;ҳ
        0x09,
        0x01, // USAGE(Vendor Usage 1) ��ʾһ������ID��־
        0xa1,
        0x01, // COLLECTION (Application) ��ʾӦ�ü��ϣ�������0xc0����

        0x09,
        0x01, // USAGE(Vendor Usage 1) ͬ��ͬ������
        0x15,
        0x00, // LOGICAL_MINIMUM (0) ͬ��ͬ������
        0x26, 0xff,
        0x00, // LOGICAL_MAXIMUM (255) ͬ��ͬ������
        0x95,
        0x40, // REPORT_COUNT (64) ͬ��REPORT_COUNT
        0x75,
        0x08, // REPORT_SIZE (8) ͬ��REPORT_SIZE
        0x81,
        0x02, // INPUT (Data,Var,Abs) ��ʾ USB Ҫ�������ݵ� PC �Ĺ���

        0x09,
        0x01, // USAGE(Vendor Usage 1) ÿ�����ܵ�һ������־
        0x15,
        0x00, // LOGICAL_MINIMUM (0)
              // ��ʾÿ������������С�޶�Ϊ
              // 0
        0x26, 0xff,
        0x00, // LOGICAL_MAXIMUM (255)
              // ��ʾÿ��������������޶�Ϊ 255
        0x95,
        0x40, // REPORT_COUNT (64) ÿ�ν������ݳ��ȣ������� 64 λ
        0x75,
        0x08, // REPORT_SIZE (8) �����ֶεĿ���Ϊ 8bit����ʾÿ����������ݵ����ݷ�ΧΪ
              // 0~0xffff
        0x91,
        0x02, // OUTPUT (Data,Var,Abs) ��ʾ USB Ҫ���� PC �����ݵĹ���

        0xc0 // END_COLLECTION
};
#endif

/* USB Standard Device Descriptor */
__ALIGN_BEGIN static uint8_t
    USBD_HID_DeviceQualifierDesc[USB_LEN_DEV_QUALIFIER_DESC] __ALIGN_END = {
        USB_LEN_DEV_QUALIFIER_DESC,
        USB_DESC_TYPE_DEVICE_QUALIFIER,
        0x00,
        0x02,
        0x00,
        0x00,
        0x00,
        0x40,
        0x01,
        0x00,
};

#if ((HID_CLASS_MODE & HID_KEYBOARD) == HID_KEYBOARD)
uint8_t Report_buff[1] = {0};
#endif

uint8_t Mouse_DataIn     = false;
uint8_t KeyBorad_DataOut = false;

/*------------------------------------------------------------------------------------
                                            Functions
 -------------------------------------------------------------------------------------*/
#if (HID_CLASS_MODE == (HID_MOUSE | HID_KEYBOARD))
/**
 * @brief  USBD_HID_Init
 *         Initialize the HID interface
 * @param  pdev: device instance
 * @param  cfgidx: Configuration index
 * @retval status
 */
static uint8_t USBD_HID_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
    UNUSED(cfgidx);

    USBD_HID_HandleTypeDef *hhid;

    /* Keyboard HID Init */
    HID_Switch_Keyboard(pdev);

    //    if (hhid == NULL)
    //    {
    //        pdev->pClassData = NULL;
    //        return (uint8_t)USBD_EMEM;
    //    }

    hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    pdev->ep_in[HID_EP1IN_ADDR & 0xFU].bInterval  = HID_FS_K_BINTERVAL;
    pdev->ep_in[HID_EP1OUT_ADDR & 0xFU].bInterval = HID_FS_K_BINTERVAL;
    (void)USBD_LL_OpenEP(pdev, HID_EP1IN_ADDR, USBD_EP_TYPE_INTR,
                         HID_EP1IN_SIZE);
    pdev->ep_in[HID_EP1IN_ADDR & 0xFU].is_used = 1U;
    (void)USBD_LL_OpenEP(pdev, HID_EP1OUT_ADDR, USBD_EP_TYPE_INTR,
                         HID_EP1OUT_SIZE);
    pdev->ep_in[HID_EP1OUT_ADDR & 0xFU].is_used = 1U;

    hhid->state                                 = HID_IDLE;
    /* Prepare Out endpoint to receive 1st packet */
    (void)USBD_LL_PrepareReceive(pdev, HID_EP1OUT_ADDR, Report_buff,
                                 USBD_HID_OUTREPORT_BUF_SIZE);

    /* Mouse HID Init */
    HID_Switch_Mouse(pdev);

    //    if (hhid == NULL)
    //    {
    //        pdev->pClassData = NULL;
    //        return (uint8_t)USBD_EMEM;
    //    }

    hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    pdev->ep_in[HID_EP2IN_ADDR & 0xFU].bInterval = HID_FS_M_BINTERVAL;
    (void)USBD_LL_OpenEP(pdev, HID_EP2IN_ADDR, USBD_EP_TYPE_INTR,
                         HID_EP2IN_SIZE);
    pdev->ep_in[HID_EP2IN_ADDR & 0xFU].is_used = 1U;

    hhid->state                                = HID_IDLE;

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_HID_DeInit
 *         DeInitialize the HID layer
 * @param  pdev: device instance
 * @param  cfgidx: Configuration index
 * @retval status
 */
static uint8_t USBD_HID_DeInit(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
    UNUSED(cfgidx);

    HID_Switch_Keyboard(pdev);

    /* Close HID EP1 IN */
    (void)USBD_LL_CloseEP(pdev, HID_EP1IN_ADDR);
    pdev->ep_in[HID_EP1IN_ADDR & 0xFU].is_used   = 0U;
    pdev->ep_in[HID_EP1IN_ADDR & 0xFU].bInterval = 0U;

    /* Close HID EP1 OUT */
    (void)USBD_LL_CloseEP(pdev, HID_EP1OUT_ADDR);
    pdev->ep_out[HID_EP1OUT_ADDR & 0xFU].is_used   = 0U;
    pdev->ep_out[HID_EP1OUT_ADDR & 0xFU].bInterval = 0U;

    /* Free allocated memory */
    if (pdev->pClassData != NULL) {
        (void)USBD_free(pdev->pClassData);
        pdev->pClassData = NULL;
    }

    HID_Switch_Mouse(pdev);

    /* Close HID EP2 IN */
    (void)USBD_LL_CloseEP(pdev, HID_EP2IN_ADDR);
    pdev->ep_in[HID_EP2IN_ADDR & 0xFU].is_used   = 0U;
    pdev->ep_in[HID_EP2IN_ADDR & 0xFU].bInterval = 0U;

    /* Free allocated memory */
    if (pdev->pClassData != NULL) {
        (void)USBD_free(pdev->pClassData);
        pdev->pClassData = NULL;
    }

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_HID_Setup
 *         Handle the HID specific requests
 * @param  pdev: instance
 * @param  req: usb requests
 * @retval status
 */
static uint8_t USBD_HID_Setup(USBD_HandleTypeDef *pdev,
                              USBD_SetupReqTypedef *req)
{
    if (req->wIndex == 0x0001) {
        HID_Switch_Mouse(pdev);

        return (USBD_Mouse_HID_Setup(pdev, req));
    } else {
        HID_Switch_Keyboard(pdev);
        return (USBD_Keyboard_HID_Setup(pdev, req));
    }
}
#endif

#if (HID_CLASS_MODE == HID_CUSTOM)

uint8_t USBD_HID_ReceivePacket(USBD_HandleTypeDef *pdev)
{
    USBD_HID_HandleTypeDef *hhid;

    if (pdev->pClassData == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    /* Resume USB Out process */
    (void)USBD_LL_PrepareReceive(pdev, HID_EPOUT_ADDR, hhid->Report_buf,
                                 USBD_HID_OUTREPORT_BUF_SIZE);

    for (uint8_t i = 0; i < USBD_HID_OUTREPORT_BUF_SIZE; i++)
        DEBUG("%02x ", hhid->Report_buf[i]);
    DEBUG("\n");

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_HID_EP0_RxReady
 *         Handles control request data.
 * @param  pdev: device instance
 * @retval status
 */
static uint8_t USBD_HID_EP0_RxReady(USBD_HandleTypeDef *pdev)
{
    USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    if (hhid == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    if (hhid->IsReportAvailable == 1U) {
        USBD_HID_ReceivePacket(pdev);
        hhid->IsReportAvailable = 0U;
    }

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_HID_DataOut
 *         handle data OUT Stage
 * @param  pdev: device instance
 * @param  epnum: endpoint index
 * @retval status
 */
static uint8_t USBD_HID_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
    USBD_HID_ReceivePacket(pdev);

    return (uint8_t)USBD_OK;
}

#endif

#if (HID_CLASS_MODE == (HID_MOUSE | HID_KEYBOARD))
extern void GetPointerData(uint8_t *pbuf);

/**
 * @brief  USBD_Mouse_HID_SendReport
 *         Send Mouse_HID Report
 * @param  pdev: device instance
 * @param  ep_addr: send report ep address
 * @param  buff: pointer to report
 * @retval status
 */
uint8_t USBD_Mouse_HID_SendReport(USBD_HandleTypeDef *pdev, uint8_t *report,
                                  uint16_t len)
{
    USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;
    //    DEBUG("hhid->state: %d\n", hhid->state);
    //  if(hhid->state != HID_IDLE)
    //      return (uint8_t)USBD_BUSY;

    HID_Switch_Mouse(pdev);
    hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    if (hhid == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    //    DEBUG("pdev->dev_state: %d\n", pdev->dev_state);
    if (pdev->dev_state == USBD_STATE_CONFIGURED) {
        //      if ((hhid->state == HID_IDLE) && (KeyBorad_DataOut == false))
        if (hhid->state == HID_IDLE) {
            GetPointerData(report);
            //        DEBUG("start trans\n");
            __disable_irq();
            hhid->state = HID_BUSY;
            (void)USBD_LL_Transmit(pdev, HID_EP2IN_ADDR, report, len);
            __enable_irq();
            //          DEBUG("end\n");
        } else
            return (uint8_t)USBD_BUSY;
    }

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_Keyboard_HID_SendReport
 *         Send Mouse_HID Report
 * @param  pdev: device instance
 * @param  buff: pointer to report
 * @retval status
 */
uint8_t USBD_Keyboard_HID_SendReport(USBD_HandleTypeDef *pdev, uint8_t *report,
                                     uint16_t len)
{
    HID_Switch_Keyboard(pdev);
    USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    if (hhid == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    if (pdev->dev_state == USBD_STATE_CONFIGURED) {
        //    DEBUG("hhid->state: %d\n", hhid->state);
        if (hhid->state == HID_IDLE) {
            hhid->state = HID_BUSY;
            (void)USBD_LL_Transmit(pdev, HID_EP1IN_ADDR, report, len);
        }
    }

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_HID_DataIn
 *         handle data IN Stage
 * @param  pdev: device instance
 * @param  epnum: endpoint index
 * @retval status
 */
static uint8_t USBD_HID_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
    switch (epnum) {
    case HID_DATAIN_EPNUM_1: {
        HID_Switch_Keyboard(pdev);
        ((USBD_HID_HandleTypeDef *)pdev->pClassData)->state = HID_IDLE;
    } break;

    case HID_DATAIN_EPNUM_2: {
        HID_Switch_Mouse(pdev);
        ((USBD_HID_HandleTypeDef *)pdev->pClassData)->state = HID_IDLE;
        //            DEBUG("mouse idle\n");
        //            if(Mouse_DataIn == true)
        //            {
        //                USBD_HID_DataOut(pdev, HID_DATAIN_EPNUM_1);
        //                Mouse_DataIn = false;
        //            }
    } break;

    default:
        break;
    }

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_HID_ReceivePacket
 *         .
 * @param  pdev: device instance
 * @retval status
 */
uint8_t USBD_HID_ReceivePacket(USBD_HandleTypeDef *pdev)
{
    //    USBD_HID_HandleTypeDef *hhid;

    if (pdev->pClassData == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    //    hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    /* Resume USB Out process */
    (void)USBD_LL_PrepareReceive(pdev, HID_EP1OUT_ADDR, Report_buff,
                                 USBD_HID_OUTREPORT_BUF_SIZE);

    //    for(uint8_t i = 0; i < USBD_HID_OUTREPORT_BUF_SIZE; i++)
    //      DEBUG("%02x ", Report_buff[i]);
    //    DEBUG("\n");

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_HID_DataOut
 *         handle data OUT Stage
 * @param  pdev: device instance
 * @param  epnum: endpoint index
 * @retval status
 */
static uint8_t USBD_HID_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
    //    USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef
    //    *)pdev->pClassData; DEBUG("hhid->state: %d\n", (uint8_t)hhid->state);
    //    if(hhid->state != HID_IDLE)
    //    {
    //        Mouse_DataIn = true;
    //        return (uint8_t)USBD_BUSY;
    //    }
    //    DEBUG("hhid->state: %d\n", (uint8_t)hhid->state);
    switch (epnum) {
    case HID_DATAIN_EPNUM_1: {
        //            KeyBorad_DataOut = true;
        HID_Switch_Keyboard(pdev);
        USBD_HID_ReceivePacket(pdev);
        //            KeyBorad_DataOut = false;
    } break;

    default:
        break;
    }

    return (uint8_t)USBD_OK;
}
#endif

#if (HID_CLASS_MODE == (HID_MOUSE | HID_CUSTOM))
/**
 * @brief  USBD_HID_Init
 *         Initialize the HID interface
 * @param  pdev: device instance
 * @param  cfgidx: Configuration index
 * @retval status
 */
static uint8_t USBD_HID_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
    UNUSED(cfgidx);
    //    uint8_t res = (uint8_t)USBD_OK;

    USBD_HID_HandleTypeDef *hhid;
    //    hhid = USBD_malloc(sizeof(USBD_HID_HandleTypeDef));

    /* Mouse HID Init */
    HID_Switch_Mouse(pdev);
    hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;
    if (hhid == NULL) {
        pdev->pClassData = NULL;
        return (uint8_t)USBD_EMEM;
    }

    pdev->ep_in[HID_EPIN_ADDR & 0xFU].bInterval = HID_HS_BINTERVAL;
    (void)USBD_LL_OpenEP(pdev, HID_EPIN_ADDR, USBD_EP_TYPE_INTR, HID_EPIN_SIZE);
    pdev->ep_in[HID_EPIN_ADDR & 0xFU].is_used = 1U;

    hhid->state                               = HID_IDLE;

    USBD_CUSTOM_HID_HandleTypeDef *hchid;
    //    hchid = USBD_malloc(sizeof(USBD_CUSTOM_HID_HandleTypeDef));
    /* Custom HID Init */
    HID_Switch_Custom(pdev);
    hchid = (USBD_CUSTOM_HID_HandleTypeDef *)pdev->pClassData;
    if (hchid == NULL) {
        pdev->pClassData = NULL;
        return (uint8_t)USBD_EMEM;
    }

    pdev->pClassData = (void *)hchid;

    pdev->ep_in[CUSTOM_HID_EPIN_ADDR & 0xFU].bInterval =
        CUSTOM_HID_FS_BINTERVAL;
    pdev->ep_out[CUSTOM_HID_EPOUT_ADDR & 0xFU].bInterval =
        CUSTOM_HID_FS_BINTERVAL;

    /* Open EP IN */
    (void)USBD_LL_OpenEP(pdev, CUSTOM_HID_EPIN_ADDR, USBD_EP_TYPE_INTR,
                         CUSTOM_HID_EPIN_SIZE);
    pdev->ep_in[CUSTOM_HID_EPIN_ADDR & 0xFU].is_used = 1U;

    /* Open EP OUT */
    (void)USBD_LL_OpenEP(pdev, CUSTOM_HID_EPOUT_ADDR, USBD_EP_TYPE_INTR,
                         CUSTOM_HID_EPOUT_SIZE);
    pdev->ep_out[CUSTOM_HID_EPOUT_ADDR & 0xFU].is_used = 1U;

    hchid->state                                       = CUSTOM_HID_IDLE;

    /* Prepare Out endpoint to receive 1st packet */
    (void)USBD_LL_PrepareReceive(pdev, CUSTOM_HID_EPOUT_ADDR, hchid->Report_buf,
                                 USBD_CUSTOMHID_OUTREPORT_BUF_SIZE);

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_HID_DeInit
 *         DeInitialize the HID layer
 * @param  pdev: device instance
 * @param  cfgidx: Configuration index
 * @retval status
 */
static uint8_t USBD_HID_DeInit(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
    UNUSED(cfgidx);

    HID_Switch_Mouse(pdev);
    (void)USBD_LL_CloseEP(pdev, HID_EPIN_ADDR);
    pdev->ep_in[HID_EPIN_ADDR & 0xFU].is_used   = 0U;
    pdev->ep_in[HID_EPIN_ADDR & 0xFU].bInterval = 0U;

    /* Free allocated memory */
    if (pdev->pClassData != NULL) {
        (void)USBD_free(pdev->pClassData);
        pdev->pClassData = NULL;
    }

    HID_Switch_Custom(pdev);
    /* Close CUSTOM_HID EP IN */
    (void)USBD_LL_CloseEP(pdev, CUSTOM_HID_EPIN_ADDR);
    pdev->ep_in[CUSTOM_HID_EPIN_ADDR & 0xFU].is_used   = 0U;
    pdev->ep_in[CUSTOM_HID_EPIN_ADDR & 0xFU].bInterval = 0U;

    /* Close CUSTOM_HID EP OUT */
    (void)USBD_LL_CloseEP(pdev, CUSTOM_HID_EPOUT_ADDR);
    pdev->ep_out[CUSTOM_HID_EPOUT_ADDR & 0xFU].is_used   = 0U;
    pdev->ep_out[CUSTOM_HID_EPOUT_ADDR & 0xFU].bInterval = 0U;

    /* Free allocated memory */
    if (pdev->pClassData != NULL) {
        (void)USBD_free(pdev->pClassData);
        pdev->pClassData = NULL;
    }

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_HID_Setup
 *         Handle the HID specific requests
 * @param  pdev: instance
 * @param  req: usb requests
 * @retval status
 */
static uint8_t USBD_HID_Setup(USBD_HandleTypeDef *pdev,
                              USBD_SetupReqTypedef *req)
{
    DEBUG("Setup req->wIndex: %02x\n", req->wIndex);
    if (req->wIndex == 0x0001) {
        HID_Switch_Custom(pdev);

        return (USBD_Custom_HID_Setup(pdev, req));
    } else {
        HID_Switch_Mouse(pdev);
        // DEBUG("Mouse\n");
        return (USBD_Mouse_HID_Setup(pdev, req));
    }

    //    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_HID_EP0_RxReady
 *         Handles control request data.
 * @param  pdev: device instance
 * @retval status
 */
static uint8_t USBD_HID_EP0_RxReady(USBD_HandleTypeDef *pdev)
{
    HID_Switch_Custom(pdev);
    USBD_CUSTOM_HID_HandleTypeDef *hchid =
        (USBD_CUSTOM_HID_HandleTypeDef *)pdev->pClassData;
    DEBUG("%d\n", __LINE__);
    if (hchid == NULL) {
        return (uint8_t)USBD_FAIL;
    }
    DEBUG("%d\n", __LINE__);
    if (hchid->IsReportAvailable == 1U) {
        USBD_Custom_HID_ReceivePacket(pdev);
        hchid->IsReportAvailable = 0U;
    }

    return (uint8_t)USBD_OK;
}

extern void GetPointerData(uint8_t *pbuf);
/**
 * @brief  USBD_Mouse_HID_SendReport
 *         Send Mouse_HID Report
 * @param  pdev: device instance
 * @param  buff: pointer to report
 * @retval status
 */
uint8_t USBD_Mouse_HID_SendReport(USBD_HandleTypeDef *pdev, uint8_t *report,
                                  uint16_t len)
{
    HID_Switch_Mouse(pdev);
    USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    if (hhid == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    if (pdev->dev_state == USBD_STATE_CONFIGURED) {
        //    DEBUG("hhid->state: %d\n", hhid->state);
        if (hhid->state == HID_IDLE) {
            GetPointerData(report);
            //        DEBUG("start trans\n");
            __disable_irq();
            hhid->state = HID_BUSY;
            (void)USBD_LL_Transmit(pdev, HID_EPIN_ADDR, report, len);
            __enable_irq();
        }
    }

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_Custom_HID_SendReport
 *         Send Custom_HID Report
 * @param  pdev: device instance
 * @param  buff: pointer to report
 * @retval status
 */
uint8_t USBD_Custom_HID_SendReport(USBD_HandleTypeDef *pdev, uint8_t *report,
                                   uint16_t len)
{
    HID_Switch_Custom(pdev);
    USBD_CUSTOM_HID_HandleTypeDef *hchid =
        (USBD_CUSTOM_HID_HandleTypeDef *)pdev->pClassData;

    if (hchid == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    if (pdev->dev_state == USBD_STATE_CONFIGURED) {
        //    DEBUG("hhid->state: %d\n", hhid->state);
        if (hchid->state == CUSTOM_HID_IDLE) {
            hchid->state = CUSTOM_HID_BUSY;
            (void)USBD_LL_Transmit(pdev, CUSTOM_HID_EPIN_ADDR, report, len);
        } else {
            return (uint8_t)USBD_BUSY;
        }
    }

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_HID_DataIn
 *         handle data IN Stage
 * @param  pdev: device instance
 * @param  epnum: endpoint index
 * @retval status
 */
static uint8_t USBD_HID_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
    switch (epnum) {
    case HID_DATAIN_EPNUM: {
        HID_Switch_Mouse(pdev);
        ((USBD_HID_HandleTypeDef *)pdev->pClassData)->state = HID_IDLE;
    } break;

    case CUSTOM_HID_DATAIN_EPNUM: {
        HID_Switch_Custom(pdev);
        ((USBD_CUSTOM_HID_HandleTypeDef *)pdev->pClassData)->state =
            CUSTOM_HID_IDLE;
    } break;

    default:
        break;
    }
    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_HID_DataOut
 *         handle data OUT Stage
 * @param  pdev: device instance
 * @param  epnum: endpoint index
 * @retval status
 */
static uint8_t USBD_HID_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
    switch (epnum) {
    case HID_DATAIN_EPNUM:
        break;

    case CUSTOM_HID_DATAIN_EPNUM: {
        HID_Switch_Custom(pdev);
        USBD_Custom_HID_ReceivePacket(pdev);
    } break;

    default:
        break;
    }
    return (uint8_t)USBD_OK;
}

#endif

#if (HID_CLASS_MODE == HID_DOUBLE_CUSTOM)
void HID_Switch_Custom1(USBD_HandleTypeDef *pdev)
{
    static USBD_HandleTypeDef custom_hid_handle;

    pdev->pClassData = &custom_hid_handle;
}

void HID_Switch_Custom2(USBD_HandleTypeDef *pdev)
{
    static USBD_HandleTypeDef custom_hid_handle;

    pdev->pClassData = &custom_hid_handle;
}

/**
 * @brief  USBD_HID_Init
 *         Initialize the HID interface
 * @param  pdev: device instance
 * @param  cfgidx: Configuration index
 * @retval status
 */
static uint8_t USBD_HID_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
    USBD_HID_HandleTypeDef *hchid;
    //    hchid = USBD_malloc(sizeof(USBD_CUSTOM_HID_HandleTypeDef));
    /* Custom HID Init */
    HID_Switch_Custom1(pdev);

    hchid            = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    pdev->pClassData = (void *)hchid;

    pdev->ep_in[HID_EPIN_ADDR & 0xFU].bInterval   = HID_FS_BINTERVAL;
    pdev->ep_out[HID_EPOUT_ADDR & 0xFU].bInterval = HID_FS_BINTERVAL;

    /* Open EP IN */
    (void)USBD_LL_OpenEP(pdev, HID_EPIN_ADDR, USBD_EP_TYPE_INTR, HID_EPIN_SIZE);
    pdev->ep_in[HID_EPIN_ADDR & 0xFU].is_used = 1U;

    /* Open EP OUT */
    (void)USBD_LL_OpenEP(pdev, HID_EPOUT_ADDR, USBD_EP_TYPE_INTR,
                         HID_EPOUT_SIZE);
    pdev->ep_out[HID_EPOUT_ADDR & 0xFU].is_used = 1U;

    hchid->state                                = HID_IDLE;

    /* Prepare Out endpoint to receive 1st packet */
    (void)USBD_LL_PrepareReceive(pdev, HID_EPOUT_ADDR, hchid->Report_buf,
                                 USBD_HID_OUTREPORT_BUF_SIZE);

    //    hchid = USBD_malloc(sizeof(USBD_CUSTOM_HID_HandleTypeDef));
    /* Custom HID Init */
    HID_Switch_Custom2(pdev);

    hchid = (USBD_HID_HandleTypeDef *)pdev->pClassData;
    if (hchid == NULL) {
        pdev->pClassData = NULL;
        return (uint8_t)USBD_EMEM;
    }

    pdev->pClassData                               = (void *)hchid;

    pdev->ep_in[HID_EP2IN_ADDR & 0xFU].bInterval   = HID_FS_BINTERVAL;
    pdev->ep_out[HID_EP2OUT_ADDR & 0xFU].bInterval = HID_FS_BINTERVAL;

    /* Open EP IN */
    (void)USBD_LL_OpenEP(pdev, HID_EP2IN_ADDR, USBD_EP_TYPE_INTR,
                         HID_EP2IN_SIZE);
    pdev->ep_in[HID_EP2IN_ADDR & 0xFU].is_used = 1U;

    /* Open EP OUT */
    (void)USBD_LL_OpenEP(pdev, HID_EP2OUT_ADDR, USBD_EP_TYPE_INTR,
                         HID_EP2OUT_SIZE);
    pdev->ep_out[HID_EP2OUT_ADDR & 0xFU].is_used = 1U;

    hchid->state                                 = HID_IDLE;

    /* Prepare Out endpoint to receive 1st packet */
    (void)USBD_LL_PrepareReceive(pdev, HID_EP2OUT_ADDR, hchid->Report_buf,
                                 USBD_HID_OUTREPORT_BUF_SIZE);

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_HID_DeInit
 *         DeInitialize the HID layer
 * @param  pdev: device instance
 * @param  cfgidx: Configuration index
 * @retval status
 */
static uint8_t USBD_HID_DeInit(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
    UNUSED(cfgidx);

    HID_Switch_Custom1(pdev);

    /* Close HID EP1 IN */
    (void)USBD_LL_CloseEP(pdev, HID_EPIN_ADDR);
    pdev->ep_in[HID_EPIN_ADDR & 0xFU].is_used   = 0U;
    pdev->ep_in[HID_EPIN_ADDR & 0xFU].bInterval = 0U;

    /* Close HID EP1 OUT */
    (void)USBD_LL_CloseEP(pdev, HID_EPOUT_ADDR);
    pdev->ep_out[HID_EPOUT_ADDR & 0xFU].is_used   = 0U;
    pdev->ep_out[HID_EPOUT_ADDR & 0xFU].bInterval = 0U;

    /* Free allocated memory */
    if (pdev->pClassData != NULL) {
        (void)USBD_free(pdev->pClassData);
        pdev->pClassData = NULL;
    }

    HID_Switch_Custom2(pdev);

    /* Close HID EP2 IN */
    (void)USBD_LL_CloseEP(pdev, HID_EP2IN_ADDR);
    pdev->ep_in[HID_EP2IN_ADDR & 0xFU].is_used   = 0U;
    pdev->ep_in[HID_EP2IN_ADDR & 0xFU].bInterval = 0U;

    /* Close HID EP2 OUT */
    (void)USBD_LL_CloseEP(pdev, HID_EP2OUT_ADDR);
    pdev->ep_out[HID_EP2OUT_ADDR & 0xFU].is_used   = 0U;
    pdev->ep_out[HID_EP2OUT_ADDR & 0xFU].bInterval = 0U;

    /* Free allocated memory */
    if (pdev->pClassData != NULL) {
        (void)USBD_free(pdev->pClassData);
        pdev->pClassData = NULL;
    }

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_CUSTOM_HID_Setup
 *         Handle the HID of mouse specific requests
 * @param  pdev: instance
 * @param  req: usb requests
 * @retval status
 */
static uint8_t USBD_HID_Custom_Setup(USBD_HandleTypeDef *pdev,
                                     USBD_SetupReqTypedef *req)
{
    USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;
    USBD_StatusTypeDef ret       = USBD_OK;
    uint16_t len;
    uint8_t *pbuf;
    uint16_t status_info = 0U;

    if (hhid == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    switch (req->bmRequest & USB_REQ_TYPE_MASK) {
    case USB_REQ_TYPE_CLASS:

        switch (req->bRequest) {
        case HID_REQ_SET_PROTOCOL:
            hhid->Protocol = (uint8_t)(req->wValue);
            break;

        case HID_REQ_GET_PROTOCOL:
            (void)USBD_CtlSendData(pdev, (uint8_t *)&hhid->Protocol, 1U);
            break;

        case HID_REQ_SET_IDLE:
            hhid->IdleState = (uint8_t)(req->wValue >> 8);
            break;

        case HID_REQ_GET_IDLE:
            (void)USBD_CtlSendData(pdev, (uint8_t *)&hhid->IdleState, 1U);
            break;

        case HID_REQ_SET_REPORT:
            hhid->IsReportAvailable = 1U;
            (void)USBD_CtlPrepareRx(
                pdev, hhid->Report_buf,
                MIN(req->wLength, USBD_HID_OUTREPORT_BUF_SIZE));
            break;

        default:
            USBD_CtlError(pdev, req);
            ret = USBD_FAIL;
            break;
        }
        break;
    case USB_REQ_TYPE_STANDARD:
        switch (req->bRequest) {
        case USB_REQ_GET_STATUS:
            if (pdev->dev_state == USBD_STATE_CONFIGURED) {
                (void)USBD_CtlSendData(pdev, (uint8_t *)&status_info, 2U);
            } else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
            }
            break;

        case USB_REQ_GET_DESCRIPTOR:
            if ((req->wValue >> 8) == HID_REPORT_DESC) {
                len  = MIN(HID_MOUSE_REPORT_DESC_SIZE, req->wLength);
                pbuf = CUSTOM_HID_ReportDesc_FS;
            } else if ((req->wValue >> 8) == HID_DESCRIPTOR_TYPE) {
                pbuf = CUSTOM_HID_ReportDesc_FS;

                len  = MIN(USB_HID_DESC_SIZ, req->wLength);
            } else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
                break;
            }
            (void)USBD_CtlSendData(pdev, pbuf, len);

            if (req->wIndex != 0x0001)
                HID_Load_Finish = true;
            break;

        case USB_REQ_GET_INTERFACE:
            if (pdev->dev_state == USBD_STATE_CONFIGURED) {
                (void)USBD_CtlSendData(pdev, (uint8_t *)&hhid->AltSetting, 1U);
            } else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
            }
            break;

        case USB_REQ_SET_INTERFACE:
            if (pdev->dev_state == USBD_STATE_CONFIGURED) {
                hhid->AltSetting = (uint8_t)(req->wValue);
            } else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
            }
            break;

        case USB_REQ_CLEAR_FEATURE:
            break;

        default:
            USBD_CtlError(pdev, req);
            ret = USBD_FAIL;
            break;
        }
        break;

    default:
        USBD_CtlError(pdev, req);
        ret = USBD_FAIL;
        break;
    }

    return (uint8_t)ret;
}

static uint8_t USBD_HID_Setup(USBD_HandleTypeDef *pdev,
                              USBD_SetupReqTypedef *req)
{
    if (req->wIndex == 0x0001) {
        HID_Switch_Custom1(pdev);
        return (USBD_HID_Custom_Setup(pdev, req));
    } else {
        HID_Switch_Custom2(pdev);
        return (USBD_HID_Custom_Setup(pdev, req));
    }
}

/**
 * @brief  USBD_Custom1_HID_SendReport
 *         Send Mouse_HID Report
 * @param  pdev: device instance
 * @param  buff: pointer to report
 * @retval status
 */
uint8_t USBD_Custom1_HID_SendReport(USBD_HandleTypeDef *pdev, uint8_t *report,
                                    uint16_t len)
{
    HID_Switch_Custom1(pdev);

    USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    if (hhid == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    if (pdev->dev_state == USBD_STATE_CONFIGURED) {
        if (hhid->state == HID_IDLE) {
            __disable_irq();
            hhid->state = HID_BUSY;
            (void)USBD_LL_Transmit(pdev, HID_EPIN_ADDR, report, len);
            __enable_irq();
        }
    }

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_Cutom2_HID_SendReport
 *         Send Mouse_HID Report
 * @param  pdev: device instance
 * @param  ep_addr: send report ep address
 * @param  buff: pointer to report
 * @retval status
 */

uint8_t USBD_Custom2_HID_SendReport(USBD_HandleTypeDef *pdev, uint8_t *report,
                                    uint16_t len)
{
    HID_Switch_Custom2(pdev);

    USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    if (hhid == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    if (pdev->dev_state == USBD_STATE_CONFIGURED) {
        if (hhid->state == HID_IDLE) {
            __disable_irq();
            hhid->state = HID_BUSY;
            (void)USBD_LL_Transmit(pdev, HID_EP2IN_ADDR, report, len);
            __enable_irq();
        }
    }

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_HID_DataIn
 *         handle data IN Stage
 * @param  pdev: device instance
 * @param  epnum: endpoint index
 * @retval status
 */
static uint8_t USBD_HID_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
    UNUSED(epnum);

    switch (epnum) {
    case HID_DATAIN_EPNUM_1: {
        HID_Switch_Custom1(pdev);
        ((USBD_HID_HandleTypeDef *)pdev->pClassData)->state = HID_IDLE;
    } break;

    case HID_DATAIN_EPNUM_2: {
        HID_Switch_Custom2(pdev);
        ((USBD_HID_HandleTypeDef *)pdev->pClassData)->state = HID_IDLE;
    } break;

    default:
        break;
    }

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_HID_ReceivePacket
 *         .
 * @param  pdev: device instance
 * @retval status
 */
uint8_t USBD_HID_Custom1_ReceivePacket(USBD_HandleTypeDef *pdev)
{
    USBD_HID_HandleTypeDef *hhid;

    if (pdev->pClassData == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    (void)USBD_LL_PrepareReceive(pdev, HID_EPOUT_ADDR, hhid->Report_buf,
                                 USBD_HID_OUTREPORT_BUF_SIZE);
    for (uint8_t i = 0; i < USBD_HID_OUTREPORT_BUF_SIZE; i++)
        DEBUG("%02x ", hhid->Report_buf[i]);
    DEBUG("\n");
    return (uint8_t)USBD_OK;
}

uint8_t USBD_HID_Custom2_ReceivePacket(USBD_HandleTypeDef *pdev)
{

    USBD_HID_HandleTypeDef *hhid;

    if (pdev->pClassData == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    (void)USBD_LL_PrepareReceive(pdev, HID_EP2OUT_ADDR, hhid->Report_buf,
                                 USBD_HID_OUTREPORT_BUF_SIZE);
    for (uint8_t i = 0; i < USBD_HID_OUTREPORT_BUF_SIZE; i++)
        DEBUG("%02x ", hhid->Report_buf[i]);
    DEBUG("\n");
    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_HID_DataOut
 *         handle data OUT Stage
 * @param  pdev: device instance
 * @param  epnum: endpoint index
 * @retval status
 */
static uint8_t USBD_HID_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
    switch (epnum) {
    case HID_DATAIN_EPNUM_1: {
        HID_Switch_Custom1(pdev);
        USBD_HID_Custom1_ReceivePacket(pdev);
    } break;
    case HID_DATAIN_EPNUM_2: {
        HID_Switch_Custom2(pdev);
        USBD_HID_Custom2_ReceivePacket(pdev);
    }
    default:
        break;
    }

    return (uint8_t)USBD_OK;
}

uint8_t USBD_HID_ReceivePacket(USBD_HandleTypeDef *pdev)
{
    DEBUG("%s\n", __func__);
    USBD_HID_HandleTypeDef *hhid;

    if (pdev->pClassData == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    /* Resume USB Out process */
    (void)USBD_LL_PrepareReceive(pdev, HID_EPOUT_ADDR, hhid->Report_buf,
                                 USBD_HID_OUTREPORT_BUF_SIZE);

    for (uint8_t i = 0; i < USBD_HID_OUTREPORT_BUF_SIZE; i++)
        DEBUG("%02x ", hhid->Report_buf[i]);
    DEBUG("\n");

    return (uint8_t)USBD_OK;
}

uint8_t USBD_HID_Receive2Packet(USBD_HandleTypeDef *pdev)
{
    DEBUG("%s\n", __func__);
    USBD_HID_HandleTypeDef *hhid;

    if (pdev->pClassData == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    /* Resume USB Out process */
    (void)USBD_LL_PrepareReceive(pdev, HID_EP2OUT_ADDR, hhid->Report_buf,
                                 USBD_HID_OUTREPORT_BUF_SIZE);

    for (uint8_t i = 0; i < USBD_HID_OUTREPORT_BUF_SIZE; i++)
        DEBUG("%02x ", hhid->Report_buf[i]);
    DEBUG("\n");

    return (uint8_t)USBD_OK;
}

/**
 * @brief  USBD_HID_EP0_RxReady
 *         Handles control request data.
 * @param  pdev: device instance
 * @retval status
 */
static uint8_t USBD_HID_EP0_RxReady(USBD_HandleTypeDef *pdev)
{
    HID_Switch_Custom1(pdev);
    USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    if (hhid == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    if (hhid->IsReportAvailable == 1U) {
        USBD_HID_ReceivePacket(pdev);
        hhid->IsReportAvailable = 0U;
    }

    HID_Switch_Custom2(pdev);
    hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    if (hhid == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    if (hhid->IsReportAvailable == 1U) {
        USBD_HID_Receive2Packet(pdev);
        hhid->IsReportAvailable = 0U;
    }

    return (uint8_t)USBD_OK;
}

#endif

/**
 * @brief  USBD_HID_GetPollingInterval
 *         return polling interval from endpoint descriptor
 * @param  pdev: device instance
 * @retval polling interval
 */
uint32_t USBD_HID_GetPollingInterval(USBD_HandleTypeDef *pdev)
{
    uint32_t polling_interval;

    /* HIGH-speed endpoints */
    if (pdev->dev_speed == USBD_SPEED_HIGH) {
        /* Sets the data transfer polling interval for high speed transfers.
         Values between 1..16 are allowed. Values correspond to interval
         of 2 ^ (bInterval-1). This option (8 ms, corresponds to
         HID_HS_BINTERVAL */
        polling_interval = (((1U << (HID_HS_BINTERVAL - 1U))) / 8U);
    } else /* LOW and FULL-speed endpoints */
    {
        /* Sets the data transfer polling interval for low and full
        speed transfers */
        //        polling_interval =  HID_FS_BINTERVAL;
    }

    return ((uint32_t)(polling_interval));
}

/**
 * @brief  USBD_HID_GetCfgFSDesc
 *         return FS configuration descriptor
 * @param  speed : current device speed
 * @param  length : pointer data length
 * @retval pointer to descriptor buffer
 */
static uint8_t *USBD_HID_GetFSCfgDesc(uint16_t *length)
{
    *length = (uint16_t)sizeof(USBD_HID_CfgDesc);

    return USBD_HID_CfgDesc;
}

/**
 * @brief  USBD_HID_GetCfgHSDesc
 *         return HS configuration descriptor
 * @param  speed : current device speed
 * @param  length : pointer data length
 * @retval pointer to descriptor buffer
 */
static uint8_t *USBD_HID_GetHSCfgDesc(uint16_t *length) { return 0; }

/**
 * @brief  USBD_HID_GetOtherSpeedCfgDesc
 *         return other speed configuration descriptor
 * @param  speed : current device speed
 * @param  length : pointer data length
 * @retval pointer to descriptor buffer
 */
static uint8_t *USBD_HID_GetOtherSpeedCfgDesc(uint16_t *length) { return 0; }

/**
 * @brief  DeviceQualifierDescriptor
 *         return Device Qualifier descriptor
 * @param  length : pointer data length
 * @retval pointer to descriptor buffer
 */
static uint8_t *USBD_HID_GetDeviceQualifierDesc(uint16_t *length)
{
    *length = (uint16_t)sizeof(USBD_HID_DeviceQualifierDesc);

    return USBD_HID_DeviceQualifierDesc;
}

#if ((HID_CLASS_MODE & HID_CUSTOM) == HID_CUSTOM)
void HID_Switch_Custom(USBD_HandleTypeDef *pdev)
{
    static USBD_CUSTOM_HID_HandleTypeDef custom_hid_handle;

    pdev->pClassData = &custom_hid_handle;
}

/**
 * @brief  USBD_Custom_HID_Setup
 *         Handle the HID of custom specific requests
 * @param  pdev: instance
 * @param  req: usb requests
 * @retval status
 */
static uint8_t USBD_Custom_HID_Setup(USBD_HandleTypeDef *pdev,
                                     USBD_SetupReqTypedef *req)
{
    USBD_CUSTOM_HID_HandleTypeDef *hchid =
        (USBD_CUSTOM_HID_HandleTypeDef *)pdev->pClassData;
    USBD_StatusTypeDef ret = USBD_OK;
    uint16_t len;
    uint8_t *pbuf;
    uint16_t status_info = 0U;
    if (hchid == NULL) {
        return (uint8_t)USBD_FAIL;
    }
    switch (req->bmRequest & USB_REQ_TYPE_MASK) {
    case USB_REQ_TYPE_CLASS:
        switch (req->bRequest) {
        case HID_REQ_SET_PROTOCOL:
            hchid->Protocol = (uint8_t)(req->wValue);
            break;

        case HID_REQ_GET_PROTOCOL:
            (void)USBD_CtlSendData(pdev, (uint8_t *)&hchid->Protocol, 1U);
            break;

        case HID_REQ_SET_IDLE:
            hchid->IdleState = (uint8_t)(req->wValue >> 8);
            break;

        case HID_REQ_GET_IDLE:
            (void)USBD_CtlSendData(pdev, (uint8_t *)&hchid->IdleState, 1U);
            break;

        case HID_REQ_SET_REPORT:
            hchid->IsReportAvailable = 1U;
            (void)USBD_CtlPrepareRx(
                pdev, hchid->Report_buf,
                MIN(req->wLength, USBD_CUSTOMHID_OUTREPORT_BUF_SIZE));
            break;

        default:
            USBD_CtlError(pdev, req);
            ret = USBD_FAIL;
            break;
        }
        break;
    case USB_REQ_TYPE_STANDARD:
        // DEBUG("%d\n", __LINE__);
        switch (req->bRequest) {
        case USB_REQ_GET_STATUS:
            if (pdev->dev_state == USBD_STATE_CONFIGURED) {
                (void)USBD_CtlSendData(pdev, (uint8_t *)&status_info, 2U);
            } else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
            }
            break;

        case USB_REQ_GET_DESCRIPTOR:
            if ((req->wValue >> 8) == HID_REPORT_DESC) {
                len  = MIN(USBD_CUSTOM_REPORT_DESC_SIZE, req->wLength);
                pbuf = CUSTOM_HID_ReportDesc_FS;
            } else if ((req->wValue >> 8) == HID_DESCRIPTOR_TYPE) {
                pbuf = USBD_CUSTOM_HID_Desc;
                len  = MIN(USB_HID_DESC_SIZ, req->wLength);
            } else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
                break;
            }
            (void)USBD_CtlSendData(pdev, pbuf, len);
            break;

        case USB_REQ_GET_INTERFACE:
            if (pdev->dev_state == USBD_STATE_CONFIGURED) {
                (void)USBD_CtlSendData(pdev, (uint8_t *)&hchid->AltSetting, 1U);
            } else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
            }
            break;

        case USB_REQ_SET_INTERFACE:
            if (pdev->dev_state == USBD_STATE_CONFIGURED) {
                hchid->AltSetting = (uint8_t)(req->wValue);
            } else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
            }
            break;

        case USB_REQ_CLEAR_FEATURE:
            break;

        default:
            USBD_CtlError(pdev, req);
            ret = USBD_FAIL;
            break;
        }
        break;

    default:
        USBD_CtlError(pdev, req);
        ret = USBD_FAIL;
        break;
    }
    // DEBUG("%d\n", ret);
    return (uint8_t)ret;
}

uint8_t USBD_Custom_HID_ReceivePacket(USBD_HandleTypeDef *pdev)
{
    USBD_CUSTOM_HID_HandleTypeDef *hchid;

    if (pdev->pClassData == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    hchid = (USBD_CUSTOM_HID_HandleTypeDef *)pdev->pClassData;

    /* Resume USB Out process */
    (void)USBD_LL_PrepareReceive(pdev, CUSTOM_HID_EPOUT_ADDR, hchid->Report_buf,
                                 USBD_CUSTOMHID_OUTREPORT_BUF_SIZE);

    for (uint8_t i = 0; i < USBD_CUSTOMHID_OUTREPORT_BUF_SIZE; i++)
        DEBUG("%02x ", hchid->Report_buf[i]);
    DEBUG("\n");

    return (uint8_t)USBD_OK;
}

#endif

#if ((HID_CLASS_MODE & HID_MOUSE) == HID_MOUSE)
void HID_Switch_Mouse(USBD_HandleTypeDef *pdev)
{
    static USBD_HID_HandleTypeDef hid_handle;

    pdev->pClassData = &hid_handle;
}

/**
 * @brief  USBD_Mouse_HID_Setup
 *         Handle the HID of mouse specific requests
 * @param  pdev: instance
 * @param  req: usb requests
 * @retval status
 */
static uint8_t USBD_Mouse_HID_Setup(USBD_HandleTypeDef *pdev,
                                    USBD_SetupReqTypedef *req)
{
    USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;
    USBD_StatusTypeDef ret       = USBD_OK;
    uint16_t len;
    uint8_t *pbuf;
    uint16_t status_info = 0U;

    if (hhid == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    switch (req->bmRequest & USB_REQ_TYPE_MASK) {
    case USB_REQ_TYPE_CLASS:
        switch (req->bRequest) {
        case HID_REQ_SET_PROTOCOL:
            hhid->Protocol = (uint8_t)(req->wValue);
            break;

        case HID_REQ_GET_PROTOCOL:
            (void)USBD_CtlSendData(pdev, (uint8_t *)&hhid->Protocol, 1U);
            break;

        case HID_REQ_SET_IDLE:
            hhid->IdleState = (uint8_t)(req->wValue >> 8);
            break;

        case HID_REQ_GET_IDLE:
            (void)USBD_CtlSendData(pdev, (uint8_t *)&hhid->IdleState, 1U);
            break;
#if ((HID_CLASS_MODE & HID_CUSTOM) == HID_CUSTOM)
        case HID_REQ_SET_REPORT:
            HID_Switch_Custom(pdev);
            USBD_CUSTOM_HID_HandleTypeDef *hchid =
                (USBD_CUSTOM_HID_HandleTypeDef *)pdev->pClassData;
            hchid->IsReportAvailable = 1U;
            (void)USBD_CtlPrepareRx(
                pdev, hchid->Report_buf,
                MIN(req->wLength, USBD_CUSTOMHID_OUTREPORT_BUF_SIZE));
            break;
#endif
        default:
            USBD_CtlError(pdev, req);
            ret = USBD_FAIL;
            break;
        }
        break;
    case USB_REQ_TYPE_STANDARD:
        switch (req->bRequest) {
        case USB_REQ_GET_STATUS:
            if (pdev->dev_state == USBD_STATE_CONFIGURED) {
                (void)USBD_CtlSendData(pdev, (uint8_t *)&status_info, 2U);
            } else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
            }
            break;

        case USB_REQ_GET_DESCRIPTOR:
            if ((req->wValue >> 8) == HID_REPORT_DESC) {
                len  = MIN(HID_MOUSE_REPORT_DESC_SIZE, req->wLength);
                pbuf = HID_MOUSE_ReportDesc;
#ifdef USB_COMPOSITE_DEVICE

#endif
            } else if ((req->wValue >> 8) == HID_DESCRIPTOR_TYPE) {
                pbuf = USBD_Mouse_HID_Desc;

                len  = MIN(USB_HID_DESC_SIZ, req->wLength);
            } else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
                break;
            }
            (void)USBD_CtlSendData(pdev, pbuf, len);
            if ((req->wValue >> 8) == HID_REPORT_DESC)
                HID_Load_Finish = true;
            break;

        case USB_REQ_GET_INTERFACE:
            if (pdev->dev_state == USBD_STATE_CONFIGURED) {
                (void)USBD_CtlSendData(pdev, (uint8_t *)&hhid->AltSetting, 1U);
            } else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
            }
            break;

        case USB_REQ_SET_INTERFACE:
            if (pdev->dev_state == USBD_STATE_CONFIGURED) {
                hhid->AltSetting = (uint8_t)(req->wValue);
            } else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
            }
            break;

        case USB_REQ_CLEAR_FEATURE:
            break;

        default:
            USBD_CtlError(pdev, req);
            ret = USBD_FAIL;
            break;
        }
        break;

    default:
        USBD_CtlError(pdev, req);
        ret = USBD_FAIL;
        break;
    }

    return (uint8_t)ret;
}
#endif /* HID_CLASS_MODE & HID_MOUSE */

#if ((HID_CLASS_MODE & HID_KEYBOARD) == HID_KEYBOARD)
void HID_Switch_Keyboard(USBD_HandleTypeDef *pdev)
{
    static USBD_HID_HandleTypeDef hid_handle;

    pdev->pClassData = &hid_handle;
}

/**
 * @brief  USBD_Mouse_HID_Setup
 *         Handle the HID of mouse specific requests
 * @param  pdev: instance
 * @param  req: usb requests
 * @retval status
 */
static uint8_t USBD_Keyboard_HID_Setup(USBD_HandleTypeDef *pdev,
                                       USBD_SetupReqTypedef *req)
{
    USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;
    USBD_StatusTypeDef ret       = USBD_OK;
    uint16_t len;
    uint8_t *pbuf;
    uint16_t status_info = 0U;

    if (hhid == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    switch (req->bmRequest & USB_REQ_TYPE_MASK) {
    case USB_REQ_TYPE_CLASS:
        switch (req->bRequest) {
        case HID_REQ_SET_PROTOCOL:
            hhid->Protocol = (uint8_t)(req->wValue);
            break;

        case HID_REQ_GET_PROTOCOL:
            (void)USBD_CtlSendData(pdev, (uint8_t *)&hhid->Protocol, 1U);
            break;

        case HID_REQ_SET_IDLE:
            hhid->IdleState = (uint8_t)(req->wValue >> 8);
            break;

        case HID_REQ_GET_IDLE:
            (void)USBD_CtlSendData(pdev, (uint8_t *)&hhid->IdleState, 1U);
            break;

        default:
            USBD_CtlError(pdev, req);
            ret = USBD_FAIL;
            break;
        }
        break;
    case USB_REQ_TYPE_STANDARD:
        switch (req->bRequest) {
        case USB_REQ_GET_STATUS:
            if (pdev->dev_state == USBD_STATE_CONFIGURED) {
                (void)USBD_CtlSendData(pdev, (uint8_t *)&status_info, 2U);
            } else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
            }
            break;

        case USB_REQ_GET_DESCRIPTOR:
            if ((req->wValue >> 8) == HID_REPORT_DESC) {
                len  = MIN(HID_MOUSE_REPORT_DESC_SIZE, req->wLength);
                pbuf = HID_Keyboard_ReportDesc;
            } else if ((req->wValue >> 8) == HID_DESCRIPTOR_TYPE) {
                pbuf = USBD_Keyboard_HID_Desc;

                len  = MIN(USB_HID_DESC_SIZ, req->wLength);
            } else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
                break;
            }
            (void)USBD_CtlSendData(pdev, pbuf, len);
            break;

        case USB_REQ_GET_INTERFACE:
            if (pdev->dev_state == USBD_STATE_CONFIGURED) {
                (void)USBD_CtlSendData(pdev, (uint8_t *)&hhid->AltSetting, 1U);
            } else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
            }
            break;

        case USB_REQ_SET_INTERFACE:
            if (pdev->dev_state == USBD_STATE_CONFIGURED) {
                hhid->AltSetting = (uint8_t)(req->wValue);
            } else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
            }
            break;

        case USB_REQ_CLEAR_FEATURE:
            break;

        default:
            USBD_CtlError(pdev, req);
            ret = USBD_FAIL;
            break;
        }
        break;

    default:
        USBD_CtlError(pdev, req);
        ret = USBD_FAIL;
        break;
    }

    return (uint8_t)ret;
}

#endif /* HID_CLASS_MODE & HID_KEYBOARD */

/**
 * @}
 */
