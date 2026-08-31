#ifndef _xl_REG_UART_H_
#define _xl_REG_UART_H_

#include <stdint.h>
#include "xl_reg_offset.h"

#define xl_REG_UART_BASE_ADDR 0x40010000

#define xl_REG_UART_DECODING_MASK 0x000000FF

/**
 * @brief UART_RBR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:00                  RBR   0x0
 * </pre>
 */
#define UART_RBR_REG(i)    (* ((volatile uint32_t *)(0x40010000 + uart_offset[i])) )
#define UART_RBR_ADDR(i)   (0x40010000 + uart_offset[i])
#define UART_RBR_OFFSET 0x00000000

__INLINE uint32_t uart_rbr_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return UART_RBR_REG(reg_idx);
}

// field definitions
#define RBR_MASK   0x000000FF
#define RBR_LSB    0
#define RBR_WIDTH  0x00000008

#define RBR_RST    0x0

__INLINE uint8_t uart_rbr__rbr__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_RBR_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x000000FF) == 0);
    return (localVal >> 0);
}

/**
 * @brief UART_THR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:00                  THR   0x0
 * </pre>
 */
#define UART_THR_REG(i)    (* ((volatile uint32_t *)(0x40010000 + uart_offset[i])) )
#define UART_THR_ADDR(i)   (0x40010000 + uart_offset[i])
#define UART_THR_OFFSET 0x00000000

__INLINE void uart_thr_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    UART_THR_REG(reg_idx) = value;
}

// field definitions
#define THR_MASK   0x000000FF
#define THR_LSB    0
#define THR_WIDTH  0x00000008

#define THR_RST    0x0

__INLINE void uart_thr__thr__setf(uint32_t reg_idx, uint8_t thr)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((thr << 0) & ~0x000000FF) == 0);
    UART_THR_REG(reg_idx) = thr << 0;
}

/**
 * @brief UART_DLL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:00                  DLL   0x0
 * </pre>
 */
#define UART_DLL_REG(i)    (* ((volatile uint32_t *)(0x40010000 + uart_offset[i])) )
#define UART_DLL_ADDR(i)   (0x40010000 + uart_offset[i])
#define UART_DLL_OFFSET 0x00000000

__INLINE uint32_t uart_dll_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return UART_DLL_REG(reg_idx);
}

__INLINE void uart_dll_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    UART_DLL_REG(reg_idx) = value;
}

// field definitions
#define DLL_MASK   0x000000FF
#define DLL_LSB    0
#define DLL_WIDTH  0x00000008

#define DLL_RST    0x0

__INLINE uint8_t uart_dll__dll__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_DLL_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x000000FF) == 0);
    return (localVal >> 0);
}

__INLINE void uart_dll__dll__setf(uint32_t reg_idx, uint8_t dll)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((dll << 0) & ~0x000000FF) == 0);
    UART_DLL_REG(reg_idx) = dll << 0;
}

/**
 * @brief UART_IER register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     07                PTIME   0
 *     03                 EMSI   0
 *     02                 ETSI   0
 *     01                ETHEI   0
 *     00                ERDAI   0
 * </pre>
 */
#define UART_IER_REG(i)    (* ((volatile uint32_t *)(0x40010004 + uart_offset[i])) )
#define UART_IER_ADDR(i)   (0x40010004 + uart_offset[i])
#define UART_IER_OFFSET 0x00000004

__INLINE uint32_t uart_ier_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return UART_IER_REG(reg_idx);
}

__INLINE void uart_ier_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    UART_IER_REG(reg_idx) = value;
}

// field definitions
#define PTIME_BIT    0x00000080
#define PTIME_POS    7
#define EMSI_BIT     0x00000008
#define EMSI_POS     3
#define ETSI_BIT     0x00000004
#define ETSI_POS     2
#define ETHEI_BIT    0x00000002
#define ETHEI_POS    1
#define ERDAI_BIT    0x00000001
#define ERDAI_POS    0

#define PTIME_RST    0x0
#define EMSI_RST     0x0
#define ETSI_RST     0x0
#define ETHEI_RST    0x0
#define ERDAI_RST    0x0

