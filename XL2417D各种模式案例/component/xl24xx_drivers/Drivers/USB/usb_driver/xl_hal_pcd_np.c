/*!
 * \file      xl_hal_pcd_np.c
 *
 * \brief     PCD HAL module driver.(use non-periodic fifo)
 *              This file provides firmware functions to manage the following
 *              functionalities of the USB Peripheral Controller:
 *              + Initialization and de-initialization functions
 *              + IO operation functions
 *              + Peripheral Control functions
 *              + Peripheral State functions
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

   @verbatim
  ==============================================================================
                    ##### How to use this driver #####
  ==============================================================================
    [..]
      The PCD HAL driver can be used as follows:

     (#) Declare a PCD_HandleTypeDef handle structure, for example:
         PCD_HandleTypeDef  hpcd;

     (#) Fill parameters of Init structure in HCD handle

     (#) Call HAL_PCD_Init() API to initialize the PCD peripheral (Core, Device core, ...)

     (#) Initialize the PCD low level resources through the HAL_PCD_MspInit() API:
         (##) Enable the PCD/USB Low Level interface clock using
              (+++) __HAL_RCC_USB_OTG_FS_CLK_ENABLE();
              (+++) __HAL_RCC_USB_OTG_HS_CLK_ENABLE(); (For High Speed Mode)

         (##) Initialize the related GPIO clocks
         (##) Configure PCD pin-out
         (##) Configure PCD NVIC interrupt

     (#)Associate the Upper USB device stack to the HAL PCD Driver:
         (##) hpcd.pData = pdev;

     (#)Enable PCD transmission and reception:
         (##) HAL_PCD_Start();

  @endverbatim
  
 */

/*-----------------------------------------------------------------------------------
	                               INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "xl_hal_pcd_np.h"
#include "xl_hal_usb.h"
#include "usbd_def.h"

/*------------------------------------------------------------------------------------
	                                 Global Variables
 -------------------------------------------------------------------------------------*/
/* ep number change sign */
volatile uint32_t epnum_change = 0;

#ifdef HAL_PCD_MODULE_ENABLED
#if defined (USB_OTG_FS)

/*------------------------------------------------------------------------------------
	                                     Macros
 ------------------------------------------- -----------------------------------------*/
/** @defgroup PCD_Private_Macros PCD Private Macros
  * @{
  */
#define PCD_MIN(a, b)  (((a) < (b)) ? (a) : (b))
#define PCD_MAX(a, b)  (((a) > (b)) ? (a) : (b))

/*------------------------------------------------------------------------------------
	                                  Func Prototype
 -------------------------------------------------------------------------------------*/
/** @defgroup PCD_Private_Functions PCD Private Functions
  * @{
  */
//static uint32_t PCD_NpTxFifoEmpty(PCD_HandleTypeDef *hpcd, uint32_t epnum);
//static HAL_StatusTypeDef PCD_WriteEmptyTxFifo(PCD_HandleTypeDef *hpcd, uint32_t epnum);
static uint32_t PCD_NpTxFifoEmpty(PCD_HandleTypeDef *hpcd);
static HAL_StatusTypeDef PCD_EP_OutXfrComplete_int(PCD_HandleTypeDef *hpcd, uint32_t epnum);
static HAL_StatusTypeDef PCD_EP_OutSetupPacket_int(PCD_HandleTypeDef *hpcd, uint32_t epnum);

/*------------------------------------------------------------------------------------
	                                    Functions
 -------------------------------------------------------------------------------------*/
/** @defgroup PCD_Exported_Functions_Group1 Initialization and de-initialization functions
  *  @brief    Initialization and Configuration functions
  *
@verbatim
 ===============================================================================
            ##### Initialization and de-initialization functions #####
 ===============================================================================
    [..]  This section provides functions allowing to:

@endverbatim
  * @{
  */

__weak void HAL_PCDEx_LPM_Callback(PCD_HandleTypeDef *hpcd, PCD_LPM_MsgTypeDef msg)
{
    /* Prevent unused argument(s) compilation warning */
    UNUSED(hpcd);
    UNUSED(msg);

    /* NOTE : This function should not be modified, when the callback is needed,
              the HAL_PCDEx_LPM_Callback could be implemented in the user file
     */
}

/**
  * @brief  Initializes the PCD according to the specified
  *         parameters in the PCD_InitTypeDef and initialize the associated handle.
  * @param  hpcd PCD handle
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_PCD_Init(PCD_HandleTypeDef *hpcd)
{
//    USB_OTG_GlobalTypeDef *USBx;
    uint8_t i;

    /* Check the PCD handle allocation */
    if (hpcd == NULL)
    {
        return HAL_ERROR;
    }

    if (hpcd->State == HAL_PCD_STATE_RESET)
    {
        /* Allocate lock resource and initialize it */
        hpcd->Lock = HAL_UNLOCKED;

        /* Init the low level hardware : GPIO, CLOCK, NVIC... */
        HAL_PCD_MspInit(hpcd);
    }

    hpcd->State = HAL_PCD_STATE_BUSY;

    /* Disable the Interrupts */
    __HAL_PCD_DISABLE(hpcd);

    /*Init the Core (common init.) */
    if (USB_CoreInit(hpcd->Instance, hpcd->Init) != HAL_OK)
    {
        hpcd->State = HAL_PCD_STATE_ERROR;
        return HAL_ERROR;
    }

    // HAL_PCDEx_SetRxFiFo(&hpcd_USB_OTG_FS, 0x30);
    // HAL_PCDEx_SetTxFiFo(&hpcd_USB_OTG_FS, 0, 0x20);
    // HAL_PCDEx_SetTxFiFo(&hpcd_USB_OTG_FS, 1, 0x8);

    /* Force Device Mode*/
    (void)USB_SetCurrentMode(hpcd->Instance, USB_DEVICE_MODE);

    /* Init endpoints structures */
    for (i = 0U; i < hpcd->Init.dev_endpoints; i++)
    {
        /* Init ep structure */
        hpcd->IN_ep[i].is_in = 1U;
        hpcd->IN_ep[i].num = i;
        hpcd->IN_ep[i].tx_fifo_num = i;
        /* Control until ep is activated */
        hpcd->IN_ep[i].type = EP_TYPE_CTRL;
        hpcd->IN_ep[i].maxpacket = 0U;
        hpcd->IN_ep[i].xfer_buff = 0U;
        hpcd->IN_ep[i].xfer_len = 0U;
    }

    for (i = 0U; i < hpcd->Init.dev_endpoints; i++)
    {
        hpcd->OUT_ep[i].is_in = 0U;
        hpcd->OUT_ep[i].num = i;
        /* Control until ep is activated */
        hpcd->OUT_ep[i].type = EP_TYPE_CTRL;
        hpcd->OUT_ep[i].maxpacket = 0U;
        hpcd->OUT_ep[i].xfer_buff = 0U;
        hpcd->OUT_ep[i].xfer_len = 0U;
    }

    /* Init Device */
    if (USB_DevInit(hpcd->Instance, hpcd->Init) != HAL_OK)
    {
        hpcd->State = HAL_PCD_STATE_ERROR;
        return HAL_ERROR;
    }

    hpcd->USB_Address = 0U;
    hpcd->State = HAL_PCD_STATE_READY;
    (void)USB_DevDisconnect(hpcd->Instance);

    return HAL_OK;
}

/**
  * @brief  DeInitializes the PCD peripheral.
  * @param  hpcd PCD handle
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_PCD_DeInit(PCD_HandleTypeDef *hpcd)
{
    /* Check the PCD handle allocation */
    if (hpcd == NULL)
    {
        return HAL_ERROR;
    }

    hpcd->State = HAL_PCD_STATE_BUSY;

    /* Stop Device */
    if (USB_StopDevice(hpcd->Instance) != HAL_OK)
    {
        return HAL_ERROR;
    }

    /* DeInit the low level hardware: CLOCK, NVIC.*/
    HAL_PCD_MspDeInit(hpcd);
    
    hpcd->State = HAL_PCD_STATE_RESET;

    return HAL_OK;
}

