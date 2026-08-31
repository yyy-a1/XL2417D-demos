/*!
 * \file      usbd_cdc_if.c
 *
 * \brief     Usb device for Virtual Com Port.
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
#include "usbd_cdc_if.h"
#include "ringbuffer.h"

/*------------------------------------------------------------------------------------
                                         Global Variables
 -------------------------------------------------------------------------------------*/
/** @defgroup USBD_CDC_IF_Exported_Variables USBD_CDC_IF_Exported_Variables
 * @brief Public variables.
 * @{
 */
uint8_t Next_ep = 0;
extern USBD_HandleTypeDef hUsbDeviceFS;

/**
 * @}
 */

/*------------------------------------------------------------------------------------
                                          Local Variables
 -------------------------------------------------------------------------------------*/
/** Received data over USB are stored in this buffer      */
uint8_t UserRxBufferFS[APP_RX_DATA_SIZE];
uint16_t UserRxBufferLen = 0;

/** Data to send over USB CDC are stored in this buffer   */
uint8_t UserTxBufferFS[APP_TX_DATA_SIZE];
uint8_t UserReTx = false;

uint8_t TempBuffer[APP_TX_DATA_SIZE / 2];

/**
 * @}
 */

/*------------------------------------------------------------------------------------
                                          Func Prototype
 -------------------------------------------------------------------------------------*/
/** @defgroup USBD_CDC_IF_Private_FunctionPrototypes
 * USBD_CDC_IF_Private_FunctionPrototypes
 * @brief Private functions declaration.
 * @{
 */

static int8_t CDC_Init_FS(void);
static int8_t CDC_DeInit_FS(void);
static int8_t CDC_Control_FS(uint8_t cmd, uint8_t *pbuf, uint16_t length);
static int8_t CDC_Receive_FS(uint8_t *pbuf, uint32_t *Len);
static int8_t CDC_TransmitCplt_FS(uint8_t *pbuf, uint32_t *Len, uint8_t epnum);

/**
 * @}
 */

USBD_CDC_ItfTypeDef USBD_Interface_fops_FS = {CDC_Init_FS, CDC_DeInit_FS,
                                              CDC_Control_FS, CDC_Receive_FS,
                                              CDC_TransmitCplt_FS};

/*------------------------------------------------------------------------------------
                                            Functions
 -------------------------------------------------------------------------------------*/
/**
 * @brief  Initializes the CDC media low layer over the FS USB IP
 * @retval USBD_OK if all operations are OK else USBD_FAIL
 */
static int8_t CDC_Init_FS(void)
{
    /* Set Application Buffers */
    memset(TempBuffer, 0, sizeof(TempBuffer));
    UserRxBufferLen = 0;
    //  USB_FlushTxFifo(hpcd_USB_OTG_FS.Instance, 0x10U);
    USBD_CDC_SetTxBuffer(&hUsbDeviceFS, UserTxBufferFS, 0);
    USBD_CDC_SetRxBuffer(&hUsbDeviceFS, UserRxBufferFS);

    return (USBD_OK);
}

/**
 * @brief  DeInitializes the CDC media low layer
 * @retval USBD_OK if all operations are OK else USBD_FAIL
 */
static int8_t CDC_DeInit_FS(void) { return (USBD_OK); }

/**
 * @brief  Manage the CDC class requests
 * @param  cmd: Command code
 * @param  pbuf: Buffer containing command data (request parameters)
 * @param  length: Number of data to be sent (in bytes)
 * @retval Result of the operation: USBD_OK if all operations are OK else
 * USBD_FAIL
 */
static int8_t CDC_Control_FS(uint8_t cmd, uint8_t *pbuf, uint16_t length)
{
    switch (cmd) {
    case CDC_SEND_ENCAPSULATED_COMMAND:

        break;

    case CDC_GET_ENCAPSULATED_RESPONSE:

        break;

    case CDC_SET_COMM_FEATURE:

        break;

    case CDC_GET_COMM_FEATURE:

        break;

    case CDC_CLEAR_COMM_FEATURE:

        break;

        /*******************************************************************************/
        /* Line Coding Structure */
        /*-----------------------------------------------------------------------------*/
        /* Offset | Field       | Size | Value  | Description */
        /* 0      | dwDTERate   |   4  | Number |Data terminal rate, in bits per
         * second*/
        /* 4      | bCharFormat |   1  | Number | Stop bits */
        /*                                        0 - 1 Stop bit */
        /*                                        1 - 1.5 Stop bits */
        /*                                        2 - 2 Stop bits */
        /* 5      | bParityType |  1   | Number | Parity */
        /*                                        0 - None */
        /*                                        1 - Odd */
        /*                                        2 - Even */
        /*                                        3 - Mark */
        /*                                        4 - Space */
        /* 6      | bDataBits  |   1   | Number Data bits (5, 6, 7, 8 or 16). */
        /*******************************************************************************/
    case CDC_SET_LINE_CODING:

        break;

    case CDC_GET_LINE_CODING:

        break;

    case CDC_SET_CONTROL_LINE_STATE:

        break;

    case CDC_SEND_BREAK:

        break;

    default:
        break;
    }

    return (USBD_OK);
}

/**
 * @brief  Data received over USB OUT endpoint are sent over CDC interface
 *         through this function.
 *
 *         @note
 *         This function will issue a NAK packet on any OUT packet received on
 *         USB endpoint until exiting this function. If you exit this function
 *         before transfer is complete on CDC interface (ie. using DMA
 * controller) it will result in receiving more data while previous ones are
 * still not sent.
 *
 * @param  Buf: Buffer of data to be received
 * @param  Len: Number of data received (in bytes)
 * @retval Result of the operation: USBD_OK if all operations are OK else
 * USBD_FAIL
 */
