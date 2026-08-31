/*!
 * \file      xl_drv_uart_dma.h
 *
 * \brief     The header of xl_drv_uart_dma.c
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
 
#ifndef __xl_DRV_UART_DMA_H__
#define __xl_DRV_UART_DMA_H__

/*-----------------------------------------------------------------------------------
	                               INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "xl_drv_dma.h"

/*------------------------------------------------------------------------------------
	                                 Global Variables
 -------------------------------------------------------------------------------------*/
extern volatile bool uart0_tx_tfr_flag;
extern volatile bool uart1_tx_tfr_flag;

/*------------------------------------------------------------------------------------
	                                Exported Functions
 -------------------------------------------------------------------------------------*/
uint8_t xl_uart_dma_tx_config(uint8_t uart_idx, uint32_t ch_num, uint16_t blockSize, uint8_t *tx_buff);
void xl_uart_dma_send(uint8_t uart_idx, uint32_t ch_num, uint16_t rx_size, uint8_t *tx_buff);
uint8_t xl_uart_dma_rx_config(uint8_t uart_idx, uint32_t ch_num, uint16_t blockSize, uint8_t *rx_buff);
void xl_uart_dma_receive(uint8_t uart_idx, uint32_t ch_num, uint16_t rx_size, uint8_t *rx_buff);

#endif  /* __xl_DRV_UART_DMA_H__ */ 