/**
  * @brief  Initializes the PCD MSP.
  * @param  hpcd PCD handle
  * @retval None
  */
__weak void HAL_PCD_MspInit(PCD_HandleTypeDef *hpcd)
{
//    USB_Phy_Init( );
//    USB_Phy_Enable( );
//    USB_Current_Ctrl( 0 );
////    NVIC_SetPriority(USB_IRQn, 0);  // MSC mode do not SET!!!!
//    USB_Phy_DP_Oprt(PULL_UP);
////    USB_Phy_DM_Oprt(PULL_UP);
//    HAL_Delay(100); //for(int i = 0; i < 0x455000*2; i++);//HAL_Delay(2000);
//    NVIC_EnableIRQ(USB_IRQn);
}

/**
  * @brief  DeInitializes PCD MSP.
  * @param  hpcd PCD handle
  * @retval None
  */
__weak void HAL_PCD_MspDeInit(PCD_HandleTypeDef *hpcd)
{
    /* Prevent unused argument(s) compilation warning */
    UNUSED(hpcd);

    /* NOTE : This function should not be modified, when the callback is needed,
              the HAL_PCD_MspDeInit could be implemented in the user file
     */
}

/** @defgroup PCD_Exported_Functions_Group2 Input and Output operation functions
  *  @brief   Data transfers functions
  *
@verbatim
 ===============================================================================
                      ##### IO operation functions #####
 ===============================================================================
    [..]
    This subsection provides a set of functions allowing to manage the PCD data
    transfers.

@endverbatim
  * @{
  */

/**
  * @brief  Start the USB device
  * @param  hpcd PCD handle
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_PCD_Start(PCD_HandleTypeDef *hpcd)
{
//    USB_OTG_GlobalTypeDef *USBx = hpcd->Instance;

    __HAL_LOCK(hpcd);

    if ((hpcd->Init.battery_charging_enable == 1U) &&
            (hpcd->Init.phy_itface != USB_OTG_ULPI_PHY))
    {
        /* Enable USB Transceiver */
//        USBx->GCCFG |= USB_OTG_GCCFG_PWRDWN;
    }

    __HAL_PCD_ENABLE(hpcd);
    (void)USB_DevConnect(hpcd->Instance);
    __HAL_UNLOCK(hpcd);

    return HAL_OK;
}

/**
  * @brief  Stop the USB device.
  * @param  hpcd PCD handle
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_PCD_Stop(PCD_HandleTypeDef *hpcd)
{
//    USB_OTG_GlobalTypeDef *USBx = hpcd->Instance;

    __HAL_LOCK(hpcd);
    __HAL_PCD_DISABLE(hpcd);
    (void)USB_DevDisconnect(hpcd->Instance);

    (void)USB_FlushTxFifo(hpcd->Instance, 0x10U); 

    if ((hpcd->Init.battery_charging_enable == 1U) &&
            (hpcd->Init.phy_itface != USB_OTG_ULPI_PHY))
    {
        /* Disable USB Transceiver */
//        USBx->GCCFG &= ~(USB_OTG_GCCFG_PWRDWN);
    }

    __HAL_UNLOCK(hpcd);

    return HAL_OK;
}

/**
  * @brief  Handles PCD interrupt request.
  * @param  hpcd PCD handle
  * @retval HAL status
  */