__INLINE void uart_ier_pack(uint32_t reg_idx, uint8_t ptime, uint8_t emsi, uint8_t etsi, uint8_t ethei, uint8_t erdai)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ptime << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((emsi << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((etsi << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((ethei << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((erdai << 0) & ~0x00000001) == 0);
    UART_IER_REG(reg_idx) =  (ptime << 7) | (emsi << 3) | (etsi << 2) | (ethei << 1) | (erdai << 0);
}

__INLINE void uart_ier_unpack(uint32_t reg_idx, uint8_t* ptime, uint8_t* emsi, uint8_t* etsi, uint8_t* ethei, uint8_t* erdai)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_IER_REG(reg_idx);

    *ptime = (localVal & 0x00000080) >> 7;
    *emsi = (localVal & 0x00000008) >> 3;
    *etsi = (localVal & 0x00000004) >> 2;
    *ethei = (localVal & 0x00000002) >> 1;
    *erdai = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t uart_ier__ptime__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_IER_REG(reg_idx);
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void uart_ier__ptime__setf(uint32_t reg_idx, uint8_t ptime)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ptime << 7) & ~0x00000080) == 0);
    UART_IER_REG(reg_idx) = (UART_IER_REG(reg_idx) & ~0x00000080) | (ptime << 7);
}

__INLINE uint8_t uart_ier__emsi__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_IER_REG(reg_idx);
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void uart_ier__emsi__setf(uint32_t reg_idx, uint8_t emsi)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((emsi << 3) & ~0x00000008) == 0);
    UART_IER_REG(reg_idx) = (UART_IER_REG(reg_idx) & ~0x00000008) | (emsi << 3);
}

__INLINE uint8_t uart_ier__etsi__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_IER_REG(reg_idx);
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void uart_ier__etsi__setf(uint32_t reg_idx, uint8_t etsi)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((etsi << 2) & ~0x00000004) == 0);
    UART_IER_REG(reg_idx) = (UART_IER_REG(reg_idx) & ~0x00000004) | (etsi << 2);
}

__INLINE uint8_t uart_ier__ethei__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_IER_REG(reg_idx);
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void uart_ier__ethei__setf(uint32_t reg_idx, uint8_t ethei)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ethei << 1) & ~0x00000002) == 0);
    UART_IER_REG(reg_idx) = (UART_IER_REG(reg_idx) & ~0x00000002) | (ethei << 1);
}

__INLINE uint8_t uart_ier__erdai__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_IER_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void uart_ier__erdai__setf(uint32_t reg_idx, uint8_t erdai)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((erdai << 0) & ~0x00000001) == 0);
    UART_IER_REG(reg_idx) = (UART_IER_REG(reg_idx) & ~0x00000001) | (erdai << 0);
}

/**
 * @brief UART_DLH register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:00                  DLH   0x0
 * </pre>
 */
#define UART_DLH_REG(i)    (* ((volatile uint32_t *)(0x40010004 + uart_offset[i])) )
#define UART_DLH_ADDR(i)   (0x40010004 + uart_offset[i])
#define UART_DLH_OFFSET 0x00000004

__INLINE uint32_t uart_dlh_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return UART_DLH_REG(reg_idx);
}

__INLINE void uart_dlh_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    UART_DLH_REG(reg_idx) = value;
}

// field definitions
#define DLH_MASK   0x000000FF
#define DLH_LSB    0
#define DLH_WIDTH  0x00000008

#define DLH_RST    0x0

__INLINE uint8_t uart_dlh__dlh__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_DLH_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x000000FF) == 0);
    return (localVal >> 0);
}

__INLINE void uart_dlh__dlh__setf(uint32_t reg_idx, uint8_t dlh)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((dlh << 0) & ~0x000000FF) == 0);
    UART_DLH_REG(reg_idx) = dlh << 0;
}

/**
 * @brief UART_IIR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:06                   FS   0x0
 *  03:00                  IID   0x0
 * </pre>
 */
#define UART_IIR_REG(i)    (* ((volatile uint32_t *)(0x40010008 + uart_offset[i])) )
#define UART_IIR_ADDR(i)   (0x40010008 + uart_offset[i])
#define UART_IIR_OFFSET 0x00000008

