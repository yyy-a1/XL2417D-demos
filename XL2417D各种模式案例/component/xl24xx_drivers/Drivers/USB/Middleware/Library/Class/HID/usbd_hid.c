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
#if (HID_CLASS_MODE != HID_MOUSE)
// #if (HID_CLASS_MODE == HID_CUSTOM)
static uint8_t USBD_HID_EP0_RxReady(USBD_HandleTypeDef *pdev);
// #endif
static uint8_t USBD_HID_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum);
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
#if (HID_CLASS_MODE == HID_MOUSE)
    NULL,            /* EP0_RxReady */
    USBD_HID_DataIn, /* DataIn */
    NULL,            /* DataOut */
#elif (HID_CLASS_MODE == HID_KEYBOARD)
#if HID_EP1_OUTPUT
    NULL,             /* EP0_RxReady */
#else
    USBD_HID_EP0_RxReady,
#endif
    USBD_HID_DataIn,  /* DataIn */
    USBD_HID_DataOut, /* DataOut */
#elif (HID_CLASS_MODE == HID_CUSTOM)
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

/* USB HID device FS Configuration Descriptor */
__ALIGN_BEGIN static uint8_t
    USBD_HID_CfgDesc[USB_HID_CONFIG_DESC_SIZ] __ALIGN_END = {
        0x09, /* bLength: Configuration Descriptor size */
        USB_DESC_TYPE_CONFIGURATION, /* bDescriptorType: Configuration */
        USB_HID_CONFIG_DESC_SIZ,     /* wTotalLength: Bytes returned */
        0x00, 0x01,                  /* bNumInterfaces: 1 interface */
        0x01, /* bConfigurationValue: Configuration value */
        0x00, /* iConfiguration: Index of string descriptor
                 describing the configuration */
#if (USBD_SELF_POWERED == 1U)
        0xE0, /* bmAttributes: Bus Powered according to user configuration */
#else
  0xA0,                                               /* bmAttributes: Bus Powered according to user configuration */
#endif                  /* USBD_SELF_POWERED */
        USBD_MAX_POWER, /* MaxPower (mA) */

#if (HID_CLASS_MODE == HID_MOUSE)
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
        0x01, 
        0x00,          /* bCountryCode: Hardware target country */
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
        0x00, 
        HID_FS_BINTERVAL, /* bInterval: Polling Interval */
/* 34 */
#endif /* HID_MOUSE */

#if (HID_CLASS_MODE == HID_KEYBOARD)
        /************** Descriptor of Keyboard interface ****************/
        /* 09 */
        0x09,                    /* bLength: Interface Descriptor size */
        USB_DESC_TYPE_INTERFACE, /* bDescriptorType: Interface descriptor type
                                  */
        0x00,                    /* bInterfaceNumber: Number of Interface */
        0x00,                    /* bAlternateSetting: Alternate setting */
#if HID_EP1_OUTPUT
        0x02,                    /* bNumEndpoints */
#else
        0x01,                    /* bNumEndpoints */
#endif
        0x03,                    /* bInterfaceClass: HID */
        0x01,                    /* bInterfaceSubClass : 1=BOOT, 0=no boot */
        0x01, /* nInterfaceProtocol : 0=none, 1=keyboard, 2=mouse */
        0,    /* iInterface: Index of string descriptor */
        /******************** Descriptor of Keyboard HID ********************/
        /* 18 */
        0x09,                /* bLength: HID Descriptor size */
        HID_DESCRIPTOR_TYPE, /* bDescriptorType: HID */
        0x11,                /* bcdHID: HID Class Spec release number */
        0x01, 
        0x00,          /* bCountryCode: Hardware target country */
        0x01, /* bNumDescriptors: Number of HID class descriptors to follow */
        0x22, /* bDescriptorType */
        HID_KEYBOARD_REPORT_DESC_SIZE, /* wItemLength: Total length of Report
                                          descriptor */
        0x00,
        /******************** Descriptor of Keyboard endpoint
         ********************/
        /* 27 */
        0x07,                   /* bLength: Endpoint Descriptor size */
        USB_DESC_TYPE_ENDPOINT, /* bDescriptorType:*/
        HID_EPIN_ADDR,          /* bEndpointAddress: Endpoint Address (IN) */
        0x03,                   /* bmAttributes: Interrupt endpoint */
        HID_EPIN_SIZE,          /* wMaxPacketSize: 4 Byte max */
        0x00,
        HID_FS_BINTERVAL, /* bInterval: Polling Interval */
        /* 34 */
#if HID_EP1_OUTPUT
        0x07,                   /* bLength: Endpoint Descriptor size */
        USB_DESC_TYPE_ENDPOINT, /* bDescriptorType:*/
        HID_EPOUT_ADDR,         /* bEndpointAddress: Endpoint Address (IN) */
        0x03,                   /* bmAttributes: Interrupt endpoint */
        HID_EPOUT_SIZE,         /* wMaxPacketSize: 4 Byte max */
        0x00, 
        HID_FS_BINTERVAL, /* bInterval: Polling Interval */
        /* 41 */
#endif
#endif /* HID_KEYBOARD */

#if (HID_CLASS_MODE == HID_CUSTOM)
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
        /* 09 */
        0x09,                /* bLength: CUSTOM_HID Descriptor size */
        HID_DESCRIPTOR_TYPE, /* bDescriptorType: CUSTOM_HID */
        0x11,                /* bCUSTOM_HIDUSTOM_HID: CUSTOM_HID Class Spec release number */
        0x01, 
        0x00,                /* bCountryCode: Hardware target country */
        0x01,                /* bNumDescriptors: Number of CUSTOM_HID class descriptors
                                to follow */
        0x22,                /* bDescriptorType */
        USBD_CUSTOM_REPORT_DESC_SIZE, /* wItemLength: Total length of Report
                                         descriptor */
        0x00,
        /******************** Descriptor of Custom HID endpoints
         ********************/
        /* 18 */
        0x07,                   /* bLength: Endpoint Descriptor size */
        USB_DESC_TYPE_ENDPOINT, /* bDescriptorType: */

        HID_EPIN_ADDR,          /* bEndpointAddress: Endpoint Address (IN) */
        0x03,                   /* bmAttributes: Interrupt endpoint */
        HID_EPIN_SIZE,          /* wMaxPacketSize: 64 Bytes max */
        0x00, 
        HID_FS_BINTERVAL, /* bInterval: Polling Interval */
        /* 25 */
        0x07,                   /* bLength: Endpoint Descriptor size */
        USB_DESC_TYPE_ENDPOINT, /* bDescriptorType: */
        HID_EPOUT_ADDR,         /* bEndpointAddress: Endpoint Address (OUT) */
        0x03,                   /* bmAttributes: Interrupt endpoint */
        HID_EPOUT_SIZE,         /* wMaxPacketSize: 2 Bytes max  */
        0x00, 
        HID_FS_BINTERVAL, /* bInterval: Polling Interval */
/* 32 */
#endif
};