void HAL_PCD_IRQHandler(PCD_HandleTypeDef *hpcd)
{
    USB_OTG_GlobalTypeDef *USBx = hpcd->Instance;
    uint32_t USBx_BASE = (uint32_t)USBx;
    USB_OTG_EPTypeDef *ep;
    uint32_t i;
    uint32_t ep_intr;
    uint32_t epint;
    uint32_t epnum;
    uint32_t RegVal;

    /* ensure that we are in device mode */
    if(USB_GetMode(hpcd->Instance) == USB_OTG_MODE_DEVICE)
    {
        /* avoid spurious interrupt */
        if (__HAL_PCD_IS_INVALID_INTERRUPT(hpcd))
        {
            USBD_UsrLog( "__INVALID_intr__: 0x%08X, 0x%08X\r\n", USBx->GINTSTS, USBx->GINTMSK );
            return;
        }

        /* store current frame number */
        hpcd->FrameNumber = (USBx_DEVICE->DSTS & USB_OTG_DSTS_FNSOF_Msk) >> USB_OTG_DSTS_FNSOF_Pos;

        // alex revise
        /* Handle Np TxFIFO empty Interrupt */
        if (__HAL_PCD_GET_FLAG(hpcd, USB_OTG_GINTSTS_NPTXFE))
        {
            (void)PCD_NpTxFifoEmpty(hpcd);
        }
        
        /* Handle RxQLevel Interrupt */
        if (__HAL_PCD_GET_FLAG(hpcd, USB_OTG_GINTSTS_RXFLVL))
        {
            USB_MASK_INTERRUPT(hpcd->Instance, USB_OTG_GINTSTS_RXFLVL);

            RegVal = USBx->GRXSTSP;
            USBD_UsrLog( "__RXSTSP: 0x%04X\r\n", RegVal );

            ep = &hpcd->OUT_ep[RegVal & USB_OTG_GRXSTSP_EPNUM];
            
            if (((RegVal & USB_OTG_GRXSTSP_PKTSTS) >> 17) ==  STS_DATA_UPDT)
            {
                USBD_UsrLog( "__UPDT__\r\n" );
                if ((RegVal & USB_OTG_GRXSTSP_BCNT) != 0U)
                {
                    USBD_UsrLog( "__BCNT__\r\n" );
                    (void)USB_ReadPacket(USBx, ep->xfer_buff,
                                         (uint16_t)((RegVal & USB_OTG_GRXSTSP_BCNT) >> 4));

                    ep->xfer_buff += (RegVal & USB_OTG_GRXSTSP_BCNT) >> 4;
                    ep->xfer_count += (RegVal & USB_OTG_GRXSTSP_BCNT) >> 4;
                }
            }
            else if (((RegVal & USB_OTG_GRXSTSP_PKTSTS) >> 17) == STS_SETUP_UPDT)
            {
                USBD_UsrLog( "__STS_SETUP__\r\n" );
                (void)USB_ReadPacket(USBx, (uint8_t *)hpcd->Setup, 8U);
                ep->xfer_count += (RegVal & USB_OTG_GRXSTSP_BCNT) >> 4;
            }
            else
            {
                /* ... */ //USBD_UsrLog( "__STS_NONE__\r\n" );
            }
            USB_UNMASK_INTERRUPT(hpcd->Instance, USB_OTG_GINTSTS_RXFLVL);
        }
        /* Handle OUT endpoint interrupt */
        if (__HAL_PCD_GET_FLAG(hpcd, USB_OTG_GINTSTS_OEPINT))
        {
            USBD_UsrLog( "__OEPINT__: 0x%04X\r\n", USBx->GINTSTS );

            epnum = 0U;

            /* Read in the device interrupt bits */
            ep_intr = USB_ReadDevAllOutEpInterrupt(hpcd->Instance);
            USBD_UsrLog( "__EP_INTR__: 0x%08X\r\n", ep_intr );
            while (ep_intr != 0U)
            {
              if ((ep_intr & 0x1U) != 0U)
              {
                epint = USB_ReadDevOutEPInterrupt(hpcd->Instance, (uint8_t)epnum);

                if ((epint & USB_OTG_DOEPINT_XFRC) == USB_OTG_DOEPINT_XFRC)
                {
                  USBD_UsrLog( "__DOEPINT_XFRC__\r\n" );
                  
                  (void)PCD_EP_OutXfrComplete_int(hpcd, epnum);
                  CLEAR_OUT_EP_INTR(epnum, USB_OTG_DOEPINT_XFRC);
                }

                if ((epint & USB_OTG_DOEPINT_STUP) == USB_OTG_DOEPINT_STUP)
                {
                  USBD_UsrLog( "__DOEPINT_STUP__\r\n" );
              
                  /* Class B setup phase done for previous decoded setup */
                  (void)PCD_EP_OutSetupPacket_int(hpcd, epnum);
                  CLEAR_OUT_EP_INTR(epnum, USB_OTG_DOEPINT_STUP);
                }

                if ((epint & USB_OTG_DOEPINT_OTEPDIS) == USB_OTG_DOEPINT_OTEPDIS)
                {
                  USBD_UsrLog( "__DOEPINT_OTEPDIS__\r\n" );
                  CLEAR_OUT_EP_INTR(epnum, USB_OTG_DOEPINT_OTEPDIS);
                }

                /* Clear OUT Endpoint disable interrupt */
                if ((epint & USB_OTG_DOEPINT_EPDISD) == USB_OTG_DOEPINT_EPDISD)
                {
                  USBD_UsrLog( "__DOEPINT_EPDISD__\r\n" );
                  if ((USBx->GINTSTS & USB_OTG_GINTSTS_BOUTNAKEFF) == USB_OTG_GINTSTS_BOUTNAKEFF)
                  {
                    USBx_DEVICE->DCTL |= USB_OTG_DCTL_CGONAK;
//                    USBD_UsrLog( "__GINTSTS_BOUTNAKEFF__\r\n" );
                  }

                  ep = &hpcd->OUT_ep[epnum];

                  if (ep->is_iso_incomplete == 1U)
                  {
                    ep->is_iso_incomplete = 0U;

                    HAL_PCD_ISOOUTIncompleteCallback(hpcd, (uint8_t)epnum);
                  }

                  CLEAR_OUT_EP_INTR(epnum, USB_OTG_DOEPINT_EPDISD);
                }

                /* Clear Status Phase Received interrupt */
                if ((epint & USB_OTG_DOEPINT_OTEPSPR) == USB_OTG_DOEPINT_OTEPSPR)
                {
                  CLEAR_OUT_EP_INTR(epnum, USB_OTG_DOEPINT_OTEPSPR);
//                  USBD_UsrLog( "__DOEPINT_OTEPSPR__\r\n" );
                }

                /* Clear OUT NAK interrupt */
                if ((epint & USB_OTG_DOEPINT_NAK) == USB_OTG_DOEPINT_NAK)
                {
                  CLEAR_OUT_EP_INTR(epnum, USB_OTG_DOEPINT_NAK);
//                  USBD_UsrLog( "__DOEPINT_NAK__\r\n" );
                }
              }
              epnum++;
              ep_intr >>= 1U;
            }
        }
        /* Handle IN endpoint interrupt */
        if (__HAL_PCD_GET_FLAG(hpcd, USB_OTG_GINTSTS_IEPINT))
        {
            USBD_UsrLog( "__IEPINT__: 0x%04X\r\n", USBx->GINTSTS );
//            printf( "IN\n");
            /* Read in the device interrupt bits */
            ep_intr = USB_ReadDevAllInEpInterrupt(hpcd->Instance);;

            epnum = 0U;
#if USB_HID            
//            if(ep_intr == 0)
//            {
//                HAL_Delay(5);
//                (void)USB_FlushTxFifo(hpcd->Instance, 0x00U);
//                (void)USB_FlushTxFifo(hpcd->Instance, 0x01U);
//                for (i = 0U; i < hpcd->Init.dev_endpoints; i++)
//                {
//                    USBx_INEP(i)->DIEPINT = 0x00U;  //0xFFU;
//                    USBx_OUTEP(i)->DOEPINT = 0x00U; //0xFFU;
//                }
//            }
#endif          
            while (ep_intr != 0U)
            {
              if ((ep_intr & 0x1U) != 0U) /* In ITR */
              {
                epint = USB_ReadDevInEPInterrupt(hpcd->Instance, (uint8_t)epnum);
//                printf("**IN_epint: %d, epnum: %d**\n", epint, epnum);
                if ((epint & USB_OTG_DIEPINT_XFRC) == USB_OTG_DIEPINT_XFRC)
                {
                  USBD_UsrLog( "__DIEPINT_XFRC__\r\n" );
//                  printf( "__DIEPINT_XFRC__\r\n" );
                    epnum_change &= ~(1<<epnum);
//                    DEBUG("epnum_change %d\n", epnum_change);
                    if(epnum_change == 0) 
                    {
                        USBx->GINTMSK &= ~((uint32_t)0x1UL << 5);
                    }

                  CLEAR_IN_EP_INTR(epnum, USB_OTG_DIEPINT_XFRC);
                  HAL_PCD_DataInStageCallback(hpcd, (uint8_t)epnum);

                }

//                if ((epint & USB_OTG_DIEPINT_TOC) == USB_OTG_DIEPINT_TOC)
//                {
//                  CLEAR_IN_EP_INTR(epnum, USB_OTG_DIEPINT_TOC);
////                  USBD_UsrLog( "__DIEPINT_TOC__\r\n" );
//                }
//                if ((epint & USB_OTG_DIEPINT_ITTXFE) == USB_OTG_DIEPINT_ITTXFE)
//                {
//                  CLEAR_IN_EP_INTR(epnum, USB_OTG_DIEPINT_ITTXFE);
////                  USBD_UsrLog( "__DIEPINT_ITTXFE__\r\n" );
//                }
//                if ((epint & USB_OTG_DIEPINT_INEPNE) == USB_OTG_DIEPINT_INEPNE)
//                {
//                  CLEAR_IN_EP_INTR(epnum, USB_OTG_DIEPINT_INEPNE);
////                  USBD_UsrLog( "__DIEPINT_INEPNE__\r\n" );
//                }
//                if ((epint & USB_OTG_DIEPINT_EPDISD) == USB_OTG_DIEPINT_EPDISD)
//                {
//                  (void)USB_FlushTxFifo(USBx, epnum);  //epnum

//                  ep = &hpcd->IN_ep[epnum];

//                  if (ep->is_iso_incomplete == 1U)
//                  {
//                    ep->is_iso_incomplete = 0U;

//                    HAL_PCD_ISOINIncompleteCallback(hpcd, (uint8_t)epnum);
//                  }

//                  CLEAR_IN_EP_INTR(epnum, USB_OTG_DIEPINT_EPDISD);
////                  USBD_UsrLog( "__DIEPINT_EPDISD__\r\n" );
//                }
                if ((epint & USB_OTG_DIEPINT_TXFE) == USB_OTG_DIEPINT_TXFE)
                {
                    DEBUG( "USB_OTG_DIEPINT_TXFE\r\n" );
//                  (void)PCD_WriteEmptyTxFifo(hpcd, epnum);
                }
              }
              epnum++;
              ep_intr >>= 1;
            }
        }

        /* Handle Np TxFIFO empty Interrupt */
//        if (__HAL_PCD_GET_FLAG(hpcd, USB_OTG_GINTSTS_NPTXFE))
//        {
//            (void)PCD_NpTxFifoEmpty(hpcd);
//        }
       
        if (__HAL_PCD_GET_FLAG(hpcd, USB_OTG_GINTSTS_MMIS))
        {
          /* incorrect mode, acknowledge the interrupt */
          __HAL_PCD_CLEAR_FLAG(hpcd, USB_OTG_GINTSTS_MMIS);
        }
 
        /* Handle Resume Interrupt */
        if (__HAL_PCD_GET_FLAG(hpcd, USB_OTG_GINTSTS_WKUINT))
        {
            USBD_UsrLog( "__PCD_GINTSTS_WKUINT__\r\n" );

            /* Clear the Remote Wake-up Signaling */
            USBx_DEVICE->DCTL &= ~USB_OTG_DCTL_RWUSIG;

            if (hpcd->LPM_State == LPM_L1)
            {
//              USBD_UsrLog( "__LPM_State_: 0x%02X\r\n", hpcd->LPM_State );
              hpcd->LPM_State = LPM_L0;

              HAL_PCDEx_LPM_Callback(hpcd, PCD_LPM_L0_ACTIVE);
            }
            else
            {
              HAL_PCD_ResumeCallback(hpcd);
//              USBD_UsrLog( "__LPM_NOT_L1_: 0x%02X\r\n", hpcd->LPM_State );
            }

            __HAL_PCD_CLEAR_FLAG(hpcd, USB_OTG_GINTSTS_WKUINT);
        }

        /* Handle Suspend Interrupt */
        if (__HAL_PCD_GET_FLAG(hpcd, USB_OTG_GINTSTS_USBSUSP))
        {
            USBD_UsrLog( "__USBSUSP: 0x%04X\r\n", RegVal );        

            if ((USBx_DEVICE->DSTS & USB_OTG_DSTS_SUSPSTS) == USB_OTG_DSTS_SUSPSTS)
            {
                HAL_PCD_SuspendCallback(hpcd);
            }
            __HAL_PCD_CLEAR_FLAG(hpcd, USB_OTG_GINTSTS_USBSUSP);
        }

        /* Handle Reset Interrupt */
        if (__HAL_PCD_GET_FLAG(hpcd, USB_OTG_GINTSTS_USBRST))
        {
            USBD_UsrLog( "__PCD_GINTSTS_USBRST__\r\n" );
            
            USBD_HandleTypeDef *pdev = (USBD_HandleTypeDef*)hpcd->pData;
            if (pdev->dev_state == USBD_STATE_SUSPENDED)
            {
                pdev->dev_state = 0x00;
            }
            
            USBx_DEVICE->DCTL &= ~USB_OTG_DCTL_RWUSIG;
            (void)USB_FlushTxFifo(hpcd->Instance, 0x10U);  // alex revise
//            (void)USB_FlushRxFifo(hpcd->Instance);
//            (void)USB_FlushTxFifo(hpcd->Instance, 0x10U);

            for (i = 0U; i < hpcd->Init.dev_endpoints; i++)
            {
                USBx_INEP(i)->DIEPINT = 0xFFU;  //0xFFU;
                USBx_OUTEP(i)->DOEPINT = 0xFFU; //0xFFU;
//                USBx_INEP(i)->DIEPINT = 0xFB7FU;
//                USBx_INEP(i)->DIEPCTL &= ~USB_OTG_DIEPCTL_STALL;
//                USBx_OUTEP(i)->DOEPINT = 0xFB7FU;
//                USBx_OUTEP(i)->DOEPCTL &= ~USB_OTG_DOEPCTL_STALL;
//                USBx_OUTEP(i)->DOEPCTL |= USB_OTG_DOEPCTL_SNAK;
            }
            USBx_DEVICE->DAINT = 0xFFFFFFFF;  //alex revise
            USBx_DEVICE->DAINTMSK |= 0x10001U;

            if (hpcd->Init.use_dedicated_ep1 != 0U)
            {
//              USBD_UsrLog( "__EP1__: 0x%04X\r\n", hpcd->Init.use_dedicated_ep1 );
//              USBx_DEVICE->DOUTEP1MSK |= USB_OTG_DOEPMSK_STUPM |
//                                         USB_OTG_DOEPMSK_XFRCM |
//                                         USB_OTG_DOEPMSK_EPDM;

//              USBx_DEVICE->DINEP1MSK |= USB_OTG_DIEPMSK_TOM |
//                                        USB_OTG_DIEPMSK_XFRCM |
//                                        USB_OTG_DIEPMSK_EPDM;
            }
            else
            {
              USBx_DEVICE->DOEPMSK |= USB_OTG_DOEPMSK_STUPM |
                                      USB_OTG_DOEPMSK_XFRCM |
                                      USB_OTG_DOEPMSK_EPDM ;//|
//                                      USB_OTG_DOEPMSK_OTEPSPRM |
//                                      USB_OTG_DOEPMSK_NAKM;

              USBx_DEVICE->DIEPMSK |= USB_OTG_DIEPMSK_TOM |
                                      USB_OTG_DIEPMSK_XFRCM |
                                      USB_OTG_DIEPMSK_EPDM;
//              USBD_UsrLog("DIEPMSK: 0x%04x\n", __func__, USBx_DEVICE->DIEPMSK);
            }


            /* Set Default Address to 0 */
            USBx_DEVICE->DCFG &= ~USB_OTG_DCFG_DAD;

            /* setup EP0 to receive SETUP packets */
            (void)USB_EP0_OutStart(hpcd->Instance, (uint8_t)hpcd->Init.dma_enable,
                                   (uint8_t *)hpcd->Setup);
            epnum_change = 0;
            __HAL_PCD_CLEAR_FLAG(hpcd, USB_OTG_GINTSTS_USBRST);
        }

        /* Handle Enumeration done Interrupt */
        if (__HAL_PCD_GET_FLAG(hpcd, USB_OTG_GINTSTS_ENUMDNE))
        {
            USBD_UsrLog( "__PCD_GINTSTS_ENUMDNE__\r\n" );
            
            (void)USB_ActivateSetup(hpcd->Instance);
            hpcd->Init.speed = USB_GetDevSpeed(hpcd->Instance);

            /* Set USB Turnaround time */
            (void)USB_SetTurnaroundTime(hpcd->Instance,
                                        xl_clock_hfclk_in_get(), //HAL_RCC_GetHCLKFreq(),
                                        (uint8_t)hpcd->Init.speed);

            HAL_PCD_ResetCallback(hpcd);

            __HAL_PCD_CLEAR_FLAG(hpcd, USB_OTG_GINTSTS_ENUMDNE);
        }

        /* Handle SOF Interrupt */
        if (__HAL_PCD_GET_FLAG(hpcd, USB_OTG_GINTSTS_SOF))
        {
//            USBD_UsrLog( "__SOF__\r\n" );
            HAL_PCD_SOFCallback(hpcd);

            __HAL_PCD_CLEAR_FLAG(hpcd, USB_OTG_GINTSTS_SOF);
        }

        /* Handle Global OUT NAK effective Interrupt */
        if (__HAL_PCD_GET_FLAG(hpcd, USB_OTG_GINTSTS_BOUTNAKEFF))
        {
//            USBD_UsrLog( "__PCD_GINTSTS_BOUTNAKEFF__\r\n" );
            USBx->GINTMSK &= ~USB_OTG_GINTMSK_GONAKEFFM;

            for (epnum = 1U; epnum < hpcd->Init.dev_endpoints; epnum++)
            {
              if (hpcd->OUT_ep[epnum].is_iso_incomplete == 1U)
              {
                /* Abort current transaction and disable the EP */
                (void)HAL_PCD_EP_Abort(hpcd, (uint8_t)epnum);
              }
            }
        }

        /* Handle Incomplete ISO IN Interrupt */
        if (__HAL_PCD_GET_FLAG(hpcd, USB_OTG_GINTSTS_IISOIXFR))
        {
//          USBD_UsrLog( "__PCD_GINTSTS_IISOIXFR__\r\n" );
          for (epnum = 1U; epnum < hpcd->Init.dev_endpoints; epnum++)
          {
            RegVal = USBx_INEP(epnum)->DIEPCTL;

            if ((hpcd->IN_ep[epnum].type == EP_TYPE_ISOC) &&
                ((RegVal & USB_OTG_DIEPCTL_EPENA) == USB_OTG_DIEPCTL_EPENA))
            {
              hpcd->IN_ep[epnum].is_iso_incomplete = 1U;

              /* Abort current transaction and disable the EP */
              (void)HAL_PCD_EP_Abort(hpcd, (uint8_t)(epnum | 0x80U));
            }
          }

          __HAL_PCD_CLEAR_FLAG(hpcd, USB_OTG_GINTSTS_IISOIXFR);
        }

        /* Handle Incomplete ISO OUT Interrupt */
        if (__HAL_PCD_GET_FLAG(hpcd, USB_OTG_GINTSTS_PXFR_INCOMPISOOUT))
        {
//            USBD_UsrLog( "__ISO_OUT__\r\n" );
            for (epnum = 1U; epnum < hpcd->Init.dev_endpoints; epnum++)
            {
              RegVal = USBx_OUTEP(epnum)->DOEPCTL;

              if ((hpcd->OUT_ep[epnum].type == EP_TYPE_ISOC) &&
                  ((RegVal & USB_OTG_DOEPCTL_EPENA) == USB_OTG_DOEPCTL_EPENA) &&
                  ((RegVal & (0x1U << 16)) == (hpcd->FrameNumber & 0x1U)))
              {
                hpcd->OUT_ep[epnum].is_iso_incomplete = 1U;

                USBx->GINTMSK |= USB_OTG_GINTMSK_GONAKEFFM;

                if ((USBx->GINTSTS & USB_OTG_GINTSTS_BOUTNAKEFF) == 0U)
                {
                  USBx_DEVICE->DCTL |= USB_OTG_DCTL_SGONAK;
                  break;
                }
              }
            }

          __HAL_PCD_CLEAR_FLAG(hpcd, USB_OTG_GINTSTS_PXFR_INCOMPISOOUT);
        }

        /* Handle Connection event Interrupt */
        if (__HAL_PCD_GET_FLAG(hpcd, USB_OTG_GINTSTS_SRQINT))
        {
          printf( "__PCD_GINTSTS_SRQINT__\r\n" );//USBD_UsrLog( "__PCD_GINTSTS_SRQINT__\r\n" );
          HAL_PCD_ConnectCallback(hpcd);

          __HAL_PCD_CLEAR_FLAG(hpcd, USB_OTG_GINTSTS_SRQINT);
        }

        /* Handle Disconnection event Interrupt */
        if (__HAL_PCD_GET_FLAG(hpcd, USB_OTG_GINTSTS_OTGINT))
        {
          RegVal = hpcd->Instance->GOTGINT;
          printf( "__PCD_GINTSTS_OTGINT__: 0x%04X\r\n", RegVal );//USBD_UsrLog( "__PCD_GINTSTS_OTGINT__: 0x%04X\r\n", RegVal );

          if ((RegVal & USB_OTG_GOTGINT_SEDET) == USB_OTG_GOTGINT_SEDET)
          {
//            USBD_UsrLog( "__GOTGINT_SEDET__\r\n" );
            HAL_PCD_DisconnectCallback(hpcd);
          }
          hpcd->Instance->GOTGINT |= RegVal;
        }
    }
}