__INLINE uint32_t uart_iir_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return UART_IIR_REG(reg_idx);
}

// field definitions
#define FS_MASK    0x000000C0
#define FS_LSB     6
#define FS_WIDTH   0x00000002
#define IID_MASK   0x0000000F
#define IID_LSB    0
#define IID_WIDTH  0x00000004

#define FS_RST     0x0
#define IID_RST    0x0

__INLINE void uart_iir_unpack(uint32_t reg_idx, uint8_t* fs, uint8_t* iid)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_IIR_REG(reg_idx);

    *fs = (localVal & 0x000000C0) >> 6;
    *iid = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t uart_iir__fs__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_IIR_REG(reg_idx);
    return ((localVal & 0x000000C0) >> 6);
}

__INLINE uint8_t uart_iir__iid__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_IIR_REG(reg_idx);
    return ((localVal & 0x0000000F) >> 0);
}

/**
 * @brief UART_FCR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:06         RCVR_Trigger   0x0
 *  05:04     TX_Empty_Trigger   0x0
 *     02      XMIT_FIFO_Reset   0
 *     01      RCVR_FIFO_Reset   0
 *     00          FIFO_ENABLE   0
 * </pre>
 */
#define UART_FCR_REG(i)    (* ((volatile uint32_t *)(0x40010008 + uart_offset[i])) )
#define UART_FCR_ADDR(i)   (0x40010008 + uart_offset[i])
#define UART_FCR_OFFSET 0x00000008

__INLINE void uart_fcr_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    UART_FCR_REG(reg_idx) = value;
}

// field definitions
#define RCVR__TRIGGER_MASK        0x000000C0
#define RCVR__TRIGGER_LSB         6
#define RCVR__TRIGGER_WIDTH       0x00000002
#define TX__EMPTY__TRIGGER_MASK   0x00000030
#define TX__EMPTY__TRIGGER_LSB    4
#define TX__EMPTY__TRIGGER_WIDTH  0x00000002
#define XMIT_FIFO__RESET_BIT      0x00000004
#define XMIT_FIFO__RESET_POS      2
#define RCVR_FIFO__RESET_BIT      0x00000002
#define RCVR_FIFO__RESET_POS      1
#define FIFO_ENABLE_BIT           0x00000001
#define FIFO_ENABLE_POS           0

#define RCVR__TRIGGER_RST         0x0
#define TX__EMPTY__TRIGGER_RST    0x0
#define XMIT_FIFO__RESET_RST      0x0
#define RCVR_FIFO__RESET_RST      0x0
#define FIFO_ENABLE_RST           0x0

__INLINE void uart_fcr_pack(uint32_t reg_idx, uint8_t rcvr_trigger, uint8_t tx_empty_trigger, uint8_t xmit_fifo_reset, uint8_t rcvr_fifo_reset, uint8_t fifo_enable)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((rcvr_trigger << 6) & ~0x000000C0) == 0);
    ASSERT_ERR(((tx_empty_trigger << 4) & ~0x00000030) == 0);
    ASSERT_ERR(((xmit_fifo_reset << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((rcvr_fifo_reset << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((fifo_enable << 0) & ~0x00000001) == 0);
    UART_FCR_REG(reg_idx) =  (rcvr_trigger << 6) | (tx_empty_trigger << 4) | (xmit_fifo_reset << 2) | (rcvr_fifo_reset << 1) | (fifo_enable << 0);
}

__INLINE void uart_fcr__rcvr__trigger__setf(uint32_t reg_idx, uint8_t rcvr_trigger)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((rcvr_trigger << 6) & ~0x000000C0) == 0);
    UART_FCR_REG(reg_idx) = (UART_FCR_REG(reg_idx) & ~0x000000C0) | (rcvr_trigger << 6);
}

__INLINE void uart_fcr__tx__empty__trigger__setf(uint32_t reg_idx, uint8_t tx_empty_trigger)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((tx_empty_trigger << 4) & ~0x00000030) == 0);
    UART_FCR_REG(reg_idx) = (UART_FCR_REG(reg_idx) & ~0x00000030) | (tx_empty_trigger << 4);
}