#if (HID_CLASS_MODE == HID_MOUSE)
/* USB HID device Configuration Descriptor */
__ALIGN_BEGIN static uint8_t USBD_HID_Desc[USB_HID_DESC_SIZ] __ALIGN_END = {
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
#elif (HID_CLASS_MODE == HID_KEYBOARD)
/* USB HID device Configuration Descriptor */
__ALIGN_BEGIN static uint8_t USBD_HID_Desc[USB_HID_DESC_SIZ] __ALIGN_END = {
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
#elif (HID_CLASS_MODE == HID_CUSTOM)
/* USB HID device Configuration Descriptor */
__ALIGN_BEGIN static uint8_t USBD_HID_Desc[USB_HID_DESC_SIZ] __ALIGN_END = {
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

#if (HID_CLASS_MODE == HID_MOUSE)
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

#if (HID_CLASS_MODE == HID_KEYBOARD)
__ALIGN_BEGIN static uint8_t
    HID_Keyboard_ReportDesc[HID_KEYBOARD_REPORT_DESC_SIZE] __ALIGN_END = {
        0x05, 0x01,        // Usage Page (Generic Desktop Ctrls)
        0x09, 0x06,        // Usage (Keyboard)
        0xA1, 0x01,        // Collection (Application)
        0x05, 0x07,        //   Usage Page (Kbrd/Keypad)
        0x19, 0xE0,        //   Usage Minimum (0xE0)
        0x29, 0xE7,        //   Usage Maximum (0xE7)
        0x15, 0x00,        //   Logical Minimum (0)
        0x25, 0x01,        //   Logical Maximum (1)
        0x75, 0x01,        //   Report Size (1)
        0x95, 0x08,        //   Report Count (8)
        0x81, 0x02,        //   Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
        0x95, 0x01,        //   Report Count (1)
        0x75, 0x08,        //   Report Size (8)
        0x81, 0x03,        //   Input (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
        0x95, 0x05,        //   Report Count (5)
        0x75, 0x01,        //   Report Size (1)
        0x05, 0x08,        //   Usage Page (LEDs)
        0x19, 0x01,        //   Usage Minimum (Num Lock)
        0x29, 0x05,        //   Usage Maximum (Kana)
        0x91, 0x02,        //   Output (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
        0x95, 0x01,        //   Report Count (1)
        0x75, 0x03,        //   Report Size (3)
        0x91, 0x03,        //   Output (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
        0x95, 0x06,        //   Report Count (6)
        0x75, 0x08,        //   Report Size (8)
        0x15, 0x00,        //   Logical Minimum (0)
        0x25, 0x65,        //   Logical Maximum (101)
        0x05, 0x07,        //   Usage Page (Kbrd/Keypad)
        0x19, 0x00,        //   Usage Minimum (0x00)
        0x29, 0x65,        //   Usage Maximum (0x65)
        0x81, 0x00,        //   Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)
        0xC0,              // End Collection

        // 63 bytes
};
#endif /* HID_KEYBOARD */

#if (HID_CLASS_MODE == HID_CUSTOM)
__ALIGN_BEGIN static uint8_t
    CUSTOM_HID_ReportDesc_FS[USBD_CUSTOM_REPORT_DESC_SIZE] __ALIGN_END = {
        //    0x05, 0xFF, // USAGE_PAGE(User define)
        //    0x09, 0xFF, // USAGE(User define)
        //    0xa1, 0x01, // COLLECTION (Application)
        //    /* 6 Bytes*/

        //    // The Input report
        ////    0x85, 0x01,
        //    0x05, 0x01, // USAGE_PAGE(1)
        //    0x19, 0x00, // USAGE_MINIMUM(0)
        //    0x29, 0xFF, // USAGE_MAXIMUM(255)
        //    0x15, 0x00, // LOGICAL_MINIMUM (0)
        //    0x25, 0xFF, // LOGICAL_MAXIMUM (255)
        //    0x75, 0x08, // REPORT_SIZE (8)
        //    0x95, 0x40, // REPORT_COUNT (63)
        //    0x81, 0x82, // INPUT (Data,Var,Abs)

        //    /* 22 Bytes */

        //    // The Output report
        ////    0x85, 0x02,
        //    0x05, 0x02, // USAGE_PAGE(2)
        //    0x19, 0x00, // USAGE_MINIMUM (0)
        //    0x29, 0xFF, // USAGE_MAXIMUM (255)
        //    0x15, 0x00, // LOGICAL_MINIMUM (0)
        //    0x25, 0xFF, // LOGICAL_MAXIMUM (255)
        //    0x75, 0x08, // REPORT_SIZE (8)
        //    0x95, 0x20, // REPORT_COUNT (32)
        //    0x91, 0x82, // OUTPUT (Data,Var,Abs)
        //    /* 38 Bytes */

        //    0xc0 // END_COLLECTION
        /* 39 Bytes */

        0x06, 0x00, 0xff, // USAGE_PAGE(Vendor Defined Page 1) 表示一个报文标签之类的用途页
        0x09, 0x01, // USAGE(Vendor Usage 1) 表示一个报告ID标志
        0xa1, 0x01, // COLLECTION (Application) 表示应用集合，下面用0xc0结束

        0x09, 0x01, // USAGE(Vendor Usage 1) 同下同名解析
        0x15, 0x00, // LOGICAL_MINIMUM (0) 同下同名解析
        0x26, 0xff, 0x00, // LOGICAL_MAXIMUM (255) 同下同名解析
        0x95, 0x40, // REPORT_COUNT (64) 同下REPORT_COUNT
        0x75, 0x08, // REPORT_SIZE (8) 同下REPORT_SIZE
        0x81, 0x02, // INPUT (Data,Var,Abs) 表示 USB 要输入数据到 PC 的功能

        0x09, 0x01, // USAGE(Vendor Usage 1) 每个功能的一个卷标志
        0x15, 0x00, // LOGICAL_MINIMUM (0) 表示每个传输数据最小限定为 0
        0x26, 0xff, 0x00, // LOGICAL_MAXIMUM (255) 表示每个传输数据最大限定为 255
        0x95, 0x40, // REPORT_COUNT (64) 每次接收数据长度，这里是 64 位
        0x75, 0x08, // REPORT_SIZE (8) 传输字段的宽度为
                    // 8bit，表示每个传输的数据的数据范围为 0~0xffff
        0x91, 0x02, // OUTPUT (Data,Var,Abs) 表示 USB 要接收 PC 的数据的功能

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

#if (HID_CLASS_MODE == HID_KEYBOARD)
uint8_t Report_buff[1] = {0};
#endif

#if (HID_CLASS_MODE == HID_CUSTOM)
uint8_t DataOut_Finished = true;
#endif
/*------------------------------------------------------------------------------------
                                            Functions
 -------------------------------------------------------------------------------------*/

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

    hhid =
        (USBD_HID_HandleTypeDef *)USBD_malloc(sizeof(USBD_HID_HandleTypeDef));

    if (hhid == NULL) {
        pdev->pClassData = NULL;
        return (uint8_t)USBD_EMEM;
    }

    pdev->pClassData                            = (void *)hhid;

    pdev->ep_in[HID_EPIN_ADDR & 0xFU].bInterval = HID_FS_BINTERVAL;
#if (HID_CLASS_MODE != HID_MOUSE)
    pdev->ep_in[HID_EPOUT_ADDR & 0xFU].bInterval = HID_FS_BINTERVAL;
#endif
    /* Open EP IN */
    (void)USBD_LL_OpenEP(pdev, HID_EPIN_ADDR, USBD_EP_TYPE_INTR, HID_EPIN_SIZE);
    pdev->ep_in[HID_EPIN_ADDR & 0xFU].is_used = 1U;
#if (HID_CLASS_MODE != HID_MOUSE)
    /* Open EP OUT */
    (void)USBD_LL_OpenEP(pdev, HID_EPOUT_ADDR, USBD_EP_TYPE_INTR,
                         HID_EPOUT_SIZE);
    pdev->ep_out[HID_EPOUT_ADDR & 0xFU].is_used = 1U;
#endif
    hhid->state = HID_IDLE; //HID_IDLE; //HID_BUSY;
#if (HID_CLASS_MODE != HID_MOUSE)
    /* Prepare Out endpoint to receive 1st packet */
    (void)USBD_LL_PrepareReceive(pdev, HID_EPOUT_ADDR, hhid->Report_buf,
                                 USBD_HID_OUTREPORT_BUF_SIZE);
#endif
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

    /* Close HID EP IN*/
    (void)USBD_LL_CloseEP(pdev, HID_EPIN_ADDR);
    pdev->ep_in[HID_EPIN_ADDR & 0xFU].is_used   = 0U;
    pdev->ep_in[HID_EPIN_ADDR & 0xFU].bInterval = 0U;
#if (HID_CLASS_MODE != HID_MOUSE)
    /* Close HID EP OUT */
    (void)USBD_LL_CloseEP(pdev, HID_EPOUT_ADDR);
    pdev->ep_out[HID_EPOUT_ADDR & 0xFU].is_used   = 0U;
    pdev->ep_out[HID_EPOUT_ADDR & 0xFU].bInterval = 0U;
#endif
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
//            if (pdev->dev_state == USBD_STATE_CONFIGURED)
//                hhid->state = HID_IDLE;
            break;

        case HID_REQ_GET_IDLE:
            (void)USBD_CtlSendData(pdev, (uint8_t *)&hhid->IdleState, 1U);
            break;
#if (HID_CLASS_MODE != HID_MOUSE)
        case HID_REQ_SET_REPORT:
            hhid->IsReportAvailable = 1U;
            (void)USBD_CtlPrepareRx(
                pdev, hhid->Report_buf,
                MIN(req->wLength, USBD_HID_OUTREPORT_BUF_SIZE));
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
            //            DEBUG("wValue: %x\n", req->wValue >> 8);
            if ((req->wValue >> 8) == HID_REPORT_DESC) {
#if (HID_CLASS_MODE == HID_MOUSE)
                len  = MIN(HID_MOUSE_REPORT_DESC_SIZE, req->wLength);
                pbuf = HID_MOUSE_ReportDesc;
#elif (HID_CLASS_MODE == HID_KEYBOARD)
                len  = MIN(HID_KEYBOARD_REPORT_DESC_SIZE, req->wLength);
                pbuf = HID_Keyboard_ReportDesc;
#elif (HID_CLASS_MODE == HID_CUSTOM)
                len  = MIN(USBD_CUSTOM_REPORT_DESC_SIZE, req->wLength);
                pbuf = CUSTOM_HID_ReportDesc_FS;
#endif
            } else if ((req->wValue >> 8) == HID_DESCRIPTOR_TYPE) {
                pbuf = USBD_HID_Desc;
                len  = MIN(USB_HID_DESC_SIZ, req->wLength);
            } else {
                USBD_CtlError(pdev, req);
                ret = USBD_FAIL;
                break;
            }
            (void)USBD_CtlSendData(pdev, pbuf, len);
//            if ((req->wValue >> 8) == HID_REPORT_DESC)
//                hhid->state = HID_IDLE;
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

    //    memcpy(Report_buff, hhid->Report_buf, USBD_HID_OUTREPORT_BUF_SIZE);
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
    USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    if (hhid->state == HID_IDLE) {
        if (USBD_OK == USBD_HID_ReceivePacket(pdev)) {
            DataOut_Finished = true;
        }
    } else {
        DataOut_Finished = false;
    }
    //    if(epnum != 0)
    //    {
    //        USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef
    //        *)pdev->pClassData; if(hhid->state != HID_IDLE)
    //              hhid->state = HID_IDLE;
    //    }

    return (uint8_t)USBD_OK;
}

#endif

#if (HID_CLASS_MODE == HID_MOUSE)
extern void GetPointerData(uint8_t *pbuf);
#endif

/**
 * @brief  USBD_HID_SendReport
 *         Send HID Report
 * @param  pdev: device instance
 * @param  ep_addr: send report ep address
 * @param  buff: pointer to report
 * @retval status
 */
uint8_t USBD_HID_SendReport(USBD_HandleTypeDef *pdev, uint8_t ep_addr,
                            uint8_t *report, uint16_t len)
{
    USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

    if (hhid == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    //    DEBUG("hhid->state: %d\n", hhid->state);
    if (pdev->dev_state == USBD_STATE_CONFIGURED) {
        if (hhid->state == HID_IDLE) 
        {
#if (HID_CLASS_MODE == HID_MOUSE)
#ifdef HID_MOUSE_TEST
            GetPointerData(report);
#endif
#endif
            hhid->state = HID_BUSY;
            (void)USBD_LL_Transmit(pdev, ep_addr, report, len);
        } 
        else {
            return (uint8_t)USBD_BUSY;
        }
    } else if (pdev->dev_state == USBD_STATE_SUSPENDED) {
        __HAL_PCD_UNGATE_PHYCLOCK(&hpcd_USB_OTG_FS);
        USBD_LL_Delay(10);
        HAL_PCD_ActivateRemoteWakeup(&hpcd_USB_OTG_FS);
        USBD_LL_Delay(20);
        HAL_PCD_DeActivateRemoteWakeup(&hpcd_USB_OTG_FS);
        USBD_LL_Delay(100);
        pdev->dev_state = pdev->dev_old_state;
        hhid->state     = HID_BUSY;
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
    /* Ensure that the FIFO is empty before a new transfer, this condition could
    be caused by  a new transfer before the end of the previous transfer */
    ((USBD_HID_HandleTypeDef *)pdev->pClassData)->state = HID_IDLE;

#if (HID_CLASS_MODE == HID_CUSTOM)
    if (DataOut_Finished == false) {
        USBD_HID_ReceivePacket(pdev);
        DataOut_Finished = true;
    }
#endif

    return (uint8_t)USBD_OK;
}

#if (HID_CLASS_MODE == HID_KEYBOARD)
/**
 * @brief  USBD_HID_ReceivePacket
 *         .
 * @param  pdev: device instance
 * @retval status
 */
uint8_t USBD_HID_ReceivePacket(USBD_HandleTypeDef *pdev)
{
    USBD_HID_HandleTypeDef *hhid;

    if (pdev->pClassData == NULL) {
        return (uint8_t)USBD_FAIL;
    }

    hhid = (USBD_HID_HandleTypeDef *)pdev->pClassData;

#if HID_EP1_OUTPUT
    /* Resume USB Out process */
    (void)USBD_LL_PrepareReceive(pdev, HID_EPOUT_ADDR, hhid->Report_buf,
                                 USBD_HID_OUTREPORT_BUF_SIZE);
#else
    /* Resume USB Out process */
    (void)USBD_LL_PrepareReceive(pdev, 0x00, hhid->Report_buf,
                                 USBD_HID_OUTREPORT_BUF_SIZE);
#endif

    for (uint8_t i = 0; i < USBD_HID_OUTREPORT_BUF_SIZE; i++) {
        Report_buff[i] = hhid->Report_buf[i];
        DEBUG("%02x ", hhid->Report_buf[i]);
    }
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
    USBD_HID_ReceivePacket(pdev);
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
        polling_interval = HID_FS_BINTERVAL;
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
#if (HID_CLASS_MODE == HID_CUSTOM)
//    USBD_EpDescTypeDef *pEpInDesc = USBD_GetEpDesc(USBD_HID_CfgDesc,
//    HID_EPIN_ADDR); USBD_EpDescTypeDef *pEpOutDesc =
//    USBD_GetEpDesc(USBD_HID_CfgDesc, HID_EPOUT_ADDR);
//
//    if (pEpInDesc != NULL)
//    {
//        pEpInDesc->wMaxPacketSize = HID_EPIN_SIZE;
//        pEpInDesc->bInterval = HID_FS_BINTERVAL;
//    }

//    if (pEpOutDesc != NULL)
//    {
//        pEpOutDesc->wMaxPacketSize = HID_EPOUT_SIZE;
//        pEpOutDesc->bInterval = HID_FS_BINTERVAL;
//    }
#endif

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
static uint8_t *USBD_HID_GetHSCfgDesc(uint16_t *length)
{
#if (HID_CLASS_MODE == HID_CUSTOM)
    //    USBD_EpDescTypeDef *pEpInDesc = USBD_GetEpDesc(USBD_HID_CfgDesc,
    //    HID_EPIN_ADDR); USBD_EpDescTypeDef *pEpOutDesc =
    //    USBD_GetEpDesc(USBD_HID_CfgDesc, HID_EPOUT_ADDR);

    //    if (pEpInDesc != NULL)
    //    {
    //        pEpInDesc->wMaxPacketSize = HID_EPIN_SIZE;
    //        pEpInDesc->bInterval = HID_HS_BINTERVAL;
    //    }

    //    if (pEpOutDesc != NULL)
    //    {
    //        pEpOutDesc->wMaxPacketSize = HID_EPOUT_SIZE;
    //        pEpOutDesc->bInterval = HID_HS_BINTERVAL;
    //    }

    *length = (uint16_t)sizeof(USBD_HID_CfgDesc);
    return USBD_HID_CfgDesc;
#else
    return 0;
#endif
}

/**
 * @brief  USBD_HID_GetOtherSpeedCfgDesc
 *         return other speed configuration descriptor
 * @param  speed : current device speed
 * @param  length : pointer data length
 * @retval pointer to descriptor buffer
 */
static uint8_t *USBD_HID_GetOtherSpeedCfgDesc(uint16_t *length)
{
#if (HID_CLASS_MODE == HID_CUSTOM)
    //    USBD_EpDescTypeDef *pEpInDesc = USBD_GetEpDesc(USBD_HID_CfgDesc,
    //    HID_EPIN_ADDR); USBD_EpDescTypeDef *pEpOutDesc =
    //    USBD_GetEpDesc(USBD_HID_CfgDesc, HID_EPOUT_ADDR);

    //    if (pEpInDesc != NULL)
    //    {
    //        pEpInDesc->wMaxPacketSize = HID_EPIN_SIZE;
    //        pEpInDesc->bInterval = HID_FS_BINTERVAL;
    //    }

    //    if (pEpOutDesc != NULL)
    //    {
    //        pEpOutDesc->wMaxPacketSize = HID_EPOUT_SIZE;
    //        pEpOutDesc->bInterval = HID_FS_BINTERVAL;
    //    }

    *length = (uint16_t)sizeof(USBD_HID_CfgDesc);
    return USBD_HID_CfgDesc;
#else
    return 0;
#endif
}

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

/**
 * @}
 */