/**
  * @brief  Handles PCD Wakeup interrupt request.
  * @param  hpcd PCD handle
  * @retval HAL status
  */
void HAL_PCD_WKUP_IRQHandler(PCD_HandleTypeDef *hpcd)
{
    /* Clear EXTI pending Bit */
//    __HAL_USB_OTG_FS_WAKEUP_EXTI_CLEAR_FLAG();
}

/**
  * @brief  Data OUT stage callback.
  * @param  hpcd PCD handle
  * @param  epnum endpoint number
  * @retval None
  */
__weak void HAL_PCD_DataOutStageCallback(PCD_HandleTypeDef *hpcd, uint8_t epnum)
{
    /* Prevent unused argument(s) compilation warning */
    UNUSED(hpcd);
    UNUSED(epnum);
//    USBD_LL_DataOutStage((USBD_HandleTypeDef*)hpcd->pData, epnum, hpcd->OUT_ep[epnum].xfer_buff);
    /* NOTE : This function should not be modified, when the callback is needed,
              the HAL_PCD_DataOutStageCallback could be implemented in the user file
     */
}


/**
  * @brief  Setup stage callback
  * @param  hpcd PCD handle
  * @retval None
  */


/**
  * @brief  USB Start Of Frame callback.
  * @param  hpcd PCD handle
  * @retval None
  */