__INLINE void uart_fcr__xmit_fifo__reset__setf(uint32_t reg_idx, uint8_t xmit_fifo_reset)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((xmit_fifo_reset << 2) & ~0x00000004) == 0);
    UART_FCR_REG(reg_idx) = (UART_FCR_REG(reg_idx) & ~0x00000004) | (xmit_fifo_reset << 2);
}

__INLINE void uart_fcr__rcvr_fifo__reset__setf(uint32_t reg_idx, uint8_t rcvr_fifo_reset)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((rcvr_fifo_reset << 1) & ~0x00000002) == 0);
    UART_FCR_REG(reg_idx) = (UART_FCR_REG(reg_idx) & ~0x00000002) | (rcvr_fifo_reset << 1);
}

__INLINE void uart_fcr__fifo_enable__setf(uint32_t reg_idx, uint8_t fifo_enable)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((fifo_enable << 0) & ~0x00000001) == 0);
    UART_FCR_REG(reg_idx) = (UART_FCR_REG(reg_idx) & ~0x00000001) | (fifo_enable << 0);
}

/**
 * @brief UART_TCR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     07                 DLAB   0
 *     06                  Brk   0
 *     04                  EPS   0
 *     03                  PEN   0
 *     02                 STOP   0
 *  01:00                  CLS   0x0
 * </pre>
 */
#define UART_TCR_REG(i)    (* ((volatile uint32_t *)(0x4001000C + uart_offset[i])) )
#define UART_TCR_ADDR(i)   (0x4001000C + uart_offset[i])
#define UART_TCR_OFFSET 0x0000000C

__INLINE uint32_t uart_tcr_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return UART_TCR_REG(reg_idx);
}

__INLINE void uart_tcr_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    UART_TCR_REG(reg_idx) = value;
}

// field definitions
#define DLAB_BIT    0x00000080
#define DLAB_POS    7
#define BRK_BIT     0x00000040
#define BRK_POS     6
#define EPS_BIT     0x00000010
#define EPS_POS     4
#define PEN_BIT     0x00000008
#define PEN_POS     3
#define STOP_BIT    0x00000004
#define STOP_POS    2
#define CLS_MASK    0x00000003
#define CLS_LSB     0
#define CLS_WIDTH   0x00000002

#define DLAB_RST    0x0
#define BRK_RST     0x0
#define EPS_RST     0x0
#define PEN_RST     0x0
#define STOP_RST    0x0
#define CLS_RST     0x0

__INLINE void uart_tcr_pack(uint32_t reg_idx, uint8_t dlab, uint8_t brk, uint8_t eps, uint8_t pen, uint8_t stop, uint8_t cls)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((dlab << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((brk << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((eps << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((pen << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((stop << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((cls << 0) & ~0x00000003) == 0);
    UART_TCR_REG(reg_idx) =  (dlab << 7) | (brk << 6) | (eps << 4) | (pen << 3) | (stop << 2) | (cls << 0);
}

__INLINE void uart_tcr_unpack(uint32_t reg_idx, uint8_t* dlab, uint8_t* brk, uint8_t* eps, uint8_t* pen, uint8_t* stop, uint8_t* cls)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_TCR_REG(reg_idx);

    *dlab = (localVal & 0x00000080) >> 7;
    *brk = (localVal & 0x00000040) >> 6;
    *eps = (localVal & 0x00000010) >> 4;
    *pen = (localVal & 0x00000008) >> 3;
    *stop = (localVal & 0x00000004) >> 2;
    *cls = (localVal & 0x00000003) >> 0;
}

__INLINE uint8_t uart_tcr__dlab__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_TCR_REG(reg_idx);
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void uart_tcr__dlab__setf(uint32_t reg_idx, uint8_t dlab)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((dlab << 7) & ~0x00000080) == 0);
    UART_TCR_REG(reg_idx) = (UART_TCR_REG(reg_idx) & ~0x00000080) | (dlab << 7);
}

__INLINE uint8_t uart_tcr__brk__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_TCR_REG(reg_idx);
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void uart_tcr__brk__setf(uint32_t reg_idx, uint8_t brk)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((brk << 6) & ~0x00000040) == 0);
    UART_TCR_REG(reg_idx) = (UART_TCR_REG(reg_idx) & ~0x00000040) | (brk << 6);
}

__INLINE uint8_t uart_tcr__eps__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_TCR_REG(reg_idx);
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void uart_tcr__eps__setf(uint32_t reg_idx, uint8_t eps)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((eps << 4) & ~0x00000010) == 0);
    UART_TCR_REG(reg_idx) = (UART_TCR_REG(reg_idx) & ~0x00000010) | (eps << 4);
}

__INLINE uint8_t uart_tcr__pen__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_TCR_REG(reg_idx);
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void uart_tcr__pen__setf(uint32_t reg_idx, uint8_t pen)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((pen << 3) & ~0x00000008) == 0);
    UART_TCR_REG(reg_idx) = (UART_TCR_REG(reg_idx) & ~0x00000008) | (pen << 3);
}