static int8_t CDC_Receive_FS(uint8_t *Buf, uint32_t *Len)
{
    USBD_CDC_SetRxBuffer(&hUsbDeviceFS, &Buf[0]);
    USBD_CDC_ReceivePacket(&hUsbDeviceFS);
    // Receive Timer Refresh
    //  TIMER_SetUs(xl_TIMER0, CDC_RECV_TIMEOUT_MS);
    //  TIMER_Start_IT(xl_TIMER0);
    //  DEBUG("len %d\n", *Len);
    ////  Delay_Ms(10);
    //  if(*Len != 0)
    //  {
    //      if(UserRxBufferLen < (APP_TX_DATA_SIZE/2))
    //      {
    //          ring_buffer_queue_arr(&CDC_Rx, Buf, *Len);
    //          UserRxBufferLen += *Len;
    //      }
    //  }
    //  DEBUG("u_len %d\n", UserRxBufferLen);
    CDC_Transmit_FS(UserRxBufferFS, *Len, CDC_IN_EP);

    return (USBD_OK);
}

/**
 * @brief  CDC_Transmit_FS
 *         Data to send over USB IN endpoint are sent over CDC interface
 *         through this function.
 *         @note
 *
 *
 * @param  Buf: Buffer of data to be sent
 * @param  Len: Number of data to be sent (in bytes)
 * @retval USBD_OK if all operations are OK else USBD_FAIL or USBD_BUSY
 */
uint8_t CDC_Transmit_FS(uint8_t *Buf, uint16_t Len, uint8_t epnum)
{
    uint8_t result = USBD_OK;

    //  DEBUG("cdc_epnum: %d\n", epnum);
    USBD_CDC_HandleTypeDef *hcdc =
        (USBD_CDC_HandleTypeDef *)hUsbDeviceFS.pClassData;
    if (hcdc->TxState != 0) {
        //    DEBUG("bsy: %d\n", hcdc->TxState);
        return USBD_BUSY;
    }
    //  DEBUG("tx_len %d\r", Len);
    USBD_CDC_SetTxBuffer(&hUsbDeviceFS, Buf, Len);
    result = USBD_CDC_TransmitPacket(&hUsbDeviceFS, epnum);

    //  uint8_t packetSendCnt = Len / 64;
    //  uint8_t packetSendRem = Len % 64;
    //
    //  for(uint8_t i=0; i<packetSendCnt; i++)
    //  {
    //      USBD_CDC_SetTxBuffer(&hUsbDeviceFS, &Buf[i * 64], 64);
    //      result = USBD_CDC_TransmitPacket(&hUsbDeviceFS, epnum);
    //      while(hcdc->TxState != 0);
    //      USBD_CDC_SetTxBuffer(&hUsbDeviceFS, NULL, 0);
    //      result = USBD_CDC_TransmitPacket(&hUsbDeviceFS, epnum);
    //      while(hcdc->TxState != 0);
    //  }
    //
    //  if(packetSendRem != 0)
    //  {
    //      DEBUG("SendRem\r");
    //      USBD_CDC_SetTxBuffer(&hUsbDeviceFS, &Buf[Len - packetSendRem],
    //      packetSendRem); result = USBD_CDC_TransmitPacket(&hUsbDeviceFS,
    //      epnum);
    //  }
    //  while(hcdc->TxState != 0);
    //  memset(TempBuffer, 0, sizeof(TempBuffer));
    //  UserRxBufferLen = 0;

    return result;
}

/**
 * @brief  CDC_TransmitCplt_FS
 *         Data transmitted callback
 *
 *         @note
 *         This function is IN transfer complete callback used to inform user
 * that the submitted Data is successfully sent over USB.
 *
 * @param  Buf: Buffer of data to be received
 * @param  Len: Number of data received (in bytes)
 * @retval Result of the operation: USBD_OK if all operations are OK else
 * USBD_FAIL
 */
static int8_t CDC_TransmitCplt_FS(uint8_t *Buf, uint32_t *Len, uint8_t epnum)
{
    uint8_t result = USBD_OK;
    //  static uint8_t offset = 0;

    UNUSED(Buf);
    UNUSED(Len);
    UNUSED(epnum);

    //  if(UserReTx == true)
    //  {
    //      UserRxBufferLen -= CDC_DATA_FS_MAX_PACKET_SIZE;
    //      offset++;
    //      if(UserRxBufferLen > CDC_DATA_FS_MAX_PACKET_SIZE)
    //          CDC_Transmit_FS(TempBuffer+offset*CDC_DATA_FS_MAX_PACKET_SIZE,
    //                          CDC_DATA_FS_MAX_PACKET_SIZE, CDC_IN_EP);
    //      else
    //      {

    //          UserReTx = false;
    //          CDC_Transmit_FS(TempBuffer+offset*CDC_DATA_FS_MAX_PACKET_SIZE,
    //          UserRxBufferLen, CDC_IN_EP);
    //      }
    //  }
    //  else
    //  {
    //      if(UserRxBufferLen <= CDC_DATA_FS_MAX_PACKET_SIZE)
    //      {
    //          offset = 0;
    //          memset(TempBuffer, 0, sizeof(TempBuffer));
    //          UserRxBufferLen = 0;
    //      }
    //  }

    return result;
}