__weak void HAL_PCD_SOFCallback(PCD_HandleTypeDef *hpcd)
{
    /* Prevent unused argument(s) compilation warning */
    UNUSED(hpcd);

    /* NOTE : This function should not be modified, when the callback is needed,
              the HAL_PCD_SOFCallback could be implemented in the user file
     */
}



/**
  * @brief  Suspend event callback.
  * @param  hpcd PCD handle
  * @retval None
  */
__weak void HAL_PCD_SuspendCallback(PCD_HandleTypeDef *hpcd)
{
    /* Prevent unused argument(s) compilation warning */
    UNUSED(hpcd);

    /* NOTE : This function should not be modified, when the callback is needed,
              the HAL_PCD_SuspendCallback could be implemented in the user file
     */
}

/**
  * @brief  Resume event callback.
  * @param  hpcd PCD handle
  * @retval None
  */


/**
  * @brief  Incomplete ISO OUT callback.
  * @param  hpcd PCD handle
  * @param  epnum endpoint number
  * @retval None
  */
__weak void HAL_PCD_ISOOUTIncompleteCallback(PCD_HandleTypeDef *hpcd, uint8_t epnum)
{
    /* Prevent unused argument(s) compilation warning */
    UNUSED(hpcd);
    UNUSED(epnum);

    /* NOTE : This function should not be modified, when the callback is needed,
              the HAL_PCD_ISOOUTIncompleteCallback could be implemented in the user file
     */
}

/**
  * @brief  Incomplete ISO IN callback.
  * @param  hpcd PCD handle
  * @param  epnum endpoint number
  * @retval None
  */
__weak void HAL_PCD_ISOINIncompleteCallback(PCD_HandleTypeDef *hpcd, uint8_t epnum)
{
    /* Prevent unused argument(s) compilation warning */
    UNUSED(hpcd);
    UNUSED(epnum);

    /* NOTE : This function should not be modified, when the callback is needed,
              the HAL_PCD_ISOINIncompleteCallback could be implemented in the user file
     */
}

/**
  * @brief  Connection event callback.
  * @param  hpcd PCD handle
  * @retval None
  */
__weak void HAL_PCD_ConnectCallback(PCD_HandleTypeDef *hpcd)
{
    /* Prevent unused argument(s) compilation warning */
    UNUSED(hpcd);

    /* NOTE : This function should not be modified, when the callback is needed,
              the HAL_PCD_ConnectCallback could be implemented in the user file
     */
}

/**
  * @brief  Disconnection event callback.
  * @param  hpcd PCD handle
  * @retval None
  */
__weak void HAL_PCD_DisconnectCallback(PCD_HandleTypeDef *hpcd)
{
    /* Prevent unused argument(s) compilation warning */
    UNUSED(hpcd);

    /* NOTE : This function should not be modified, when the callback is needed,
              the HAL_PCD_DisconnectCallback could be implemented in the user file
     */
}

/**
  * @}
  */

/** @defgroup PCD_Exported_Functions_Group3 Peripheral Control functions
  *  @brief   management functions
  *
@verbatim
 ===============================================================================
                      ##### Peripheral Control functions #####
 ===============================================================================
    [..]
    This subsection provides a set of functions allowing to control the PCD data
    transfers.

@endverbatim
  * @{
  */

/**
  * @brief  Connect the USB device
  * @param  hpcd PCD handle
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_PCD_DevConnect(PCD_HandleTypeDef *hpcd)
{
//    USB_OTG_GlobalTypeDef *USBx = hpcd->Instance;

    __HAL_LOCK(hpcd);

    if ((hpcd->Init.battery_charging_enable == 1U) &&
            (hpcd->Init.phy_itface != USB_OTG_ULPI_PHY))
    {
        /* Enable USB Transceiver */
//        USBx->GCCFG |= USB_OTG_GCCFG_PWRDWN;
    }

    (void)USB_DevConnect(hpcd->Instance);
    __HAL_UNLOCK(hpcd);

    return HAL_OK;
}