__INLINE uint8_t uart_tcr__stop__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_TCR_REG(reg_idx);
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void uart_tcr__stop__setf(uint32_t reg_idx, uint8_t stop)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((stop << 2) & ~0x00000004) == 0);
    UART_TCR_REG(reg_idx) = (UART_TCR_REG(reg_idx) & ~0x00000004) | (stop << 2);
}

__INLINE uint8_t uart_tcr__cls__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_TCR_REG(reg_idx);
    return ((localVal & 0x00000003) >> 0);
}

__INLINE void uart_tcr__cls__setf(uint32_t reg_idx, uint8_t cls)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((cls << 0) & ~0x00000003) == 0);
    UART_TCR_REG(reg_idx) = (UART_TCR_REG(reg_idx) & ~0x00000003) | (cls << 0);
}

/**
 * @brief UART_MCR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     05                 AFCE   0
 *     00                  RTS   0
 * </pre>
 */
#define UART_MCR_REG(i)    (* ((volatile uint32_t *)(0x40010010 + uart_offset[i])) )
#define UART_MCR_ADDR(i)   (0x40010010 + uart_offset[i])
#define UART_MCR_OFFSET 0x00000010

__INLINE uint32_t uart_mcr_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return UART_MCR_REG(reg_idx);
}

__INLINE void uart_mcr_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    UART_MCR_REG(reg_idx) = value;
}

// field definitions
#define AFCE_BIT    0x00000020
#define AFCE_POS    5
#define RTS_BIT     0x00000001
#define RTS_POS     0

#define AFCE_RST    0x0
#define RTS_RST     0x0

__INLINE void uart_mcr_pack(uint32_t reg_idx, uint8_t afce, uint8_t rts)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((afce << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((rts << 0) & ~0x00000001) == 0);
    UART_MCR_REG(reg_idx) =  (afce << 5) | (rts << 0);
}

__INLINE void uart_mcr_unpack(uint32_t reg_idx, uint8_t* afce, uint8_t* rts)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_MCR_REG(reg_idx);

    *afce = (localVal & 0x00000020) >> 5;
    *rts = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t uart_mcr__afce__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_MCR_REG(reg_idx);
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void uart_mcr__afce__setf(uint32_t reg_idx, uint8_t afce)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((afce << 5) & ~0x00000020) == 0);
    UART_MCR_REG(reg_idx) = (UART_MCR_REG(reg_idx) & ~0x00000020) | (afce << 5);
}

__INLINE uint8_t uart_mcr__rts__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_MCR_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void uart_mcr__rts__setf(uint32_t reg_idx, uint8_t rts)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((rts << 0) & ~0x00000001) == 0);
    UART_MCR_REG(reg_idx) = (UART_MCR_REG(reg_idx) & ~0x00000001) | (rts << 0);
}

/**
 * @brief UART_TSR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     07        RX_FIFO_ERROR   0
 *     05                 THRE   0
 *     04                   BI   0
 *     03                   FE   0
 *     02                   PE   0
 *     01                   OE   0
 *     00                   DR   0
 * </pre>
 */
#define UART_TSR_REG(i)    (* ((volatile uint32_t *)(0x40010014 + uart_offset[i])) )
#define UART_TSR_ADDR(i)   (0x40010014 + uart_offset[i])
#define UART_TSR_OFFSET 0x00000014