/**
  * @brief  Disconnect the USB device.
  * @param  hpcd PCD handle
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_PCD_DevDisconnect(PCD_HandleTypeDef *hpcd)
{
//    USB_OTG_GlobalTypeDef *USBx = hpcd->Instance;

    __HAL_LOCK(hpcd);
    (void)USB_DevDisconnect(hpcd->Instance);

    __HAL_UNLOCK(hpcd);

    return HAL_OK;
}

/**
  * @brief  Set the USB Device address.
  * @param  hpcd PCD handle
  * @param  address new device address
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_PCD_SetAddress(PCD_HandleTypeDef *hpcd, uint8_t address)
{
    __HAL_LOCK(hpcd);
    hpcd->USB_Address = address;
    (void)USB_SetDevAddress(hpcd->Instance, address);
    __HAL_UNLOCK(hpcd);

    return HAL_OK;
}

/**
  * @brief  Open and configure an endpoint.
  * @param  hpcd PCD handle
  * @param  ep_addr endpoint address
  * @param  ep_mps endpoint max packet size
  * @param  ep_type endpoint type
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_PCD_EP_Open(PCD_HandleTypeDef *hpcd, uint8_t ep_addr,
                                  uint16_t ep_mps, uint8_t ep_type)
{
    HAL_StatusTypeDef  ret = HAL_OK;
    PCD_EPTypeDef *ep;

    if ((ep_addr & 0x80U) == 0x80U)
    {
        ep = &hpcd->IN_ep[ep_addr & EP_ADDR_MSK];
        ep->is_in = 1U;
    }
    else
    {
        ep = &hpcd->OUT_ep[ep_addr & EP_ADDR_MSK];
        ep->is_in = 0U;
    }

    ep->num = ep_addr & EP_ADDR_MSK;
    ep->maxpacket = ep_mps;
    ep->type = ep_type;

    if (ep->is_in != 0U)
    {
        /* Assign a Tx FIFO */
        ep->tx_fifo_num = ep->num;
    }

    /* Set initial data PID. */
    if (ep_type == EP_TYPE_BULK)
    {
        ep->data_pid_start = 0U;
    }

    __HAL_LOCK(hpcd);
    (void)USB_ActivateEndpoint(hpcd->Instance, ep);
    __HAL_UNLOCK(hpcd);

    return ret;
}

/**
  * @brief  Deactivate an endpoint.
  * @param  hpcd PCD handle
  * @param  ep_addr endpoint address
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_PCD_EP_Close(PCD_HandleTypeDef *hpcd, uint8_t ep_addr)
{
    PCD_EPTypeDef *ep;

    if ((ep_addr & 0x80U) == 0x80U)
    {
        ep = &hpcd->IN_ep[ep_addr & EP_ADDR_MSK];
        ep->is_in = 1U;
    }
    else
    {
        ep = &hpcd->OUT_ep[ep_addr & EP_ADDR_MSK];
        ep->is_in = 0U;
    }

    ep->num   = ep_addr & EP_ADDR_MSK;

    __HAL_LOCK(hpcd);
    (void)USB_DeactivateEndpoint(hpcd->Instance, ep);
    __HAL_UNLOCK(hpcd);
    return HAL_OK;
}

/**
  * @brief  Receive an amount of data.
  * @param  hpcd PCD handle
  * @param  ep_addr endpoint address
  * @param  pBuf pointer to the reception buffer
  * @param  len amount of data to be received
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_PCD_EP_Receive(PCD_HandleTypeDef *hpcd, uint8_t ep_addr, uint8_t *pBuf, uint32_t len)
{
    PCD_EPTypeDef *ep;

    ep = &hpcd->OUT_ep[ep_addr & EP_ADDR_MSK];

    /*setup and start the Xfer */
    ep->xfer_buff = pBuf;
    ep->xfer_len = len;
    ep->xfer_count = 0U;
    ep->is_in = 0U;
    ep->num = ep_addr & EP_ADDR_MSK;

    if (hpcd->Init.dma_enable == 1U)
    {
        ep->dma_addr = (uint32_t)pBuf;
    }

    if ((ep_addr & EP_ADDR_MSK) == 0U)
    {
        (void)USB_EP0StartXfer(hpcd->Instance, ep, (uint8_t)hpcd->Init.dma_enable);
    }
    else
    {
        (void)USB_EPStartXfer(hpcd->Instance, ep, (uint8_t)hpcd->Init.dma_enable);
    }

    return HAL_OK;
}

/**
  * @brief  Get Received Data Size
  * @param  hpcd PCD handle
  * @param  ep_addr endpoint address
  * @retval Data Size
  */
uint32_t HAL_PCD_EP_GetRxCount(PCD_HandleTypeDef *hpcd, uint8_t ep_addr)
{
    return hpcd->OUT_ep[ep_addr & EP_ADDR_MSK].xfer_count;
}

/**
  * @brief  Send an amount of data
  * @param  hpcd PCD handle
  * @param  ep_addr endpoint address
  * @param  pBuf pointer to the transmission buffer
  * @param  len amount of data to be sent
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_PCD_EP_Transmit(PCD_HandleTypeDef *hpcd, uint8_t ep_addr, uint8_t *pBuf, uint32_t len)
{
    PCD_EPTypeDef *ep;

    ep = &hpcd->IN_ep[ep_addr & EP_ADDR_MSK];

    /*setup and start the Xfer */
    ep->xfer_buff = pBuf;
    ep->xfer_len = len;
    ep->xfer_count = 0U;
    ep->is_in = 1U;
    ep->num = ep_addr & EP_ADDR_MSK;
    epnum_change |= (1<<ep->num);

    if (hpcd->Init.dma_enable == 1U)
    {
        ep->dma_addr = (uint32_t)pBuf;
    }

    if ((ep_addr & EP_ADDR_MSK) == 0U)
    {
        (void)USB_EP0StartXfer(hpcd->Instance, ep, (uint8_t)hpcd->Init.dma_enable);
    }
    else
    {
        (void)USB_EPStartXfer(hpcd->Instance, ep, (uint8_t)hpcd->Init.dma_enable);
    }

    return HAL_OK;
}

/**
  * @brief  Set a STALL condition over an endpoint
  * @param  hpcd PCD handle
  * @param  ep_addr endpoint address
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_PCD_EP_SetStall(PCD_HandleTypeDef *hpcd, uint8_t ep_addr)
{
    PCD_EPTypeDef *ep;

    if (((uint32_t)ep_addr & EP_ADDR_MSK) > hpcd->Init.dev_endpoints)
    {
        return HAL_ERROR;
    }

    if ((0x80U & ep_addr) == 0x80U)
    {
        ep = &hpcd->IN_ep[ep_addr & EP_ADDR_MSK];
        ep->is_in = 1U;
    }
    else
    {
        ep = &hpcd->OUT_ep[ep_addr];
        ep->is_in = 0U;
    }

    ep->is_stall = 1U;
    ep->num = ep_addr & EP_ADDR_MSK;

    __HAL_LOCK(hpcd);

    (void)USB_EPSetStall(hpcd->Instance, ep);

    if ((ep_addr & EP_ADDR_MSK) == 0U)
    {
        (void)USB_EP0_OutStart(hpcd->Instance, (uint8_t)hpcd->Init.dma_enable, (uint8_t *)hpcd->Setup);
    }

    __HAL_UNLOCK(hpcd);

    return HAL_OK;
}

/**
  * @brief  Clear a STALL condition over in an endpoint
  * @param  hpcd PCD handle
  * @param  ep_addr endpoint address
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_PCD_EP_ClrStall(PCD_HandleTypeDef *hpcd, uint8_t ep_addr)
{
    PCD_EPTypeDef *ep;

    if (((uint32_t)ep_addr & 0x0FU) > hpcd->Init.dev_endpoints)
    {
        return HAL_ERROR;
    }

    if ((0x80U & ep_addr) == 0x80U)
    {
        ep = &hpcd->IN_ep[ep_addr & EP_ADDR_MSK];
        ep->is_in = 1U;
    }
    else
    {
        ep = &hpcd->OUT_ep[ep_addr & EP_ADDR_MSK];
        ep->is_in = 0U;
    }

    ep->is_stall = 0U;
    ep->num = ep_addr & EP_ADDR_MSK;

    __HAL_LOCK(hpcd);
    (void)USB_EPClearStall(hpcd->Instance, ep);
    __HAL_UNLOCK(hpcd);

    return HAL_OK;
}

/**
   * @brief  Abort an USB EP transaction.
   * @param  hpcd PCD handle
   * @param  ep_addr endpoint address
   * @retval HAL status
   */
HAL_StatusTypeDef HAL_PCD_EP_Abort(PCD_HandleTypeDef *hpcd, uint8_t ep_addr)
{
  HAL_StatusTypeDef ret;
  PCD_EPTypeDef *ep;

  if ((0x80U & ep_addr) == 0x80U)
  {
    ep = &hpcd->IN_ep[ep_addr & EP_ADDR_MSK];
  }
  else
  {
    ep = &hpcd->OUT_ep[ep_addr & EP_ADDR_MSK];
  }

  /* Stop Xfer */
  ret = USB_EPStopXfer(hpcd->Instance, ep);

  return ret;
}

/**
  * @brief  Flush an endpoint
  * @param  hpcd PCD handle
  * @param  ep_addr endpoint address
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_PCD_EP_Flush(PCD_HandleTypeDef *hpcd, uint8_t ep_addr)
{
    __HAL_LOCK(hpcd);

    if ((ep_addr & 0x80U) == 0x80U)
    {
        (void)USB_FlushTxFifo(hpcd->Instance, (uint32_t)ep_addr & EP_ADDR_MSK);
    }
    else
    {
        (void)USB_FlushRxFifo(hpcd->Instance);
    }

    __HAL_UNLOCK(hpcd);

    return HAL_OK;
}

/**
  * @brief  Activate remote wakeup signalling
  * @param  hpcd PCD handle
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_PCD_ActivateRemoteWakeup(PCD_HandleTypeDef *hpcd)
{
    return (USB_ActivateRemoteWakeup(hpcd->Instance));
}

/**
  * @brief  De-activate remote wakeup signalling.
  * @param  hpcd PCD handle
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_PCD_DeActivateRemoteWakeup(PCD_HandleTypeDef *hpcd)
{
    return (USB_DeActivateRemoteWakeup(hpcd->Instance));
}

/**
  * @}
  */

/** @defgroup PCD_Exported_Functions_Group4 Peripheral State functions
  *  @brief   Peripheral State functions
  *
@verbatim
 ===============================================================================
                      ##### Peripheral State functions #####
 ===============================================================================
    [..]
    This subsection permits to get in run-time the status of the peripheral
    and the data flow.

@endverbatim
  * @{
  */

/**
  * @brief  Return the PCD handle state.
  * @param  hpcd PCD handle
  * @retval HAL state
  */
PCD_StateTypeDef HAL_PCD_GetState(PCD_HandleTypeDef *hpcd)
{
    return hpcd->State;
}

/**
  * @}
  */

/**
  * @}
  */

/* Private functions ---------------------------------------------------------*/
/** @addtogroup PCD_Private_Functions
  * @{
  */

static uint32_t Get_EP_Of_Last_In_Token(PCD_HandleTypeDef *hpcd)
{
    USB_OTG_GlobalTypeDef *USBx = hpcd->Instance;
    uint32_t USBx_BASE = (uint32_t)USBx;

    USB_OTG_HWCFG2_TypeDef hwcfg2;
    hwcfg2.d32 = USBx->GHWCFG2;
    const uint32_t TOKEN_Q_DEPTH = hwcfg2.b.dev_token_q_depth;
//    DEBUG("dev_token_q_depth = %d\n", TOKEN_Q_DEPTH);
    const int DTKNQ_REG_CNT = (TOKEN_Q_DEPTH + 7) / 8;
    USB_OTG_DTKNQ1_TypeDef dtknqr1;
    uint32_t in_tkn_epnums[4];
	int ndx = 0;
	int i = 0;
    
    volatile uint32_t *addr = &USBx_DEVICE->DTKNQR1;
    int epnum = 0;

    for(i = 0; i < DTKNQ_REG_CNT; i++) {
        in_tkn_epnums[0] = USBx_DEVICE->DTKNQR1;
//        DEBUG("DTKNQR%d = 0x%08x, addr = 0x%08x\n", i + 1, in_tkn_epnums[i], addr);
        if(addr == &USBx_DEVICE->DVBUSDIS) {
            addr = &USBx_DEVICE->DTKNQR3;
        } else {
            ++addr;
        }
    }

    dtknqr1.d32 = in_tkn_epnums[0];

    in_tkn_epnums[0] = dtknqr1.b.epnums0_5;
    ndx = dtknqr1.b.intknwptr - 1;
//    DEBUG("ndx %d\n", ndx);

    if(ndx == -1) {
        int cnt = TOKEN_Q_DEPTH;
		if (TOKEN_Q_DEPTH <= 6) {
			cnt = TOKEN_Q_DEPTH - 1;
		} else if (TOKEN_Q_DEPTH <= 14) {
			cnt = TOKEN_Q_DEPTH - 7;
		} else if (TOKEN_Q_DEPTH <= 22) {
			cnt = TOKEN_Q_DEPTH - 15;
		} else {
			cnt = TOKEN_Q_DEPTH - 23;
        }
        epnum = (in_tkn_epnums[DTKNQ_REG_CNT - 1] >> (cnt * 4)) & 0xF;
    } else {
        if (ndx <= 5) {
			epnum = (in_tkn_epnums[0] >> (ndx * 4)) & 0xF;
		} else if (ndx <= 13) {
			ndx -= 6;
			epnum = (in_tkn_epnums[1] >> (ndx * 4)) & 0xF;
		} else if (ndx <= 21) {
			ndx -= 14;
			epnum = (in_tkn_epnums[2] >> (ndx * 4)) & 0xF;
		} else if (ndx <= 29) {
			ndx -= 22;
			epnum = (in_tkn_epnums[3] >> (ndx * 4)) & 0xF;
		}
    }
//    DEBUG("epnum %d\n", epnum);

    return epnum;
}

/**
 * This interrupt occurs when the non-periodic Tx FIFO is half-empty.
 * The active request is checked for the next packet to be loaded into
 * the non-periodic Tx FIFO.
 */
static uint32_t PCD_NpTxFifoEmpty(PCD_HandleTypeDef *hpcd)
//static uint32_t PCD_NpTxFifoEmpty(PCD_HandleTypeDef *hpcd, uint32_t epnum)
{
    USB_OTG_GlobalTypeDef *USBx = hpcd->Instance;
    USB_OTG_EPTypeDef *ep;
    uint32_t len;
    uint32_t len32b;

    uint32_t epnum = Get_EP_Of_Last_In_Token(hpcd);
//    DEBUG("0_epnum %d\n", epnum);
    ep = &hpcd->IN_ep[epnum];
    len = ep->xfer_len - ep->xfer_count;
    
    if(len == 0) {
        return HAL_OK;
    }
    
    if (len > ep->maxpacket) {
        len = ep->maxpacket;
    }
    len32b = (len + 3U) / 4U;
    
    while ( (((USBx->GNPTXSTS & USB_OTG_GNPTXSTS_NPTQXSAV) >> USB_OTG_GNPTXSTS_NPTQXSAV_Pos) > 0) && 
            ((USBx->GNPTXSTS & USB_OTG_GNPTXSTS_NPTXFSAV) >= len32b) && 
            (ep->xfer_count < ep->xfer_len) )
    {
       /* Write the FIFO */
        (void)USB_WritePacket(USBx, ep->xfer_buff, (uint8_t)epnum, (uint16_t)len,
                              (uint8_t)hpcd->Init.dma_enable);

        epnum_change &= ~(1<<epnum);
        if(epnum_change == 0) 
        {
            USBx->GINTMSK &= ~((uint32_t)0x1UL << 5);
        }

        ep->xfer_buff  += len;
        ep->xfer_count += len;

        len = ep->xfer_len - ep->xfer_count;

        if (len > ep->maxpacket) {
            len = ep->maxpacket;
        }

        len32b = (len + 3) / 4;
    }

    return HAL_OK;
}