__INLINE uint32_t uart_tsr_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return UART_TSR_REG(reg_idx);
}

// field definitions
#define RX_FIFO_ERROR_BIT    0x00000080
#define RX_FIFO_ERROR_POS    7
#define THRE_BIT             0x00000020
#define THRE_POS             5
#define BI_BIT               0x00000010
#define BI_POS               4
#define FE_BIT               0x00000008
#define FE_POS               3
#define PE_BIT               0x00000004
#define PE_POS               2
#define OE_BIT               0x00000002
#define OE_POS               1
#define DR_BIT               0x00000001
#define DR_POS               0

#define RX_FIFO_ERROR_RST    0x0
#define THRE_RST             0x0
#define BI_RST               0x0
#define FE_RST               0x0
#define PE_RST               0x0
#define OE_RST               0x0
#define DR_RST               0x0

__INLINE void uart_tsr_unpack(uint32_t reg_idx, uint8_t* rx_fifo_error, uint8_t* thre, uint8_t* bi, uint8_t* fe, uint8_t* pe, uint8_t* oe, uint8_t* dr)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_TSR_REG(reg_idx);

    *rx_fifo_error = (localVal & 0x00000080) >> 7;
    *thre = (localVal & 0x00000020) >> 5;
    *bi = (localVal & 0x00000010) >> 4;
    *fe = (localVal & 0x00000008) >> 3;
    *pe = (localVal & 0x00000004) >> 2;
    *oe = (localVal & 0x00000002) >> 1;
    *dr = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t uart_tsr__rx_fifo_error__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_TSR_REG(reg_idx);
    return ((localVal & 0x00000080) >> 7);
}

__INLINE uint8_t uart_tsr__thre__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_TSR_REG(reg_idx);
    return ((localVal & 0x00000020) >> 5);
}

__INLINE uint8_t uart_tsr__bi__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_TSR_REG(reg_idx);
    return ((localVal & 0x00000010) >> 4);
}

__INLINE uint8_t uart_tsr__fe__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_TSR_REG(reg_idx);
    return ((localVal & 0x00000008) >> 3);
}

__INLINE uint8_t uart_tsr__pe__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_TSR_REG(reg_idx);
    return ((localVal & 0x00000004) >> 2);
}

__INLINE uint8_t uart_tsr__oe__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_TSR_REG(reg_idx);
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t uart_tsr__dr__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_TSR_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief UART_MSR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04                  CTS   0
 *     00                 DCTS   0
 * </pre>
 */
#define UART_MSR_REG(i)    (* ((volatile uint32_t *)(0x40010018 + uart_offset[i])) )
#define UART_MSR_ADDR(i)   (0x40010018 + uart_offset[i])
#define UART_MSR_OFFSET 0x00000018

__INLINE uint32_t uart_msr_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return UART_MSR_REG(reg_idx);
}

// field definitions
#define CTS_BIT     0x00000010
#define CTS_POS     4
#define DCTS_BIT    0x00000001
#define DCTS_POS    0

#define CTS_RST     0x0
#define DCTS_RST    0x0

__INLINE void uart_msr_unpack(uint32_t reg_idx, uint8_t* cts, uint8_t* dcts)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_MSR_REG(reg_idx);

    *cts = (localVal & 0x00000010) >> 4;
    *dcts = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t uart_msr__cts__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_MSR_REG(reg_idx);
    return ((localVal & 0x00000010) >> 4);
}

__INLINE uint8_t uart_msr__dcts__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_MSR_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief UART_USR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00                 BUSY   0
 * </pre>
 */
#define UART_USR_REG(i)    (* ((volatile uint32_t *)(0x4001007C + uart_offset[i])) )
#define UART_USR_ADDR(i)   (0x4001007C + uart_offset[i])
#define UART_USR_OFFSET 0x0000007C

__INLINE uint32_t uart_usr_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return UART_USR_REG(reg_idx);
}

// field definitions
#define BUSY_BIT    0x00000001
#define BUSY_POS    0

#define BUSY_RST    0x0

__INLINE uint8_t uart_usr__busy__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = UART_USR_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}


#endif // _xl_REG_UART_H_