#if 0
/**
  * @brief  Check FIFO for the next packet to be loaded.
  * @param  hpcd PCD handle
  * @param  epnum endpoint number
  * @retval HAL status
  */
static HAL_StatusTypeDef PCD_WriteEmptyTxFifo(PCD_HandleTypeDef *hpcd, uint32_t epnum)
{
    USB_OTG_GlobalTypeDef *USBx = hpcd->Instance;
    USB_OTG_EPTypeDef *ep;
    uint32_t len;
    uint32_t len32b;

    ep = &hpcd->IN_ep[epnum];

    if (ep->xfer_count > ep->xfer_len)
    {
        return HAL_ERROR;
    }

    len = ep->xfer_len - ep->xfer_count;

    if (len > ep->maxpacket)
    {
        len = ep->maxpacket;
    }

    len32b = (len + 3U) / 4U;

    while (/*((USBx_INEP(epnum)->DTXFSTS & USB_OTG_DTXFSTS_INEPTFSAV) >= len32b) &&*/
        ((USBx->GNPTXSTS & USB_OTG_DTXFSTS_INEPTFSAV) >= len32b) &&
        (ep->xfer_count < ep->xfer_len) && (ep->xfer_len != 0U))
    {
        /* Write the FIFO */
        len = ep->xfer_len - ep->xfer_count;

        if (len > ep->maxpacket)
        {
            len = ep->maxpacket;
        }

        len32b = (len + 3U) / 4U;

        (void)USB_WritePacket(USBx, ep->xfer_buff, (uint8_t)epnum, (uint16_t)len,
                              (uint8_t)hpcd->Init.dma_enable);

        ep->xfer_buff  += len;
        ep->xfer_count += len;
    }

    return HAL_OK;
}
#endif

/**
  * @brief  process EP OUT transfer complete interrupt.
  * @param  hpcd PCD handle
  * @param  epnum endpoint number
  * @retval HAL status
  */
static HAL_StatusTypeDef PCD_EP_OutXfrComplete_int(PCD_HandleTypeDef *hpcd, uint32_t epnum)
{
    USB_OTG_GlobalTypeDef *USBx = hpcd->Instance;
    uint32_t USBx_BASE = (uint32_t)USBx;
//    uint32_t gSNPSiD = *(__IO uint32_t *)(&USBx->CID + 0x1U);
    uint32_t DoepintReg = USBx_OUTEP(epnum)->DOEPINT;

    {
//        if (gSNPSiD == USB_OTG_CORE_ID_310A)
//        {
//            /* StupPktRcvd = 1 this is a setup packet */
//            if ((DoepintReg & USB_OTG_DOEPINT_STPKTRX) == USB_OTG_DOEPINT_STPKTRX)
//            {
//                CLEAR_OUT_EP_INTR(epnum, USB_OTG_DOEPINT_STPKTRX);
//            }
//            else
//            {
//                if ((DoepintReg & USB_OTG_DOEPINT_OTEPSPR) == USB_OTG_DOEPINT_OTEPSPR)
//                {
//                    CLEAR_OUT_EP_INTR(epnum, USB_OTG_DOEPINT_OTEPSPR);
//                }
//
//                HAL_PCD_DataOutStageCallback(hpcd, (uint8_t)epnum);
//            }
//        }
//        else
        {
            if ((epnum == 0U) && (hpcd->OUT_ep[epnum].xfer_len == 0U))
            {
                /* this is ZLP, so prepare EP0 for next setup */
                (void)USB_EP0_OutStart(hpcd->Instance, 0U, (uint8_t *)hpcd->Setup);
            }

            HAL_PCD_DataOutStageCallback(hpcd, (uint8_t)epnum);
        }
    }

    return HAL_OK;
}

/**
  * @brief  process EP OUT setup packet received interrupt.
  * @param  hpcd PCD handle
  * @param  epnum endpoint number
  * @retval HAL status
  */
static HAL_StatusTypeDef PCD_EP_OutSetupPacket_int(PCD_HandleTypeDef *hpcd, uint32_t epnum)
{
    USB_OTG_GlobalTypeDef *USBx = hpcd->Instance;
    uint32_t USBx_BASE = (uint32_t)USBx;
//    uint32_t gSNPSiD = *(__IO uint32_t *)(&USBx->CID + 0x1U);
    uint32_t DoepintReg = USBx_OUTEP(epnum)->DOEPINT;

    //info_printf("sid:%08x,Doep:%08x\n",gSNPSiD,DoepintReg);
//    if ((gSNPSiD > USB_OTG_CORE_ID_300A) &&
    if(((DoepintReg & USB_OTG_DOEPINT_STPKTRX) == USB_OTG_DOEPINT_STPKTRX))
    {
        CLEAR_OUT_EP_INTR(epnum, USB_OTG_DOEPINT_STPKTRX);
    }

    /* Inform the upper layer that a setup packet is available */
    HAL_PCD_SetupStageCallback(hpcd);

//    if ((gSNPSiD > USB_OTG_CORE_ID_300A) && (hpcd->Init.dma_enable == 1U))
//    {
//        (void)USB_EP0_OutStart(hpcd->Instance, 1U, (uint8_t *)hpcd->Setup);
//    }

    return HAL_OK;
}

/**
  * @brief  Set Tx FIFO
  * @param  hpcd PCD handle
  * @param  fifo The number of Tx fifo
  * @param  size Fifo size
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_PCDEx_SetTxFiFo(PCD_HandleTypeDef *hpcd, uint8_t fifo, uint16_t size)
{
    uint8_t i;
    uint32_t Tx_Offset;

    /*  TXn min size = 16 words. (n  : Transmit FIFO index)
        When a TxFIFO is not used, the Configuration should be as follows:
            case 1 :  n > m    and Txn is not used    (n,m  : Transmit FIFO indexes)
           --> Txm can use the space allocated for Txn.
           case2  :  n < m    and Txn is not used    (n,m  : Transmit FIFO indexes)
           --> Txn should be configured with the minimum space of 16 words
       The FIFO is used optimally when used TxFIFOs are allocated in the top
           of the FIFO.Ex: use EP1 and EP2 as IN instead of EP1 and EP3 as IN ones.
       When DMA is used 3n * FIFO locations should be reserved for internal DMA registers */

    Tx_Offset = hpcd->Instance->GRXFSIZ;

    if (fifo == 0U)
    {
        hpcd->Instance->GNPTXFSIZ = ((uint32_t)size << 16) | Tx_Offset;
    }
    else
    {
        Tx_Offset += (hpcd->Instance->GNPTXFSIZ) >> 16;

        for (i = 0U; i < (fifo - 1U); i++)
        {
            Tx_Offset += 0x10; // (hpcd->Instance->DPTXFSIZ[i] >> 16); DPTXFSIZ unchangeable
        }
        /* Multiply Tx_Size by 2 to get higher performance */
        hpcd->Instance->DPTXFSIZ[fifo - 1U] = ((uint32_t)size << 16) | Tx_Offset;
    }

    return HAL_OK;
}


HAL_StatusTypeDef HAL_PCDEx_SetRxFiFo(PCD_HandleTypeDef *hpcd, uint16_t size)
{
    hpcd->Instance->GRXFSIZ = size;

    return HAL_OK;
}

/**
  * @}
  */

#endif /* defined (USB_OTG_FS) */
#endif /* HAL_PCD_MODULE_ENABLED */


