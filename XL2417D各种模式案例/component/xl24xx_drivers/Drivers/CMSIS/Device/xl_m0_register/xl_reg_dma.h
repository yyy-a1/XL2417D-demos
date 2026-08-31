#ifndef _xl_REG_DMA_H_
#define _xl_REG_DMA_H_

#include <stdint.h>
#include "xl_reg_offset.h"

#define xl_REG_DMA_BASE_ADDR 0x50001000

#define xl_REG_DMA_DECODING_MASK 0x000007FF

#define DMA_CHANNEL_OFFSET 0x58

/**
 * @brief DMA_SAR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00                  SAR   0x0
 * </pre>
 */
#define DMA_SAR_REG(i)    (*(volatile uint32_t *)(0x50001000 + i*DMA_CHANNEL_OFFSET))
#define DMA_SAR_ADDR(i)   (0x50001000 + i*DMA_CHANNEL_OFFSET)
#define DMA_SAR_OFFSET 0x00000000

__INLINE uint32_t dma_sar_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    return DMA_SAR_REG(reg_idx);
}

__INLINE void dma_sar_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 3);
    DMA_SAR_REG(reg_idx) = value;
}

// field definitions
#define SAR_MASK   0xFFFFFFFF
#define SAR_LSB    0
#define SAR_WIDTH  0x00000020

#define SAR_RST    0x0

__INLINE uint32_t dma_sar__sar__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_SAR_REG(reg_idx);
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void dma_sar__sar__setf(uint32_t reg_idx, uint32_t sar)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((sar << 0) & ~0xFFFFFFFF) == 0);
    DMA_SAR_REG(reg_idx) = sar << 0;
}

/**
 * @brief DMA_DAR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00                  DAR   0x0
 * </pre>
 */
#define DMA_DAR_REG(i)    (*(volatile uint32_t *)(0x50001008 + i*DMA_CHANNEL_OFFSET))
#define DMA_DAR_ADDR(i)   (0x50001008 + i*DMA_CHANNEL_OFFSET)
#define DMA_DAR_OFFSET 0x00000008

__INLINE uint32_t dma_dar_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    return DMA_DAR_REG(reg_idx);
}

__INLINE void dma_dar_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 3);
    DMA_DAR_REG(reg_idx) = value;
}

// field definitions
#define DAR_MASK   0xFFFFFFFF
#define DAR_LSB    0
#define DAR_WIDTH  0x00000020

#define DAR_RST    0x0

__INLINE uint32_t dma_dar__dar__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_DAR_REG(reg_idx);
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void dma_dar__dar__setf(uint32_t reg_idx, uint32_t dar)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((dar << 0) & ~0xFFFFFFFF) == 0);
    DMA_DAR_REG(reg_idx) = dar << 0;
}

/**
 * @brief DMA_CTL_L register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  22:20                TT_FC   0x0
 *  16:14            SRC_MSIZE   0x0
 *  13:11           DEST_MSIZE   0x0
 *  10:09                 SINC   0x0
 *  08:07                 DINC   0x0
 *  06:04         SRC_TR_WIDTH   0x0
 *  03:01         DST_TR_WIDTH   0x0
 *     00               INT_EN   0
 * </pre>
 */
#define DMA_CTL_L_REG(i)    (*(volatile uint32_t *)(0x50001018 + i*DMA_CHANNEL_OFFSET))
#define DMA_CTL_L_ADDR(i)   (0x50001018 + i*DMA_CHANNEL_OFFSET)
#define DMA_CTL_L_OFFSET 0x00000018

__INLINE uint32_t dma_ctl_l_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    return DMA_CTL_L_REG(reg_idx);
}

__INLINE void dma_ctl_l_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 3);
    DMA_CTL_L_REG(reg_idx) = value;
}

// field definitions
#define TT_FC_MASK          0x00700000
#define TT_FC_LSB           20
#define TT_FC_WIDTH         0x00000003
#define SRC_MSIZE_MASK      0x0001C000
#define SRC_MSIZE_LSB       14
#define SRC_MSIZE_WIDTH     0x00000003
#define DEST_MSIZE_MASK     0x00003800
#define DEST_MSIZE_LSB      11
#define DEST_MSIZE_WIDTH    0x00000003
#define SINC_MASK           0x00000600
#define SINC_LSB            9
#define SINC_WIDTH          0x00000002
#define DINC_MASK           0x00000180
#define DINC_LSB            7
#define DINC_WIDTH          0x00000002
#define SRC_TR_WIDTH_MASK   0x00000070
#define SRC_TR_WIDTH_LSB    4
#define SRC_TR_WIDTH_WIDTH  0x00000003
#define DST_TR_WIDTH_MASK   0x0000000E
#define DST_TR_WIDTH_LSB    1
#define DST_TR_WIDTH_WIDTH  0x00000003
#define INT_EN_BIT          0x00000001
#define INT_EN_POS          0

#define TT_FC_RST           0x0
#define SRC_MSIZE_RST       0x0
#define DEST_MSIZE_RST      0x0
#define SINC_RST            0x0
#define DINC_RST            0x0
#define SRC_TR_WIDTH_RST    0x0
#define DST_TR_WIDTH_RST    0x0
#define INT_EN_RST          0x0

__INLINE void dma_ctl_l_pack(uint32_t reg_idx, uint8_t ttfc, uint8_t srcmsize, uint8_t destmsize, uint8_t sinc, uint8_t dinc, uint8_t srctrwidth, uint8_t dsttrwidth, uint8_t inten)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((ttfc << 20) & ~0x00700000) == 0);
    ASSERT_ERR(((srcmsize << 14) & ~0x0001C000) == 0);
    ASSERT_ERR(((destmsize << 11) & ~0x00003800) == 0);
    ASSERT_ERR(((sinc << 9) & ~0x00000600) == 0);
    ASSERT_ERR(((dinc << 7) & ~0x00000180) == 0);
    ASSERT_ERR(((srctrwidth << 4) & ~0x00000070) == 0);
    ASSERT_ERR(((dsttrwidth << 1) & ~0x0000000E) == 0);
    ASSERT_ERR(((inten << 0) & ~0x00000001) == 0);
    DMA_CTL_L_REG(reg_idx) =  (ttfc << 20) | (srcmsize << 14) | (destmsize << 11) | (sinc << 9) | (dinc << 7) | (srctrwidth << 4) | (dsttrwidth << 1) | (inten << 0);
}

__INLINE void dma_ctl_l_unpack(uint32_t reg_idx, uint8_t* ttfc, uint8_t* srcmsize, uint8_t* destmsize, uint8_t* sinc, uint8_t* dinc, uint8_t* srctrwidth, uint8_t* dsttrwidth, uint8_t* inten)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CTL_L_REG(reg_idx);

    *ttfc = (localVal & 0x00700000) >> 20;
    *srcmsize = (localVal & 0x0001C000) >> 14;
    *destmsize = (localVal & 0x00003800) >> 11;
    *sinc = (localVal & 0x00000600) >> 9;
    *dinc = (localVal & 0x00000180) >> 7;
    *srctrwidth = (localVal & 0x00000070) >> 4;
    *dsttrwidth = (localVal & 0x0000000E) >> 1;
    *inten = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t dma_ctl_l__tt_fc__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CTL_L_REG(reg_idx);
    return ((localVal & 0x00700000) >> 20);
}

__INLINE void dma_ctl_l__tt_fc__setf(uint32_t reg_idx, uint8_t ttfc)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((ttfc << 20) & ~0x00700000) == 0);
    DMA_CTL_L_REG(reg_idx) = (DMA_CTL_L_REG(reg_idx) & ~0x00700000) | (ttfc << 20);
}

__INLINE uint8_t dma_ctl_l__src_msize__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CTL_L_REG(reg_idx);
    return ((localVal & 0x0001C000) >> 14);
}

__INLINE void dma_ctl_l__src_msize__setf(uint32_t reg_idx, uint8_t srcmsize)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((srcmsize << 14) & ~0x0001C000) == 0);
    DMA_CTL_L_REG(reg_idx) = (DMA_CTL_L_REG(reg_idx) & ~0x0001C000) | (srcmsize << 14);
}

__INLINE uint8_t dma_ctl_l__dest_msize__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CTL_L_REG(reg_idx);
    return ((localVal & 0x00003800) >> 11);
}

__INLINE void dma_ctl_l__dest_msize__setf(uint32_t reg_idx, uint8_t destmsize)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((destmsize << 11) & ~0x00003800) == 0);
    DMA_CTL_L_REG(reg_idx) = (DMA_CTL_L_REG(reg_idx) & ~0x00003800) | (destmsize << 11);
}

__INLINE uint8_t dma_ctl_l__sinc__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CTL_L_REG(reg_idx);
    return ((localVal & 0x00000600) >> 9);
}

__INLINE void dma_ctl_l__sinc__setf(uint32_t reg_idx, uint8_t sinc)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((sinc << 9) & ~0x00000600) == 0);
    DMA_CTL_L_REG(reg_idx) = (DMA_CTL_L_REG(reg_idx) & ~0x00000600) | (sinc << 9);
}

__INLINE uint8_t dma_ctl_l__dinc__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CTL_L_REG(reg_idx);
    return ((localVal & 0x00000180) >> 7);
}

__INLINE void dma_ctl_l__dinc__setf(uint32_t reg_idx, uint8_t dinc)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((dinc << 7) & ~0x00000180) == 0);
    DMA_CTL_L_REG(reg_idx) = (DMA_CTL_L_REG(reg_idx) & ~0x00000180) | (dinc << 7);
}

__INLINE uint8_t dma_ctl_l__src_tr_width__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CTL_L_REG(reg_idx);
    return ((localVal & 0x00000070) >> 4);
}

__INLINE void dma_ctl_l__src_tr_width__setf(uint32_t reg_idx, uint8_t srctrwidth)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((srctrwidth << 4) & ~0x00000070) == 0);
    DMA_CTL_L_REG(reg_idx) = (DMA_CTL_L_REG(reg_idx) & ~0x00000070) | (srctrwidth << 4);
}

__INLINE uint8_t dma_ctl_l__dst_tr_width__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CTL_L_REG(reg_idx);
    return ((localVal & 0x0000000E) >> 1);
}

__INLINE void dma_ctl_l__dst_tr_width__setf(uint32_t reg_idx, uint8_t dsttrwidth)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((dsttrwidth << 1) & ~0x0000000E) == 0);
    DMA_CTL_L_REG(reg_idx) = (DMA_CTL_L_REG(reg_idx) & ~0x0000000E) | (dsttrwidth << 1);
}

__INLINE uint8_t dma_ctl_l__int_en__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CTL_L_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void dma_ctl_l__int_en__setf(uint32_t reg_idx, uint8_t inten)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((inten << 0) & ~0x00000001) == 0);
    DMA_CTL_L_REG(reg_idx) = (DMA_CTL_L_REG(reg_idx) & ~0x00000001) | (inten << 0);
}

/**
 * @brief DMA_CTL_H register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  11:00             BLOCK_TS   0x0
 * </pre>
 */
#define DMA_CTL_H_REG(i)    (*(volatile uint32_t *)(0x5000101C + i*DMA_CHANNEL_OFFSET))
#define DMA_CTL_H_ADDR(i)   (0x5000101C + i*DMA_CHANNEL_OFFSET)
#define DMA_CTL_H_OFFSET 0x0000001C

__INLINE uint32_t dma_ctl_h_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    return DMA_CTL_H_REG(reg_idx);
}

__INLINE void dma_ctl_h_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 3);
    DMA_CTL_H_REG(reg_idx) = value;
}

// field definitions
#define BLOCK_TS_MASK   0x00000FFF
#define BLOCK_TS_LSB    0
#define BLOCK_TS_WIDTH  0x0000000C

#define BLOCK_TS_RST    0x0

__INLINE uint16_t dma_ctl_h__block_ts__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CTL_H_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000FFF) == 0);
    return (localVal >> 0);
}

__INLINE void dma_ctl_h__block_ts__setf(uint32_t reg_idx, uint16_t blockts)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((blockts << 0) & ~0x00000FFF) == 0);
    DMA_CTL_H_REG(reg_idx) = blockts << 0;
}

/**
 * @brief DMA_CFG_L register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     11           HS_SEL_SRC   0
 *     10           HS_SEL_DST   0
 *  07:05             CH_PRIOR   0x0
 * </pre>
 */
#define DMA_CFG_L_REG(i)    (*(volatile uint32_t *)(0x50001040 + i*DMA_CHANNEL_OFFSET))
#define DMA_CFG_L_ADDR(i)   (0x50001040 + i*DMA_CHANNEL_OFFSET)
#define DMA_CFG_L_OFFSET 0x00000040

__INLINE uint32_t dma_cfg_l_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    return DMA_CFG_L_REG(reg_idx);
}

__INLINE void dma_cfg_l_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 3);
    DMA_CFG_L_REG(reg_idx) = value;
}

// field definitions
#define HS_SEL_SRC_BIT    0x00000800
#define HS_SEL_SRC_POS    11
#define HS_SEL_DST_BIT    0x00000400
#define HS_SEL_DST_POS    10
#define CH_PRIOR_MASK     0x000000E0
#define CH_PRIOR_LSB      5
#define CH_PRIOR_WIDTH    0x00000003

#define HS_SEL_SRC_RST    0x0
#define HS_SEL_DST_RST    0x0
#define CH_PRIOR_RST      0x0

__INLINE void dma_cfg_l_pack(uint32_t reg_idx, uint8_t hsselsrc, uint8_t hsseldst, uint8_t chprior)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((hsselsrc << 11) & ~0x00000800) == 0);
    ASSERT_ERR(((hsseldst << 10) & ~0x00000400) == 0);
    ASSERT_ERR(((chprior << 5) & ~0x000000E0) == 0);
    DMA_CFG_L_REG(reg_idx) =  (hsselsrc << 11) | (hsseldst << 10) | (chprior << 5);
}

__INLINE void dma_cfg_l_unpack(uint32_t reg_idx, uint8_t* hsselsrc, uint8_t* hsseldst, uint8_t* chprior)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CFG_L_REG(reg_idx);

    *hsselsrc = (localVal & 0x00000800) >> 11;
    *hsseldst = (localVal & 0x00000400) >> 10;
    *chprior = (localVal & 0x000000E0) >> 5;
}

__INLINE uint8_t dma_cfg_l__hs_sel_src__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CFG_L_REG(reg_idx);
    return ((localVal & 0x00000800) >> 11);
}

__INLINE void dma_cfg_l__hs_sel_src__setf(uint32_t reg_idx, uint8_t hsselsrc)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((hsselsrc << 11) & ~0x00000800) == 0);
    DMA_CFG_L_REG(reg_idx) = (DMA_CFG_L_REG(reg_idx) & ~0x00000800) | (hsselsrc << 11);
}

__INLINE uint8_t dma_cfg_l__hs_sel_dst__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CFG_L_REG(reg_idx);
    return ((localVal & 0x00000400) >> 10);
}

__INLINE void dma_cfg_l__hs_sel_dst__setf(uint32_t reg_idx, uint8_t hsseldst)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((hsseldst << 10) & ~0x00000400) == 0);
    DMA_CFG_L_REG(reg_idx) = (DMA_CFG_L_REG(reg_idx) & ~0x00000400) | (hsseldst << 10);
}

__INLINE uint8_t dma_cfg_l__ch_prior__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CFG_L_REG(reg_idx);
    return ((localVal & 0x000000E0) >> 5);
}

__INLINE void dma_cfg_l__ch_prior__setf(uint32_t reg_idx, uint8_t chprior)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((chprior << 5) & ~0x000000E0) == 0);
    DMA_CFG_L_REG(reg_idx) = (DMA_CFG_L_REG(reg_idx) & ~0x000000E0) | (chprior << 5);
}

/**
 * @brief DMA_CFG_H register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  14:11             DEST_PER   0x0
 *  10:07              SRC_PER   0x0
 *     01            FIFO_MODE   0
 * </pre>
 */
#define DMA_CFG_H_REG(i)    (*(volatile uint32_t *)(0x50001044 + i*DMA_CHANNEL_OFFSET))
#define DMA_CFG_H_ADDR(i)   (0x50001044 + i*DMA_CHANNEL_OFFSET)
#define DMA_CFG_H_OFFSET 0x00000044

__INLINE uint32_t dma_cfg_h_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    return DMA_CFG_H_REG(reg_idx);
}

__INLINE void dma_cfg_h_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 3);
    DMA_CFG_H_REG(reg_idx) = value;
}

// field definitions
#define DEST_PER_MASK    0x00007800
#define DEST_PER_LSB     11
#define DEST_PER_WIDTH   0x00000004
#define SRC_PER_MASK     0x00000780
#define SRC_PER_LSB      7
#define SRC_PER_WIDTH    0x00000004
#define FIFO_MODE_BIT    0x00000002
#define FIFO_MODE_POS    1

#define DEST_PER_RST     0x0
#define SRC_PER_RST      0x0
#define FIFO_MODE_RST    0x0

__INLINE void dma_cfg_h_pack(uint32_t reg_idx, uint8_t destper, uint8_t srcper, uint8_t fifomode)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((destper << 11) & ~0x00007800) == 0);
    ASSERT_ERR(((srcper << 7) & ~0x00000780) == 0);
    ASSERT_ERR(((fifomode << 1) & ~0x00000002) == 0);
    DMA_CFG_H_REG(reg_idx) =  (destper << 11) | (srcper << 7) | (fifomode << 1);
}

__INLINE void dma_cfg_h_unpack(uint32_t reg_idx, uint8_t* destper, uint8_t* srcper, uint8_t* fifomode)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CFG_H_REG(reg_idx);

    *destper = (localVal & 0x00007800) >> 11;
    *srcper = (localVal & 0x00000780) >> 7;
    *fifomode = (localVal & 0x00000002) >> 1;
}

__INLINE uint8_t dma_cfg_h__dest_per__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CFG_H_REG(reg_idx);
    return ((localVal & 0x00007800) >> 11);
}

__INLINE void dma_cfg_h__dest_per__setf(uint32_t reg_idx, uint8_t destper)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((destper << 11) & ~0x00007800) == 0);
    DMA_CFG_H_REG(reg_idx) = (DMA_CFG_H_REG(reg_idx) & ~0x00007800) | (destper << 11);
}

__INLINE uint8_t dma_cfg_h__src_per__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CFG_H_REG(reg_idx);
    return ((localVal & 0x00000780) >> 7);
}

__INLINE void dma_cfg_h__src_per__setf(uint32_t reg_idx, uint8_t srcper)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((srcper << 7) & ~0x00000780) == 0);
    DMA_CFG_H_REG(reg_idx) = (DMA_CFG_H_REG(reg_idx) & ~0x00000780) | (srcper << 7);
}

__INLINE uint8_t dma_cfg_h__fifo_mode__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = DMA_CFG_H_REG(reg_idx);
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void dma_cfg_h__fifo_mode__setf(uint32_t reg_idx, uint8_t fifomode)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((fifomode << 1) & ~0x00000002) == 0);
    DMA_CFG_H_REG(reg_idx) = (DMA_CFG_H_REG(reg_idx) & ~0x00000002) | (fifomode << 1);
}

/**
 * @brief DMA_RAW_TFR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00                  RAW   0x0
 * </pre>
 */
#define DMA_RAW_TFR_REG    (*(volatile uint32_t *)(0x500012C0))
#define DMA_RAW_TFR_ADDR   0x500012C0
#define DMA_RAW_TFR_OFFSET 0x000002C0

__INLINE uint32_t dma_raw_tfr_get(void)
{
    return DMA_RAW_TFR_REG;
}

__INLINE void dma_raw_tfr_set(uint32_t value)
{
    DMA_RAW_TFR_REG = value;
}

// field definitions
#define DMA_RAW_MASK   0x00000003
#define DMA_RAW_LSB    0
#define DMA_RAW_WIDTH  0x00000002

#define DMA_RAW_RST    0x0

__INLINE uint8_t dma_raw_tfr__raw__getf(void)
{
    uint32_t localVal = DMA_RAW_TFR_REG;
    ASSERT_ERR((localVal & ~0x00000003) == 0);
    return (localVal >> 0);
}

__INLINE void dma_raw_tfr__raw__setf(uint8_t raw)
{
    ASSERT_ERR(((raw << 0) & ~0x00000003) == 0);
    DMA_RAW_TFR_REG = raw << 0;
}

/**
 * @brief DMA_RAW_BLOCK register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00             RawBlock   0x0
 * </pre>
 */
#define DMA_RAW_BLOCK_REG    (*(volatile uint32_t *)(0x500012C8))
#define DMA_RAW_BLOCK_ADDR   0x500012C8
#define DMA_RAW_BLOCK_OFFSET 0x000002C8

__INLINE uint32_t dma_raw_block_get(void)
{
    return DMA_RAW_BLOCK_REG;
}

__INLINE void dma_raw_block_set(uint32_t value)
{
    DMA_RAW_BLOCK_REG = value;
}

// field definitions
#define RAW_BLOCK_MASK   0x00000003
#define RAW_BLOCK_LSB    0
#define RAW_BLOCK_WIDTH  0x00000002

#define RAW_BLOCK_RST    0x0

__INLINE uint8_t dma_raw_block__raw_block__getf(void)
{
    uint32_t localVal = DMA_RAW_BLOCK_REG;
    ASSERT_ERR((localVal & ~0x00000003) == 0);
    return (localVal >> 0);
}

__INLINE void dma_raw_block__raw_block__setf(uint8_t rawblock)
{
    ASSERT_ERR(((rawblock << 0) & ~0x00000003) == 0);
    DMA_RAW_BLOCK_REG = rawblock << 0;
}

/**
 * @brief DMA_RAW_SRC_TRAN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00        RawSrcTranRAW   0x0
 * </pre>
 */
#define DMA_RAW_SRC_TRAN_REG    (*(volatile uint32_t *)(0x500012D0))
#define DMA_RAW_SRC_TRAN_ADDR   0x500012D0
#define DMA_RAW_SRC_TRAN_OFFSET 0x000002D0

__INLINE uint32_t dma_raw_src_tran_get(void)
{
    return DMA_RAW_SRC_TRAN_REG;
}

__INLINE void dma_raw_src_tran_set(uint32_t value)
{
    DMA_RAW_SRC_TRAN_REG = value;
}

// field definitions
#define RAW_SRC_TRAN_RAW_MASK   0x00000003
#define RAW_SRC_TRAN_RAW_LSB    0
#define RAW_SRC_TRAN_RAW_WIDTH  0x00000002

#define RAW_SRC_TRAN_RAW_RST    0x0

__INLINE uint8_t dma_raw_src_tran__raw_src_tran_raw__getf(void)
{
    uint32_t localVal = DMA_RAW_SRC_TRAN_REG;
    ASSERT_ERR((localVal & ~0x00000003) == 0);
    return (localVal >> 0);
}

__INLINE void dma_raw_src_tran__raw_src_tran_raw__setf(uint8_t rawsrctranraw)
{
    ASSERT_ERR(((rawsrctranraw << 0) & ~0x00000003) == 0);
    DMA_RAW_SRC_TRAN_REG = rawsrctranraw << 0;
}

/**
 * @brief DMA_RAW_DST_TRAN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00        RawDstTranRAW   0x0
 * </pre>
 */
#define DMA_RAW_DST_TRAN_REG    (*(volatile uint32_t *)(0x500012D8))
#define DMA_RAW_DST_TRAN_ADDR   0x500012D8
#define DMA_RAW_DST_TRAN_OFFSET 0x000002D8

__INLINE uint32_t dma_raw_dst_tran_get(void)
{
    return DMA_RAW_DST_TRAN_REG;
}

__INLINE void dma_raw_dst_tran_set(uint32_t value)
{
    DMA_RAW_DST_TRAN_REG = value;
}

// field definitions
#define RAW_DST_TRAN_RAW_MASK   0x00000003
#define RAW_DST_TRAN_RAW_LSB    0
#define RAW_DST_TRAN_RAW_WIDTH  0x00000002

#define RAW_DST_TRAN_RAW_RST    0x0

__INLINE uint8_t dma_raw_dst_tran__raw_dst_tran_raw__getf(void)
{
    uint32_t localVal = DMA_RAW_DST_TRAN_REG;
    ASSERT_ERR((localVal & ~0x00000003) == 0);
    return (localVal >> 0);
}

__INLINE void dma_raw_dst_tran__raw_dst_tran_raw__setf(uint8_t rawdsttranraw)
{
    ASSERT_ERR(((rawdsttranraw << 0) & ~0x00000003) == 0);
    DMA_RAW_DST_TRAN_REG = rawdsttranraw << 0;
}

/**
 * @brief DMA_RAW_ERR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00            RawErrRAW   0x0
 * </pre>
 */
#define DMA_RAW_ERR_REG    (*(volatile uint32_t *)(0x500012E0))
#define DMA_RAW_ERR_ADDR   0x500012E0
#define DMA_RAW_ERR_OFFSET 0x000002E0

__INLINE uint32_t dma_raw_err_get(void)
{
    return DMA_RAW_ERR_REG;
}

__INLINE void dma_raw_err_set(uint32_t value)
{
    DMA_RAW_ERR_REG = value;
}

// field definitions
#define RAW_ERR_RAW_MASK   0x00000003
#define RAW_ERR_RAW_LSB    0
#define RAW_ERR_RAW_WIDTH  0x00000002

#define RAW_ERR_RAW_RST    0x0

__INLINE uint8_t dma_raw_err__raw_err_raw__getf(void)
{
    uint32_t localVal = DMA_RAW_ERR_REG;
    ASSERT_ERR((localVal & ~0x00000003) == 0);
    return (localVal >> 0);
}

__INLINE void dma_raw_err__raw_err_raw__setf(uint8_t rawerrraw)
{
    ASSERT_ERR(((rawerrraw << 0) & ~0x00000003) == 0);
    DMA_RAW_ERR_REG = rawerrraw << 0;
}

/**
 * @brief DMA_STATUS_TFR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00            StatusTfr   0x0
 * </pre>
 */
#define DMA_STATUS_TFR_REG    (*(volatile uint32_t *)(0x500012E8))
#define DMA_STATUS_TFR_ADDR   0x500012E8
#define DMA_STATUS_TFR_OFFSET 0x000002E8

__INLINE uint32_t dma_status_tfr_get(void)
{
    return DMA_STATUS_TFR_REG;
}

// field definitions
#define STATUS_TFR_MASK   0x00000003
#define STATUS_TFR_LSB    0
#define STATUS_TFR_WIDTH  0x00000002

#define STATUS_TFR_RST    0x0

__INLINE uint8_t dma_status_tfr__status_tfr__getf(void)
{
    uint32_t localVal = DMA_STATUS_TFR_REG;
    ASSERT_ERR((localVal & ~0x00000003) == 0);
    return (localVal >> 0);
}

/**
 * @brief DMA_STATUS_BLOCK register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00          StatusBlock   0x0
 * </pre>
 */
#define DMA_STATUS_BLOCK_REG    (*(volatile uint32_t *)(0x500012F0))
#define DMA_STATUS_BLOCK_ADDR   0x500012F0
#define DMA_STATUS_BLOCK_OFFSET 0x000002F0

__INLINE uint32_t dma_status_block_get(void)
{
    return DMA_STATUS_BLOCK_REG;
}

// field definitions
#define STATUS_BLOCK_MASK   0x00000003
#define STATUS_BLOCK_LSB    0
#define STATUS_BLOCK_WIDTH  0x00000002

#define STATUS_BLOCK_RST    0x0

__INLINE uint8_t dma_status_block__status_block__getf(void)
{
    uint32_t localVal = DMA_STATUS_BLOCK_REG;
    ASSERT_ERR((localVal & ~0x00000003) == 0);
    return (localVal >> 0);
}

/**
 * @brief DMA_STATUS_SRC_TRAN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00        StatusSrcTran   0x0
 * </pre>
 */
#define DMA_STATUS_SRC_TRAN_REG    (*(volatile uint32_t *)(0x500012F8))
#define DMA_STATUS_SRC_TRAN_ADDR   0x500012F8
#define DMA_STATUS_SRC_TRAN_OFFSET 0x000002F8

__INLINE uint32_t dma_status_src_tran_get(void)
{
    return DMA_STATUS_SRC_TRAN_REG;
}

// field definitions
#define STATUS_SRC_TRAN_MASK   0x00000003
#define STATUS_SRC_TRAN_LSB    0
#define STATUS_SRC_TRAN_WIDTH  0x00000002

#define STATUS_SRC_TRAN_RST    0x0

__INLINE uint8_t dma_status_src_tran__status_src_tran__getf(void)
{
    uint32_t localVal = DMA_STATUS_SRC_TRAN_REG;
    ASSERT_ERR((localVal & ~0x00000003) == 0);
    return (localVal >> 0);
}

/**
 * @brief DMA_STATUS_DST_TRAN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00        StatusDstTran   0x0
 * </pre>
 */
#define DMA_STATUS_DST_TRAN_REG    (*(volatile uint32_t *)(0x50001300))
#define DMA_STATUS_DST_TRAN_ADDR   0x50001300
#define DMA_STATUS_DST_TRAN_OFFSET 0x00000300

__INLINE uint32_t dma_status_dst_tran_get(void)
{
    return DMA_STATUS_DST_TRAN_REG;
}

// field definitions
#define STATUS_DST_TRAN_MASK   0x00000003
#define STATUS_DST_TRAN_LSB    0
#define STATUS_DST_TRAN_WIDTH  0x00000002

#define STATUS_DST_TRAN_RST    0x0

__INLINE uint8_t dma_status_dst_tran__status_dst_tran__getf(void)
{
    uint32_t localVal = DMA_STATUS_DST_TRAN_REG;
    ASSERT_ERR((localVal & ~0x00000003) == 0);
    return (localVal >> 0);
}

/**
 * @brief DMA_STATUS_ERR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00            StatusErr   0x0
 * </pre>
 */
#define DMA_STATUS_ERR_REG    (*(volatile uint32_t *)(0x50001308))
#define DMA_STATUS_ERR_ADDR   0x50001308
#define DMA_STATUS_ERR_OFFSET 0x00000308

__INLINE uint32_t dma_status_err_get(void)
{
    return DMA_STATUS_ERR_REG;
}

// field definitions
#define STATUS_ERR_MASK   0x00000003
#define STATUS_ERR_LSB    0
#define STATUS_ERR_WIDTH  0x00000002

#define STATUS_ERR_RST    0x0

__INLINE uint8_t dma_status_err__status_err__getf(void)
{
    uint32_t localVal = DMA_STATUS_ERR_REG;
    ASSERT_ERR((localVal & ~0x00000003) == 0);
    return (localVal >> 0);
}

/**
 * @brief DMA_MASK_TFR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  09:08          INT_MASK_WE   0x0
 *  01:00             INT_MASK   0x0
 * </pre>
 */
#define DMA_MASK_TFR_REG    (*(volatile uint32_t *)(0x50001310))
#define DMA_MASK_TFR_ADDR   0x50001310
#define DMA_MASK_TFR_OFFSET 0x00000310

__INLINE uint32_t dma_mask_tfr_get(void)
{
    return DMA_MASK_TFR_REG;
}

__INLINE void dma_mask_tfr_set(uint32_t value)
{
    DMA_MASK_TFR_REG = value;
}

// field definitions
#define DMA_INT_MASK_WE_MASK   0x00000300
#define DMA_INT_MASK_WE_LSB    8
#define DMA_INT_MASK_WE_WIDTH  0x00000002
#define DMA_INT_MASK_MASK      0x00000003
#define DMA_INT_MASK_LSB       0
#define DMA_INT_MASK_WIDTH     0x00000002

#define DMA_INT_MASK_WE_RST    0x0
#define DMA_INT_MASK_RST       0x0

__INLINE void dma_mask_tfr_pack(uint8_t intmaskwe, uint8_t intmask)
{
    ASSERT_ERR(((intmaskwe << 8) & ~0x00000300) == 0);
    ASSERT_ERR(((intmask << 0) & ~0x00000003) == 0);
    DMA_MASK_TFR_REG =  (intmaskwe << 8) | (intmask << 0);
}

__INLINE void dma_mask_tfr_unpack(uint8_t* intmaskwe, uint8_t* intmask)
{
    uint32_t localVal = DMA_MASK_TFR_REG;

    *intmaskwe = (localVal & 0x00000300) >> 8;
    *intmask = (localVal & 0x00000003) >> 0;
}

__INLINE void dma_mask_tfr__int_mask_we__setf(uint8_t intmaskwe)
{
    ASSERT_ERR(((intmaskwe << 8) & ~0x00000300) == 0);
    DMA_MASK_TFR_REG = (DMA_MASK_TFR_REG & ~0x00000300) | (intmaskwe << 8);
}

__INLINE uint8_t dma_mask_tfr__int_mask__getf(void)
{
    uint32_t localVal = DMA_MASK_TFR_REG;
    return ((localVal & 0x00000003) >> 0);
}

__INLINE void dma_mask_tfr__int_mask__setf(uint8_t intmask)
{
    ASSERT_ERR(((intmask << 0) & ~0x00000003) == 0);
    DMA_MASK_TFR_REG = (DMA_MASK_TFR_REG & ~0x00000003) | (intmask << 0);
}

/**
 * @brief DMA_MASK_BLOCK register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  09:08     INT_MASK_WEBLOCK   0x0
 *  01:00        INT_MASKBLOCK   0x0
 * </pre>
 */
#define DMA_MASK_BLOCK_REG    (*(volatile uint32_t *)(0x50001318))
#define DMA_MASK_BLOCK_ADDR   0x50001318
#define DMA_MASK_BLOCK_OFFSET 0x00000318

__INLINE uint32_t dma_mask_block_get(void)
{
    return DMA_MASK_BLOCK_REG;
}

__INLINE void dma_mask_block_set(uint32_t value)
{
    DMA_MASK_BLOCK_REG = value;
}

// field definitions
#define INT_MASK_WEBLOCK_MASK   0x00000300
#define INT_MASK_WEBLOCK_LSB    8
#define INT_MASK_WEBLOCK_WIDTH  0x00000002
#define INT_MASKBLOCK_MASK      0x00000003
#define INT_MASKBLOCK_LSB       0
#define INT_MASKBLOCK_WIDTH     0x00000002

#define INT_MASK_WEBLOCK_RST    0x0
#define INT_MASKBLOCK_RST       0x0

__INLINE void dma_mask_block_pack(uint8_t intmaskweblock, uint8_t intmaskblock)
{
    ASSERT_ERR(((intmaskweblock << 8) & ~0x00000300) == 0);
    ASSERT_ERR(((intmaskblock << 0) & ~0x00000003) == 0);
    DMA_MASK_BLOCK_REG =  (intmaskweblock << 8) | (intmaskblock << 0);
}

__INLINE void dma_mask_block_unpack(uint8_t* intmaskweblock, uint8_t* intmaskblock)
{
    uint32_t localVal = DMA_MASK_BLOCK_REG;

    *intmaskweblock = (localVal & 0x00000300) >> 8;
    *intmaskblock = (localVal & 0x00000003) >> 0;
}

__INLINE void dma_mask_block__int_mask_weblock__setf(uint8_t intmaskweblock)
{
    ASSERT_ERR(((intmaskweblock << 8) & ~0x00000300) == 0);
    DMA_MASK_BLOCK_REG = (DMA_MASK_BLOCK_REG & ~0x00000300) | (intmaskweblock << 8);
}

__INLINE uint8_t dma_mask_block__int_maskblock__getf(void)
{
    uint32_t localVal = DMA_MASK_BLOCK_REG;
    return ((localVal & 0x00000003) >> 0);
}

__INLINE void dma_mask_block__int_maskblock__setf(uint8_t intmaskblock)
{
    ASSERT_ERR(((intmaskblock << 0) & ~0x00000003) == 0);
    DMA_MASK_BLOCK_REG = (DMA_MASK_BLOCK_REG & ~0x00000003) | (intmaskblock << 0);
}

/**
 * @brief DMA_MASK_SRC_TRAN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  09:08      INT_MASK_WETran   0x0
 *  01:00         INT_MASKTran   0x0
 * </pre>
 */
#define DMA_MASK_SRC_TRAN_REG    (*(volatile uint32_t *)(0x50001320))
#define DMA_MASK_SRC_TRAN_ADDR   0x50001320
#define DMA_MASK_SRC_TRAN_OFFSET 0x00000320

__INLINE uint32_t dma_mask_src_tran_get(void)
{
    return DMA_MASK_SRC_TRAN_REG;
}

__INLINE void dma_mask_src_tran_set(uint32_t value)
{
    DMA_MASK_SRC_TRAN_REG = value;
}

// field definitions
#define INT_MASK_WE_TRAN_MASK   0x00000300
#define INT_MASK_WE_TRAN_LSB    8
#define INT_MASK_WE_TRAN_WIDTH  0x00000002
#define INT_MASK_TRAN_MASK      0x00000003
#define INT_MASK_TRAN_LSB       0
#define INT_MASK_TRAN_WIDTH     0x00000002

#define INT_MASK_WE_TRAN_RST    0x0
#define INT_MASK_TRAN_RST       0x0

__INLINE void dma_mask_src_tran_pack(uint8_t intmaskwetran, uint8_t intmasktran)
{
    ASSERT_ERR(((intmaskwetran << 8) & ~0x00000300) == 0);
    ASSERT_ERR(((intmasktran << 0) & ~0x00000003) == 0);
    DMA_MASK_SRC_TRAN_REG =  (intmaskwetran << 8) | (intmasktran << 0);
}

__INLINE void dma_mask_src_tran_unpack(uint8_t* intmaskwetran, uint8_t* intmasktran)
{
    uint32_t localVal = DMA_MASK_SRC_TRAN_REG;

    *intmaskwetran = (localVal & 0x00000300) >> 8;
    *intmasktran = (localVal & 0x00000003) >> 0;
}

__INLINE void dma_mask_src_tran__int_mask_we_tran__setf(uint8_t intmaskwetran)
{
    ASSERT_ERR(((intmaskwetran << 8) & ~0x00000300) == 0);
    DMA_MASK_SRC_TRAN_REG = (DMA_MASK_SRC_TRAN_REG & ~0x00000300) | (intmaskwetran << 8);
}

__INLINE uint8_t dma_mask_src_tran__int_mask_tran__getf(void)
{
    uint32_t localVal = DMA_MASK_SRC_TRAN_REG;
    return ((localVal & 0x00000003) >> 0);
}

__INLINE void dma_mask_src_tran__int_mask_tran__setf(uint8_t intmasktran)
{
    ASSERT_ERR(((intmasktran << 0) & ~0x00000003) == 0);
    DMA_MASK_SRC_TRAN_REG = (DMA_MASK_SRC_TRAN_REG & ~0x00000003) | (intmasktran << 0);
}

/**
 * @brief DMA_MASK_DST_TRAN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  09:08        INT_MASK_WEDT   0x0
 *  01:00           INT_MASKDT   0x0
 * </pre>
 */
#define DMA_MASK_DST_TRAN_REG    (*(volatile uint32_t *)(0x50001328))
#define DMA_MASK_DST_TRAN_ADDR   0x50001328
#define DMA_MASK_DST_TRAN_OFFSET 0x00000328

__INLINE uint32_t dma_mask_dst_tran_get(void)
{
    return DMA_MASK_DST_TRAN_REG;
}

__INLINE void dma_mask_dst_tran_set(uint32_t value)
{
    DMA_MASK_DST_TRAN_REG = value;
}

// field definitions
#define INT_MASK_WEDT_MASK   0x00000300
#define INT_MASK_WEDT_LSB    8
#define INT_MASK_WEDT_WIDTH  0x00000002
#define INT_MASKDT_MASK      0x00000003
#define INT_MASKDT_LSB       0
#define INT_MASKDT_WIDTH     0x00000002

#define INT_MASK_WEDT_RST    0x0
#define INT_MASKDT_RST       0x0

__INLINE void dma_mask_dst_tran_pack(uint8_t intmaskwedt, uint8_t intmaskdt)
{
    ASSERT_ERR(((intmaskwedt << 8) & ~0x00000300) == 0);
    ASSERT_ERR(((intmaskdt << 0) & ~0x00000003) == 0);
    DMA_MASK_DST_TRAN_REG =  (intmaskwedt << 8) | (intmaskdt << 0);
}

__INLINE void dma_mask_dst_tran_unpack(uint8_t* intmaskwedt, uint8_t* intmaskdt)
{
    uint32_t localVal = DMA_MASK_DST_TRAN_REG;

    *intmaskwedt = (localVal & 0x00000300) >> 8;
    *intmaskdt = (localVal & 0x00000003) >> 0;
}

__INLINE void dma_mask_dst_tran__int_mask_wedt__setf(uint8_t intmaskwedt)
{
    ASSERT_ERR(((intmaskwedt << 8) & ~0x00000300) == 0);
    DMA_MASK_DST_TRAN_REG = (DMA_MASK_DST_TRAN_REG & ~0x00000300) | (intmaskwedt << 8);
}

__INLINE uint8_t dma_mask_dst_tran__int_maskdt__getf(void)
{
    uint32_t localVal = DMA_MASK_DST_TRAN_REG;
    return ((localVal & 0x00000003) >> 0);
}

__INLINE void dma_mask_dst_tran__int_maskdt__setf(uint8_t intmaskdt)
{
    ASSERT_ERR(((intmaskdt << 0) & ~0x00000003) == 0);
    DMA_MASK_DST_TRAN_REG = (DMA_MASK_DST_TRAN_REG & ~0x00000003) | (intmaskdt << 0);
}

/**
 * @brief DMA_MASK_ERR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  09:08       INT_MASK_WEERR   0x0
 *  01:00          INT_MASKERR   0x0
 * </pre>
 */
#define DMA_MASK_ERR_REG    (*(volatile uint32_t *)(0x50001330))
#define DMA_MASK_ERR_ADDR   0x50001330
#define DMA_MASK_ERR_OFFSET 0x00000330

__INLINE uint32_t dma_mask_err_get(void)
{
    return DMA_MASK_ERR_REG;
}

__INLINE void dma_mask_err_set(uint32_t value)
{
    DMA_MASK_ERR_REG = value;
}

// field definitions
#define INT_MASK_WEERR_MASK   0x00000300
#define INT_MASK_WEERR_LSB    8
#define INT_MASK_WEERR_WIDTH  0x00000002
#define INT_MASKERR_MASK      0x00000003
#define INT_MASKERR_LSB       0
#define INT_MASKERR_WIDTH     0x00000002

#define INT_MASK_WEERR_RST    0x0
#define INT_MASKERR_RST       0x0

__INLINE void dma_mask_err_pack(uint8_t intmaskweerr, uint8_t intmaskerr)
{
    ASSERT_ERR(((intmaskweerr << 8) & ~0x00000300) == 0);
    ASSERT_ERR(((intmaskerr << 0) & ~0x00000003) == 0);
    DMA_MASK_ERR_REG =  (intmaskweerr << 8) | (intmaskerr << 0);
}

__INLINE void dma_mask_err_unpack(uint8_t* intmaskweerr, uint8_t* intmaskerr)
{
    uint32_t localVal = DMA_MASK_ERR_REG;

    *intmaskweerr = (localVal & 0x00000300) >> 8;
    *intmaskerr = (localVal & 0x00000003) >> 0;
}

__INLINE void dma_mask_err__int_mask_weerr__setf(uint8_t intmaskweerr)
{
    ASSERT_ERR(((intmaskweerr << 8) & ~0x00000300) == 0);
    DMA_MASK_ERR_REG = (DMA_MASK_ERR_REG & ~0x00000300) | (intmaskweerr << 8);
}

__INLINE uint8_t dma_mask_err__int_maskerr__getf(void)
{
    uint32_t localVal = DMA_MASK_ERR_REG;
    return ((localVal & 0x00000003) >> 0);
}

__INLINE void dma_mask_err__int_maskerr__setf(uint8_t intmaskerr)
{
    ASSERT_ERR(((intmaskerr << 0) & ~0x00000003) == 0);
    DMA_MASK_ERR_REG = (DMA_MASK_ERR_REG & ~0x00000003) | (intmaskerr << 0);
}

/**
 * @brief DMA_CLEAR_TFR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00             ClearTfr   0x0
 * </pre>
 */
#define DMA_CLEAR_TFR_REG    (*(volatile uint32_t *)(0x50001338))
#define DMA_CLEAR_TFR_ADDR   0x50001338
#define DMA_CLEAR_TFR_OFFSET 0x00000338

__INLINE uint32_t dma_clear_tfr_get(void)
{
    return DMA_CLEAR_TFR_REG;
}

__INLINE void dma_clear_tfr_set(uint32_t value)
{
    DMA_CLEAR_TFR_REG = value;
}

// field definitions
#define CLEAR_TFR_MASK   0x00000003
#define CLEAR_TFR_LSB    0
#define CLEAR_TFR_WIDTH  0x00000002

#define CLEAR_TFR_RST    0x0

__INLINE void dma_clear_tfr__clear_tfr__setf(uint8_t cleartfr)
{
    ASSERT_ERR(((cleartfr << 0) & ~0x00000003) == 0);
    DMA_CLEAR_TFR_REG = cleartfr << 0;
}

/**
 * @brief DMA_CLEAR_BLOCK register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00           ClearBlock   0x0
 * </pre>
 */
#define DMA_CLEAR_BLOCK_REG    (*(volatile uint32_t *)(0x50001340))
#define DMA_CLEAR_BLOCK_ADDR   0x50001340
#define DMA_CLEAR_BLOCK_OFFSET 0x00000340

__INLINE uint32_t dma_clear_block_get(void)
{
    return DMA_CLEAR_BLOCK_REG;
}

__INLINE void dma_clear_block_set(uint32_t value)
{
    DMA_CLEAR_BLOCK_REG = value;
}

// field definitions
#define CLEAR_BLOCK_MASK   0x00000003
#define CLEAR_BLOCK_LSB    0
#define CLEAR_BLOCK_WIDTH  0x00000002

#define CLEAR_BLOCK_RST    0x0

__INLINE void dma_clear_block__clear_block__setf(uint8_t clearblock)
{
    ASSERT_ERR(((clearblock << 0) & ~0x00000003) == 0);
    DMA_CLEAR_BLOCK_REG = clearblock << 0;
}

/**
 * @brief DMA_CLEAR_SRC_TRAN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00         ClearSrcTran   0x0
 * </pre>
 */
#define DMA_CLEAR_SRC_TRAN_REG    (*(volatile uint32_t *)(0x50001348))
#define DMA_CLEAR_SRC_TRAN_ADDR   0x50001348
#define DMA_CLEAR_SRC_TRAN_OFFSET 0x00000348

__INLINE uint32_t dma_clear_src_tran_get(void)
{
    return DMA_CLEAR_SRC_TRAN_REG;
}

__INLINE void dma_clear_src_tran_set(uint32_t value)
{
    DMA_CLEAR_SRC_TRAN_REG = value;
}

// field definitions
#define CLEAR_SRC_TRAN_MASK   0x00000003
#define CLEAR_SRC_TRAN_LSB    0
#define CLEAR_SRC_TRAN_WIDTH  0x00000002

#define CLEAR_SRC_TRAN_RST    0x0

__INLINE void dma_clear_src_tran__clear_src_tran__setf(uint8_t clearsrctran)
{
    ASSERT_ERR(((clearsrctran << 0) & ~0x00000003) == 0);
    DMA_CLEAR_SRC_TRAN_REG = clearsrctran << 0;
}

/**
 * @brief DMA_CLEAR_DST_TRAN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00         ClearDstTran   0x0
 * </pre>
 */
#define DMA_CLEAR_DST_TRAN_REG    (*(volatile uint32_t *)(0x50001350))
#define DMA_CLEAR_DST_TRAN_ADDR   0x50001350
#define DMA_CLEAR_DST_TRAN_OFFSET 0x00000350

__INLINE uint32_t dma_clear_dst_tran_get(void)
{
    return DMA_CLEAR_DST_TRAN_REG;
}

__INLINE void dma_clear_dst_tran_set(uint32_t value)
{
    DMA_CLEAR_DST_TRAN_REG = value;
}

// field definitions
#define CLEAR_DST_TRAN_MASK   0x00000003
#define CLEAR_DST_TRAN_LSB    0
#define CLEAR_DST_TRAN_WIDTH  0x00000002

#define CLEAR_DST_TRAN_RST    0x0

__INLINE void dma_clear_dst_tran__clear_dst_tran__setf(uint8_t cleardsttran)
{
    ASSERT_ERR(((cleardsttran << 0) & ~0x00000003) == 0);
    DMA_CLEAR_DST_TRAN_REG = cleardsttran << 0;
}

/**
 * @brief DMA_CLEAR_ERR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00             ClearErr   0x0
 * </pre>
 */
#define DMA_CLEAR_ERR_REG    (*(volatile uint32_t *)(0x50001358))
#define DMA_CLEAR_ERR_ADDR   0x50001358
#define DMA_CLEAR_ERR_OFFSET 0x00000358

__INLINE uint32_t dma_clear_err_get(void)
{
    return DMA_CLEAR_ERR_REG;
}

__INLINE void dma_clear_err_set(uint32_t value)
{
    DMA_CLEAR_ERR_REG = value;
}

// field definitions
#define CLEAR_ERR_MASK   0x00000003
#define CLEAR_ERR_LSB    0
#define CLEAR_ERR_WIDTH  0x00000002

#define CLEAR_ERR_RST    0x0

__INLINE void dma_clear_err__clear_err__setf(uint8_t clearerr)
{
    ASSERT_ERR(((clearerr << 0) & ~0x00000003) == 0);
    DMA_CLEAR_ERR_REG = clearerr << 0;
}

/**
 * @brief DMA_STATUS_INT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04                  ERR   0
 *     03                 DSTT   0
 *     02                 SRCT   0
 *     01                BLOCK   0
 *     00                  TFR   0
 * </pre>
 */
#define DMA_STATUS_INT_REG    (*(volatile uint32_t *)(0x50001360))
#define DMA_STATUS_INT_ADDR   0x50001360
#define DMA_STATUS_INT_OFFSET 0x00000360

__INLINE uint32_t dma_status_int_get(void)
{
    return DMA_STATUS_INT_REG;
}

__INLINE void dma_status_int_set(uint32_t value)
{
    DMA_STATUS_INT_REG = value;
}

// field definitions
#define ERR_BIT      0x00000010
#define ERR_POS      4
#define DSTT_BIT     0x00000008
#define DSTT_POS     3
#define SRCT_BIT     0x00000004
#define SRCT_POS     2
#define BLOCK_BIT    0x00000002
#define BLOCK_POS    1
#define TFR_BIT      0x00000001
#define TFR_POS      0

#define ERR_RST      0x0
#define DSTT_RST     0x0
#define SRCT_RST     0x0
#define BLOCK_RST    0x0
#define TFR_RST      0x0

__INLINE void dma_status_int_unpack(uint8_t* err, uint8_t* dstt, uint8_t* srct, uint8_t* block, uint8_t* tfr)
{
    uint32_t localVal = DMA_STATUS_INT_REG;

    *err = (localVal & 0x00000010) >> 4;
    *dstt = (localVal & 0x00000008) >> 3;
    *srct = (localVal & 0x00000004) >> 2;
    *block = (localVal & 0x00000002) >> 1;
    *tfr = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t dma_status_int__err__getf(void)
{
    uint32_t localVal = DMA_STATUS_INT_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE uint8_t dma_status_int__dstt__getf(void)
{
    uint32_t localVal = DMA_STATUS_INT_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE uint8_t dma_status_int__srct__getf(void)
{
    uint32_t localVal = DMA_STATUS_INT_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE uint8_t dma_status_int__block__getf(void)
{
    uint32_t localVal = DMA_STATUS_INT_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t dma_status_int__tfr__getf(void)
{
    uint32_t localVal = DMA_STATUS_INT_REG;
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief DMA_REQ_SRC_REG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  09:08           SRC_REQ_WE   0x0
 *  01:00              SRC_REQ   0x0
 * </pre>
 */
#define DMA_REQ_SRC_REG    (*(volatile uint32_t *)(0x50001368))
#define DMA_REQ_SRC_REG_ADDR   0x50001368
#define DMA_REQ_SRC_REG_OFFSET 0x00000368

__INLINE uint32_t dma_req_src_reg_get(void)
{
    return DMA_REQ_SRC_REG;
}

__INLINE void dma_req_src_reg_set(uint32_t value)
{
    DMA_REQ_SRC_REG = value;
}

// field definitions
#define SRC_REQ_WE_MASK   0x00000300
#define SRC_REQ_WE_LSB    8
#define SRC_REQ_WE_WIDTH  0x00000002
#define SRC_REQ_MASK      0x00000003
#define SRC_REQ_LSB       0
#define SRC_REQ_WIDTH     0x00000002

#define SRC_REQ_WE_RST    0x0
#define SRC_REQ_RST       0x0

__INLINE void dma_req_src_reg_pack(uint8_t srcreqwe, uint8_t srcreq)
{
    ASSERT_ERR(((srcreqwe << 8) & ~0x00000300) == 0);
    ASSERT_ERR(((srcreq << 0) & ~0x00000003) == 0);
    DMA_REQ_SRC_REG =  (srcreqwe << 8) | (srcreq << 0);
}

__INLINE void dma_req_src_reg_unpack(uint8_t* srcreqwe, uint8_t* srcreq)
{
    uint32_t localVal = DMA_REQ_SRC_REG;

    *srcreqwe = (localVal & 0x00000300) >> 8;
    *srcreq = (localVal & 0x00000003) >> 0;
}

__INLINE uint8_t dma_req_src_reg__src_req_we__getf(void)
{
    uint32_t localVal = DMA_REQ_SRC_REG;
    return ((localVal & 0x00000300) >> 8);
}

__INLINE void dma_req_src_reg__src_req_we__setf(uint8_t srcreqwe)
{
    ASSERT_ERR(((srcreqwe << 8) & ~0x00000300) == 0);
    DMA_REQ_SRC_REG = (DMA_REQ_SRC_REG & ~0x00000300) | (srcreqwe << 8);
}

__INLINE uint8_t dma_req_src_reg__src_req__getf(void)
{
    uint32_t localVal = DMA_REQ_SRC_REG;
    return ((localVal & 0x00000003) >> 0);
}

__INLINE void dma_req_src_reg__src_req__setf(uint8_t srcreq)
{
    ASSERT_ERR(((srcreq << 0) & ~0x00000003) == 0);
    DMA_REQ_SRC_REG = (DMA_REQ_SRC_REG & ~0x00000003) | (srcreq << 0);
}

/**
 * @brief DMA_REQ_DST_REG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  09:08           DST_REQ_WE   0x0
 *  01:00              DST_REQ   0x0
 * </pre>
 */
#define DMA_REQ_DST_REG    (*(volatile uint32_t *)(0x50001370))
#define DMA_REQ_DST_REG_ADDR   0x50001370
#define DMA_REQ_DST_REG_OFFSET 0x00000370

__INLINE uint32_t dma_req_dst_reg_get(void)
{
    return DMA_REQ_DST_REG;
}

__INLINE void dma_req_dst_reg_set(uint32_t value)
{
    DMA_REQ_DST_REG = value;
}

// field definitions
#define DST_REQ_WE_MASK   0x00000300
#define DST_REQ_WE_LSB    8
#define DST_REQ_WE_WIDTH  0x00000002
#define DST_REQ_MASK      0x00000003
#define DST_REQ_LSB       0
#define DST_REQ_WIDTH     0x00000002

#define DST_REQ_WE_RST    0x0
#define DST_REQ_RST       0x0

__INLINE void dma_req_dst_reg_pack(uint8_t dstreqwe, uint8_t dstreq)
{
    ASSERT_ERR(((dstreqwe << 8) & ~0x00000300) == 0);
    ASSERT_ERR(((dstreq << 0) & ~0x00000003) == 0);
    DMA_REQ_DST_REG =  (dstreqwe << 8) | (dstreq << 0);
}

__INLINE void dma_req_dst_reg_unpack(uint8_t* dstreqwe, uint8_t* dstreq)
{
    uint32_t localVal = DMA_REQ_DST_REG;

    *dstreqwe = (localVal & 0x00000300) >> 8;
    *dstreq = (localVal & 0x00000003) >> 0;
}

__INLINE uint8_t dma_req_dst_reg__dst_req_we__getf(void)
{
    uint32_t localVal = DMA_REQ_DST_REG;
    return ((localVal & 0x00000300) >> 8);
}

__INLINE void dma_req_dst_reg__dst_req_we__setf(uint8_t dstreqwe)
{
    ASSERT_ERR(((dstreqwe << 8) & ~0x00000300) == 0);
    DMA_REQ_DST_REG = (DMA_REQ_DST_REG & ~0x00000300) | (dstreqwe << 8);
}

__INLINE uint8_t dma_req_dst_reg__dst_req__getf(void)
{
    uint32_t localVal = DMA_REQ_DST_REG;
    return ((localVal & 0x00000003) >> 0);
}

__INLINE void dma_req_dst_reg__dst_req__setf(uint8_t dstreq)
{
    ASSERT_ERR(((dstreq << 0) & ~0x00000003) == 0);
    DMA_REQ_DST_REG = (DMA_REQ_DST_REG & ~0x00000003) | (dstreq << 0);
}

/**
 * @brief DMA_SGL_RQ_SRC_REG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  09:08        SRC_SGLREQ_WE   0x0
 *  01:00           SRC_SGLREQ   0x0
 * </pre>
 */
#define DMA_SGL_RQ_SRC_REG    (*(volatile uint32_t *)(0x50001378))
#define DMA_SGL_RQ_SRC_REG_ADDR   0x50001378
#define DMA_SGL_RQ_SRC_REG_OFFSET 0x00000378

__INLINE uint32_t dma_sgl_rq_src_reg_get(void)
{
    return DMA_SGL_RQ_SRC_REG;
}

__INLINE void dma_sgl_rq_src_reg_set(uint32_t value)
{
    DMA_SGL_RQ_SRC_REG = value;
}

// field definitions
#define SRC_SGLREQ_WE_MASK   0x00000300
#define SRC_SGLREQ_WE_LSB    8
#define SRC_SGLREQ_WE_WIDTH  0x00000002
#define SRC_SGLREQ_MASK      0x00000003
#define SRC_SGLREQ_LSB       0
#define SRC_SGLREQ_WIDTH     0x00000002

#define SRC_SGLREQ_WE_RST    0x0
#define SRC_SGLREQ_RST       0x0

__INLINE void dma_sgl_rq_src_reg_pack(uint8_t srcsglreqwe, uint8_t srcsglreq)
{
    ASSERT_ERR(((srcsglreqwe << 8) & ~0x00000300) == 0);
    ASSERT_ERR(((srcsglreq << 0) & ~0x00000003) == 0);
    DMA_SGL_RQ_SRC_REG =  (srcsglreqwe << 8) | (srcsglreq << 0);
}

__INLINE void dma_sgl_rq_src_reg_unpack(uint8_t* srcsglreqwe, uint8_t* srcsglreq)
{
    uint32_t localVal = DMA_SGL_RQ_SRC_REG;

    *srcsglreqwe = (localVal & 0x00000300) >> 8;
    *srcsglreq = (localVal & 0x00000003) >> 0;
}

__INLINE uint8_t dma_sgl_rq_src_reg__src_sglreq_we__getf(void)
{
    uint32_t localVal = DMA_SGL_RQ_SRC_REG;
    return ((localVal & 0x00000300) >> 8);
}

__INLINE void dma_sgl_rq_src_reg__src_sglreq_we__setf(uint8_t srcsglreqwe)
{
    ASSERT_ERR(((srcsglreqwe << 8) & ~0x00000300) == 0);
    DMA_SGL_RQ_SRC_REG = (DMA_SGL_RQ_SRC_REG & ~0x00000300) | (srcsglreqwe << 8);
}

__INLINE uint8_t dma_sgl_rq_src_reg__src_sglreq__getf(void)
{
    uint32_t localVal = DMA_SGL_RQ_SRC_REG;
    return ((localVal & 0x00000003) >> 0);
}

__INLINE void dma_sgl_rq_src_reg__src_sglreq__setf(uint8_t srcsglreq)
{
    ASSERT_ERR(((srcsglreq << 0) & ~0x00000003) == 0);
    DMA_SGL_RQ_SRC_REG = (DMA_SGL_RQ_SRC_REG & ~0x00000003) | (srcsglreq << 0);
}

/**
 * @brief DMA_SGL_RQ_DST_REG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  09:08        DST_SGLREQ_WE   0x0
 *  01:00           DST_SGLREQ   0x0
 * </pre>
 */
#define DMA_SGL_RQ_DST_REG    (*(volatile uint32_t *)(0x50001380))
#define DMA_SGL_RQ_DST_REG_ADDR   0x50001380
#define DMA_SGL_RQ_DST_REG_OFFSET 0x00000380

__INLINE uint32_t dma_sgl_rq_dst_reg_get(void)
{
    return DMA_SGL_RQ_DST_REG;
}

__INLINE void dma_sgl_rq_dst_reg_set(uint32_t value)
{
    DMA_SGL_RQ_DST_REG = value;
}

// field definitions
#define DST_SGLREQ_WE_MASK   0x00000300
#define DST_SGLREQ_WE_LSB    8
#define DST_SGLREQ_WE_WIDTH  0x00000002
#define DST_SGLREQ_MASK      0x00000003
#define DST_SGLREQ_LSB       0
#define DST_SGLREQ_WIDTH     0x00000002

#define DST_SGLREQ_WE_RST    0x0
#define DST_SGLREQ_RST       0x0

__INLINE void dma_sgl_rq_dst_reg_pack(uint8_t dstsglreqwe, uint8_t dstsglreq)
{
    ASSERT_ERR(((dstsglreqwe << 8) & ~0x00000300) == 0);
    ASSERT_ERR(((dstsglreq << 0) & ~0x00000003) == 0);
    DMA_SGL_RQ_DST_REG =  (dstsglreqwe << 8) | (dstsglreq << 0);
}

__INLINE void dma_sgl_rq_dst_reg_unpack(uint8_t* dstsglreqwe, uint8_t* dstsglreq)
{
    uint32_t localVal = DMA_SGL_RQ_DST_REG;

    *dstsglreqwe = (localVal & 0x00000300) >> 8;
    *dstsglreq = (localVal & 0x00000003) >> 0;
}

__INLINE uint8_t dma_sgl_rq_dst_reg__dst_sglreq_we__getf(void)
{
    uint32_t localVal = DMA_SGL_RQ_DST_REG;
    return ((localVal & 0x00000300) >> 8);
}

__INLINE void dma_sgl_rq_dst_reg__dst_sglreq_we__setf(uint8_t dstsglreqwe)
{
    ASSERT_ERR(((dstsglreqwe << 8) & ~0x00000300) == 0);
    DMA_SGL_RQ_DST_REG = (DMA_SGL_RQ_DST_REG & ~0x00000300) | (dstsglreqwe << 8);
}

__INLINE uint8_t dma_sgl_rq_dst_reg__dst_sglreq__getf(void)
{
    uint32_t localVal = DMA_SGL_RQ_DST_REG;
    return ((localVal & 0x00000003) >> 0);
}

__INLINE void dma_sgl_rq_dst_reg__dst_sglreq__setf(uint8_t dstsglreq)
{
    ASSERT_ERR(((dstsglreq << 0) & ~0x00000003) == 0);
    DMA_SGL_RQ_DST_REG = (DMA_SGL_RQ_DST_REG & ~0x00000003) | (dstsglreq << 0);
}

/**
 * @brief DMA_LST_SRC_REG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  09:08            LSTSRC_WE   0x0
 *  01:00               LSTSRC   0x0
 * </pre>
 */
#define DMA_LST_SRC_REG    (*(volatile uint32_t *)(0x50001388))
#define DMA_LST_SRC_REG_ADDR   0x50001388
#define DMA_LST_SRC_REG_OFFSET 0x00000388

__INLINE uint32_t dma_lst_src_reg_get(void)
{
    return DMA_LST_SRC_REG;
}

__INLINE void dma_lst_src_reg_set(uint32_t value)
{
    DMA_LST_SRC_REG = value;
}

// field definitions
#define LSTSRC_WE_MASK   0x00000300
#define LSTSRC_WE_LSB    8
#define LSTSRC_WE_WIDTH  0x00000002
#define LSTSRC_MASK      0x00000003
#define LSTSRC_LSB       0
#define LSTSRC_WIDTH     0x00000002

#define LSTSRC_WE_RST    0x0
#define LSTSRC_RST       0x0

__INLINE void dma_lst_src_reg_pack(uint8_t lstsrcwe, uint8_t lstsrc)
{
    ASSERT_ERR(((lstsrcwe << 8) & ~0x00000300) == 0);
    ASSERT_ERR(((lstsrc << 0) & ~0x00000003) == 0);
    DMA_LST_SRC_REG =  (lstsrcwe << 8) | (lstsrc << 0);
}

__INLINE void dma_lst_src_reg_unpack(uint8_t* lstsrcwe, uint8_t* lstsrc)
{
    uint32_t localVal = DMA_LST_SRC_REG;

    *lstsrcwe = (localVal & 0x00000300) >> 8;
    *lstsrc = (localVal & 0x00000003) >> 0;
}

__INLINE uint8_t dma_lst_src_reg__lstsrc_we__getf(void)
{
    uint32_t localVal = DMA_LST_SRC_REG;
    return ((localVal & 0x00000300) >> 8);
}

__INLINE void dma_lst_src_reg__lstsrc_we__setf(uint8_t lstsrcwe)
{
    ASSERT_ERR(((lstsrcwe << 8) & ~0x00000300) == 0);
    DMA_LST_SRC_REG = (DMA_LST_SRC_REG & ~0x00000300) | (lstsrcwe << 8);
}

__INLINE uint8_t dma_lst_src_reg__lstsrc__getf(void)
{
    uint32_t localVal = DMA_LST_SRC_REG;
    return ((localVal & 0x00000003) >> 0);
}

__INLINE void dma_lst_src_reg__lstsrc__setf(uint8_t lstsrc)
{
    ASSERT_ERR(((lstsrc << 0) & ~0x00000003) == 0);
    DMA_LST_SRC_REG = (DMA_LST_SRC_REG & ~0x00000003) | (lstsrc << 0);
}

/**
 * @brief DMA_LST_DST_REG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  09:08            LSTDST_WE   0x0
 *  01:00               LSTDST   0x0
 * </pre>
 */
#define DMA_LST_DST_REG    (*(volatile uint32_t *)(0x50001390))
#define DMA_LST_DST_REG_ADDR   0x50001390
#define DMA_LST_DST_REG_OFFSET 0x00000390

__INLINE uint32_t dma_lst_dst_reg_get(void)
{
    return DMA_LST_DST_REG;
}

__INLINE void dma_lst_dst_reg_set(uint32_t value)
{
    DMA_LST_DST_REG = value;
}

// field definitions
#define LSTDST_WE_MASK   0x00000300
#define LSTDST_WE_LSB    8
#define LSTDST_WE_WIDTH  0x00000002
#define LSTDST_MASK      0x00000003
#define LSTDST_LSB       0
#define LSTDST_WIDTH     0x00000002

#define LSTDST_WE_RST    0x0
#define LSTDST_RST       0x0

__INLINE void dma_lst_dst_reg_pack(uint8_t lstdstwe, uint8_t lstdst)
{
    ASSERT_ERR(((lstdstwe << 8) & ~0x00000300) == 0);
    ASSERT_ERR(((lstdst << 0) & ~0x00000003) == 0);
    DMA_LST_DST_REG =  (lstdstwe << 8) | (lstdst << 0);
}

__INLINE void dma_lst_dst_reg_unpack(uint8_t* lstdstwe, uint8_t* lstdst)
{
    uint32_t localVal = DMA_LST_DST_REG;

    *lstdstwe = (localVal & 0x00000300) >> 8;
    *lstdst = (localVal & 0x00000003) >> 0;
}

__INLINE uint8_t dma_lst_dst_reg__lstdst_we__getf(void)
{
    uint32_t localVal = DMA_LST_DST_REG;
    return ((localVal & 0x00000300) >> 8);
}

__INLINE void dma_lst_dst_reg__lstdst_we__setf(uint8_t lstdstwe)
{
    ASSERT_ERR(((lstdstwe << 8) & ~0x00000300) == 0);
    DMA_LST_DST_REG = (DMA_LST_DST_REG & ~0x00000300) | (lstdstwe << 8);
}

__INLINE uint8_t dma_lst_dst_reg__lstdst__getf(void)
{
    uint32_t localVal = DMA_LST_DST_REG;
    return ((localVal & 0x00000003) >> 0);
}

__INLINE void dma_lst_dst_reg__lstdst__setf(uint8_t lstdst)
{
    ASSERT_ERR(((lstdst << 0) & ~0x00000003) == 0);
    DMA_LST_DST_REG = (DMA_LST_DST_REG & ~0x00000003) | (lstdst << 0);
}

/**
 * @brief DMA_CFG_REG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00               DMA_EN   0
 * </pre>
 */
#define DMA_CFG_REG    (*(volatile uint32_t *)(0x50001398))
#define DMA_CFG_REG_ADDR   0x50001398
#define DMA_CFG_REG_OFFSET 0x00000398

__INLINE uint32_t dma_cfg_reg_get(void)
{
    return DMA_CFG_REG;
}

__INLINE void dma_cfg_reg_set(uint32_t value)
{
    DMA_CFG_REG = value;
}

// field definitions
#define DMA_EN_BIT    0x00000001
#define DMA_EN_POS    0

#define DMA_EN_RST    0x0

__INLINE uint8_t dma_cfg_reg__dma_en__getf(void)
{
    uint32_t localVal = DMA_CFG_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void dma_cfg_reg__dma_en__setf(uint8_t dmaen)
{
    ASSERT_ERR(((dmaen << 0) & ~0x00000001) == 0);
    DMA_CFG_REG = dmaen << 0;
}

/**
 * @brief DMA_CH_EN_REG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  11:08             CH_EN_WE   0x0
 *  03:00                CH_EN   0x0
 * </pre>
 */
#define DMA_CH_EN_REG    (*(volatile uint32_t *)(0x500013A0))
#define DMA_CH_EN_REG_ADDR   0x500013A0
#define DMA_CH_EN_REG_OFFSET 0x000003A0

__INLINE uint32_t dma_ch_en_reg_get(void)
{
    return DMA_CH_EN_REG;
}

__INLINE void dma_ch_en_reg_set(uint32_t value)
{
    DMA_CH_EN_REG = value;
}

// field definitions
#define CH_EN_WE_MASK   0x00000F00
#define CH_EN_WE_LSB    8
#define CH_EN_WE_WIDTH  0x00000004
#define CH_EN_MASK      0x0000000F
#define CH_EN_LSB       0
#define CH_EN_WIDTH     0x00000004

#define CH_EN_WE_RST    0x0
#define CH_EN_RST       0x0

__INLINE void dma_ch_en_reg_pack(uint8_t chenwe, uint8_t chen)
{
    ASSERT_ERR(((chenwe << 8) & ~0x00000F00) == 0);
    ASSERT_ERR(((chen << 0) & ~0x0000000F) == 0);
    DMA_CH_EN_REG =  (chenwe << 8) | (chen << 0);
}

__INLINE void dma_ch_en_reg_unpack(uint8_t* chenwe, uint8_t* chen)
{
    uint32_t localVal = DMA_CH_EN_REG;

    *chenwe = (localVal & 0x00000F00) >> 8;
    *chen = (localVal & 0x0000000F) >> 0;
}

__INLINE void dma_ch_en_reg__ch_en_we__setf(uint8_t chenwe)
{
    ASSERT_ERR(((chenwe << 8) & ~0x00000F00) == 0);
    DMA_CH_EN_REG = (DMA_CH_EN_REG & ~0x00000F00) | (chenwe << 8);
}

__INLINE uint8_t dma_ch_en_reg__ch_en__getf(void)
{
    uint32_t localVal = DMA_CH_EN_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void dma_ch_en_reg__ch_en__setf(uint8_t chen)
{
    ASSERT_ERR(((chen << 0) & ~0x0000000F) == 0);
    DMA_CH_EN_REG = (DMA_CH_EN_REG & ~0x0000000F) | (chen << 0);
}

/**
 * @brief DMA_ID_REG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00               DMA_ID   0x0
 * </pre>
 */
#define DMA_ID_REG    (*(volatile uint32_t *)(0x500013A8))
#define DMA_ID_REG_ADDR   0x500013A8
#define DMA_ID_REG_OFFSET 0x000003A8

__INLINE uint32_t dma_id_reg_get(void)
{
    return DMA_ID_REG;
}

// field definitions
#define DMA_ID_MASK   0xFFFFFFFF
#define DMA_ID_LSB    0
#define DMA_ID_WIDTH  0x00000020

#define DMA_ID_RST    0x0

__INLINE uint32_t dma_id_reg__dma_id__getf(void)
{
    uint32_t localVal = DMA_ID_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

/**
 * @brief DMA_TEST_REG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00          TEST_SLV_IF   0
 * </pre>
 */
#define DMA_TEST_REG    (*(volatile uint32_t *)(0x500013B0))
#define DMA_TEST_REG_ADDR   0x500013B0
#define DMA_TEST_REG_OFFSET 0x000003B0

__INLINE uint32_t dma_test_reg_get(void)
{
    return DMA_TEST_REG;
}

__INLINE void dma_test_reg_set(uint32_t value)
{
    DMA_TEST_REG = value;
}

// field definitions
#define TEST_SLV_IF_BIT    0x00000001
#define TEST_SLV_IF_POS    0

#define TEST_SLV_IF_RST    0x0

__INLINE uint8_t dma_test_reg__test_slv_if__getf(void)
{
    uint32_t localVal = DMA_TEST_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void dma_test_reg__test_slv_if__setf(uint8_t testslvif)
{
    ASSERT_ERR(((testslvif << 0) & ~0x00000001) == 0);
    DMA_TEST_REG = testslvif << 0;
}

/**
 * @brief DMA_LP_TIME_OUT_REG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  03:00       DMA_LP_TIMEOUT   0x0
 * </pre>
 */
#define DMA_LP_TIME_OUT_REG    (*(volatile uint32_t *)(0x500013B8))
#define DMA_LP_TIME_OUT_REG_ADDR   0x500013B8
#define DMA_LP_TIME_OUT_REG_OFFSET 0x000003B8

__INLINE uint32_t dma_lp_time_out_reg_get(void)
{
    return DMA_LP_TIME_OUT_REG;
}

__INLINE void dma_lp_time_out_reg_set(uint32_t value)
{
    DMA_LP_TIME_OUT_REG = value;
}

// field definitions
#define DMA_LP_TIMEOUT_MASK   0x0000000F
#define DMA_LP_TIMEOUT_LSB    0
#define DMA_LP_TIMEOUT_WIDTH  0x00000004

#define DMA_LP_TIMEOUT_RST    0x0

__INLINE uint8_t dma_lp_time_out_reg__dma_lp_timeout__getf(void)
{
    uint32_t localVal = DMA_LP_TIME_OUT_REG;
    ASSERT_ERR((localVal & ~0x0000000F) == 0);
    return (localVal >> 0);
}

__INLINE void dma_lp_time_out_reg__dma_lp_timeout__setf(uint8_t dmalptimeout)
{
    ASSERT_ERR(((dmalptimeout << 0) & ~0x0000000F) == 0);
    DMA_LP_TIME_OUT_REG = dmalptimeout << 0;
}

/**
 * @brief DMA_COMP_PARAM_6_L register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  09:08            LSTDST_WE   0x0
 *  01:00               LSTDST   0x0
 * </pre>
 */
#define DMA_COMP_PARAM_6_L_REG    (*(volatile uint32_t *)(0x500013C8))
#define DMA_COMP_PARAM_6_L_ADDR   0x500013C8
#define DMA_COMP_PARAM_6_L_OFFSET 0x000003C8

__INLINE uint32_t dma_comp_param_6_l_get(void)
{
    return DMA_COMP_PARAM_6_L_REG;
}

__INLINE void dma_comp_param_6_l_set(uint32_t value)
{
    DMA_COMP_PARAM_6_L_REG = value;
}

// field definitions
#define LSTDST_WE_MASK   0x00000300
#define LSTDST_WE_LSB    8
#define LSTDST_WE_WIDTH  0x00000002
#define LSTDST_MASK      0x00000003
#define LSTDST_LSB       0
#define LSTDST_WIDTH     0x00000002

#define LSTDST_WE_RST    0x0
#define LSTDST_RST       0x0

__INLINE void dma_comp_param_6_l_pack(uint8_t lstdstwe, uint8_t lstdst)
{
    ASSERT_ERR(((lstdstwe << 8) & ~0x00000300) == 0);
    ASSERT_ERR(((lstdst << 0) & ~0x00000003) == 0);
    DMA_COMP_PARAM_6_L_REG =  (lstdstwe << 8) | (lstdst << 0);
}

__INLINE void dma_comp_param_6_l_unpack(uint8_t* lstdstwe, uint8_t* lstdst)
{
    uint32_t localVal = DMA_COMP_PARAM_6_L_REG;

    *lstdstwe = (localVal & 0x00000300) >> 8;
    *lstdst = (localVal & 0x00000003) >> 0;
}

__INLINE uint8_t dma_comp_param_6_l__lstdst_we__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_L_REG;
    return ((localVal & 0x00000300) >> 8);
}

__INLINE void dma_comp_param_6_l__lstdst_we__setf(uint8_t lstdstwe)
{
    ASSERT_ERR(((lstdstwe << 8) & ~0x00000300) == 0);
    DMA_COMP_PARAM_6_L_REG = (DMA_COMP_PARAM_6_L_REG & ~0x00000300) | (lstdstwe << 8);
}

__INLINE uint8_t dma_comp_param_6_l__lstdst__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_L_REG;
    return ((localVal & 0x00000003) >> 0);
}

__INLINE void dma_comp_param_6_l__lstdst__setf(uint8_t lstdst)
{
    ASSERT_ERR(((lstdst << 0) & ~0x00000003) == 0);
    DMA_COMP_PARAM_6_L_REG = (DMA_COMP_PARAM_6_L_REG & ~0x00000003) | (lstdst << 0);
}

/**
 * @brief DMA_COMP_PARAM_6_H register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  30:28       CH7_FIFO_DEPTH   0x0
 *  27:25              CH7_SMS   0x0
 *  24:22              CH7_LMS   0x0
 *  21:19              CH7_DMS   0x0
 *  18:16    CH7_MAX_MULT_SIZE   0x0
 *  15:14               CH7_FC   0x0
 *     13           CH7_HC_LLP   0
 *     12        CH7_CTL_WB_EN   0
 *     11     CH7_MULTI_BLK_EN   0
 *     10          CH7_LOCK_EN   0
 *     09       CH7_SRC_GAT_EN   0
 *     08       CH7_DST_SCA_EN   0
 *     07         CH7_STAT_SRC   0
 *     06         CH7_STAT_DST   0
 *  05:03              CH7_STW   0x0
 *  02:00              CH7_DTW   0x0
 * </pre>
 */
#define DMA_COMP_PARAM_6_H_REG    (*(volatile uint32_t *)(0x500013CC))
#define DMA_COMP_PARAM_6_H_ADDR   0x500013CC
#define DMA_COMP_PARAM_6_H_OFFSET 0x000003CC

__INLINE uint32_t dma_comp_param_6_h_get(void)
{
    return DMA_COMP_PARAM_6_H_REG;
}

// field definitions
#define CH7_FIFO_DEPTH_MASK      0x70000000
#define CH7_FIFO_DEPTH_LSB       28
#define CH7_FIFO_DEPTH_WIDTH     0x00000003
#define CH7_SMS_MASK             0x0E000000
#define CH7_SMS_LSB              25
#define CH7_SMS_WIDTH            0x00000003
#define CH7_LMS_MASK             0x01C00000
#define CH7_LMS_LSB              22
#define CH7_LMS_WIDTH            0x00000003
#define CH7_DMS_MASK             0x00380000
#define CH7_DMS_LSB              19
#define CH7_DMS_WIDTH            0x00000003
#define CH7_MAX_MULT_SIZE_MASK   0x00070000
#define CH7_MAX_MULT_SIZE_LSB    16
#define CH7_MAX_MULT_SIZE_WIDTH  0x00000003
#define CH7_FC_MASK              0x0000C000
#define CH7_FC_LSB               14
#define CH7_FC_WIDTH             0x00000002
#define CH7_HC_LLP_BIT           0x00002000
#define CH7_HC_LLP_POS           13
#define CH7_CTL_WB_EN_BIT        0x00001000
#define CH7_CTL_WB_EN_POS        12
#define CH7_MULTI_BLK_EN_BIT     0x00000800
#define CH7_MULTI_BLK_EN_POS     11
#define CH7_LOCK_EN_BIT          0x00000400
#define CH7_LOCK_EN_POS          10
#define CH7_SRC_GAT_EN_BIT       0x00000200
#define CH7_SRC_GAT_EN_POS       9
#define CH7_DST_SCA_EN_BIT       0x00000100
#define CH7_DST_SCA_EN_POS       8
#define CH7_STAT_SRC_BIT         0x00000080
#define CH7_STAT_SRC_POS         7
#define CH7_STAT_DST_BIT         0x00000040
#define CH7_STAT_DST_POS         6
#define CH7_STW_MASK             0x00000038
#define CH7_STW_LSB              3
#define CH7_STW_WIDTH            0x00000003
#define CH7_DTW_MASK             0x00000007
#define CH7_DTW_LSB              0
#define CH7_DTW_WIDTH            0x00000003

#define CH7_FIFO_DEPTH_RST       0x0
#define CH7_SMS_RST              0x0
#define CH7_LMS_RST              0x0
#define CH7_DMS_RST              0x0
#define CH7_MAX_MULT_SIZE_RST    0x0
#define CH7_FC_RST               0x0
#define CH7_HC_LLP_RST           0x0
#define CH7_CTL_WB_EN_RST        0x0
#define CH7_MULTI_BLK_EN_RST     0x0
#define CH7_LOCK_EN_RST          0x0
#define CH7_SRC_GAT_EN_RST       0x0
#define CH7_DST_SCA_EN_RST       0x0
#define CH7_STAT_SRC_RST         0x0
#define CH7_STAT_DST_RST         0x0
#define CH7_STW_RST              0x0
#define CH7_DTW_RST              0x0

__INLINE void dma_comp_param_6_h_unpack(uint8_t* ch7fifodepth, uint8_t* ch7sms, uint8_t* ch7lms, uint8_t* ch7dms, uint8_t* ch7maxmultsize, uint8_t* ch7fc, uint8_t* ch7hcllp, uint8_t* ch7ctlwben, uint8_t* ch7multiblken, uint8_t* ch7locken, uint8_t* ch7srcgaten, uint8_t* ch7dstscaen, uint8_t* ch7statsrc, uint8_t* ch7statdst, uint8_t* ch7stw, uint8_t* ch7dtw)
{
    uint32_t localVal = DMA_COMP_PARAM_6_H_REG;

    *ch7fifodepth = (localVal & 0x70000000) >> 28;
    *ch7sms = (localVal & 0x0E000000) >> 25;
    *ch7lms = (localVal & 0x01C00000) >> 22;
    *ch7dms = (localVal & 0x00380000) >> 19;
    *ch7maxmultsize = (localVal & 0x00070000) >> 16;
    *ch7fc = (localVal & 0x0000C000) >> 14;
    *ch7hcllp = (localVal & 0x00002000) >> 13;
    *ch7ctlwben = (localVal & 0x00001000) >> 12;
    *ch7multiblken = (localVal & 0x00000800) >> 11;
    *ch7locken = (localVal & 0x00000400) >> 10;
    *ch7srcgaten = (localVal & 0x00000200) >> 9;
    *ch7dstscaen = (localVal & 0x00000100) >> 8;
    *ch7statsrc = (localVal & 0x00000080) >> 7;
    *ch7statdst = (localVal & 0x00000040) >> 6;
    *ch7stw = (localVal & 0x00000038) >> 3;
    *ch7dtw = (localVal & 0x00000007) >> 0;
}

__INLINE uint8_t dma_comp_param_6_h__ch7_fifo_depth__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_H_REG;
    return ((localVal & 0x70000000) >> 28);
}

__INLINE uint8_t dma_comp_param_6_h__ch7_sms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_H_REG;
    return ((localVal & 0x0E000000) >> 25);
}

__INLINE uint8_t dma_comp_param_6_h__ch7_lms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_H_REG;
    return ((localVal & 0x01C00000) >> 22);
}

__INLINE uint8_t dma_comp_param_6_h__ch7_dms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_H_REG;
    return ((localVal & 0x00380000) >> 19);
}

__INLINE uint8_t dma_comp_param_6_h__ch7_max_mult_size__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_H_REG;
    return ((localVal & 0x00070000) >> 16);
}

__INLINE uint8_t dma_comp_param_6_h__ch7_fc__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_H_REG;
    return ((localVal & 0x0000C000) >> 14);
}

__INLINE uint8_t dma_comp_param_6_h__ch7_hc_llp__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_H_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE uint8_t dma_comp_param_6_h__ch7_ctl_wb_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_H_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE uint8_t dma_comp_param_6_h__ch7_multi_blk_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_H_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE uint8_t dma_comp_param_6_h__ch7_lock_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_H_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE uint8_t dma_comp_param_6_h__ch7_src_gat_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_H_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE uint8_t dma_comp_param_6_h__ch7_dst_sca_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_H_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE uint8_t dma_comp_param_6_h__ch7_stat_src__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_H_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE uint8_t dma_comp_param_6_h__ch7_stat_dst__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_H_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE uint8_t dma_comp_param_6_h__ch7_stw__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_H_REG;
    return ((localVal & 0x00000038) >> 3);
}

__INLINE uint8_t dma_comp_param_6_h__ch7_dtw__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_6_H_REG;
    return ((localVal & 0x00000007) >> 0);
}

/**
 * @brief DMA_COMP_PARAM_5_L register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  30:28       CH6_FIFO_DEPTH   0x0
 *  27:25              CH6_SMS   0x0
 *  24:22              CH6_LMS   0x0
 *  21:19              CH6_DMS   0x0
 *  18:16    CH6_MAX_MULT_SIZE   0x0
 *  15:14               CH6_FC   0x0
 *     13           CH6_HC_LLP   0
 *     12        CH6_CTL_WB_EN   0
 *     11     CH6_MULTI_BLK_EN   0
 *     10          CH6_LOCK_EN   0
 *     09       CH6_SRC_GAT_EN   0
 *     08       CH6_DST_SCA_EN   0
 *     07         CH6_STAT_SRC   0
 *     06         CH6_STAT_DST   0
 *  05:03              CH6_STW   0x0
 *  02:00              CH6_DTW   0x0
 * </pre>
 */
#define DMA_COMP_PARAM_5_L_REG    (*(volatile uint32_t *)(0x500013D0))
#define DMA_COMP_PARAM_5_L_ADDR   0x500013D0
#define DMA_COMP_PARAM_5_L_OFFSET 0x000003D0

__INLINE uint32_t dma_comp_param_5_l_get(void)
{
    return DMA_COMP_PARAM_5_L_REG;
}

// field definitions
#define CH6_FIFO_DEPTH_MASK      0x70000000
#define CH6_FIFO_DEPTH_LSB       28
#define CH6_FIFO_DEPTH_WIDTH     0x00000003
#define CH6_SMS_MASK             0x0E000000
#define CH6_SMS_LSB              25
#define CH6_SMS_WIDTH            0x00000003
#define CH6_LMS_MASK             0x01C00000
#define CH6_LMS_LSB              22
#define CH6_LMS_WIDTH            0x00000003
#define CH6_DMS_MASK             0x00380000
#define CH6_DMS_LSB              19
#define CH6_DMS_WIDTH            0x00000003
#define CH6_MAX_MULT_SIZE_MASK   0x00070000
#define CH6_MAX_MULT_SIZE_LSB    16
#define CH6_MAX_MULT_SIZE_WIDTH  0x00000003
#define CH6_FC_MASK              0x0000C000
#define CH6_FC_LSB               14
#define CH6_FC_WIDTH             0x00000002
#define CH6_HC_LLP_BIT           0x00002000
#define CH6_HC_LLP_POS           13
#define CH6_CTL_WB_EN_BIT        0x00001000
#define CH6_CTL_WB_EN_POS        12
#define CH6_MULTI_BLK_EN_BIT     0x00000800
#define CH6_MULTI_BLK_EN_POS     11
#define CH6_LOCK_EN_BIT          0x00000400
#define CH6_LOCK_EN_POS          10
#define CH6_SRC_GAT_EN_BIT       0x00000200
#define CH6_SRC_GAT_EN_POS       9
#define CH6_DST_SCA_EN_BIT       0x00000100
#define CH6_DST_SCA_EN_POS       8
#define CH6_STAT_SRC_BIT         0x00000080
#define CH6_STAT_SRC_POS         7
#define CH6_STAT_DST_BIT         0x00000040
#define CH6_STAT_DST_POS         6
#define CH6_STW_MASK             0x00000038
#define CH6_STW_LSB              3
#define CH6_STW_WIDTH            0x00000003
#define CH6_DTW_MASK             0x00000007
#define CH6_DTW_LSB              0
#define CH6_DTW_WIDTH            0x00000003

#define CH6_FIFO_DEPTH_RST       0x0
#define CH6_SMS_RST              0x0
#define CH6_LMS_RST              0x0
#define CH6_DMS_RST              0x0
#define CH6_MAX_MULT_SIZE_RST    0x0
#define CH6_FC_RST               0x0
#define CH6_HC_LLP_RST           0x0
#define CH6_CTL_WB_EN_RST        0x0
#define CH6_MULTI_BLK_EN_RST     0x0
#define CH6_LOCK_EN_RST          0x0
#define CH6_SRC_GAT_EN_RST       0x0
#define CH6_DST_SCA_EN_RST       0x0
#define CH6_STAT_SRC_RST         0x0
#define CH6_STAT_DST_RST         0x0
#define CH6_STW_RST              0x0
#define CH6_DTW_RST              0x0

__INLINE void dma_comp_param_5_l_unpack(uint8_t* ch6fifodepth, uint8_t* ch6sms, uint8_t* ch6lms, uint8_t* ch6dms, uint8_t* ch6maxmultsize, uint8_t* ch6fc, uint8_t* ch6hcllp, uint8_t* ch6ctlwben, uint8_t* ch6multiblken, uint8_t* ch6locken, uint8_t* ch6srcgaten, uint8_t* ch6dstscaen, uint8_t* ch6statsrc, uint8_t* ch6statdst, uint8_t* ch6stw, uint8_t* ch6dtw)
{
    uint32_t localVal = DMA_COMP_PARAM_5_L_REG;

    *ch6fifodepth = (localVal & 0x70000000) >> 28;
    *ch6sms = (localVal & 0x0E000000) >> 25;
    *ch6lms = (localVal & 0x01C00000) >> 22;
    *ch6dms = (localVal & 0x00380000) >> 19;
    *ch6maxmultsize = (localVal & 0x00070000) >> 16;
    *ch6fc = (localVal & 0x0000C000) >> 14;
    *ch6hcllp = (localVal & 0x00002000) >> 13;
    *ch6ctlwben = (localVal & 0x00001000) >> 12;
    *ch6multiblken = (localVal & 0x00000800) >> 11;
    *ch6locken = (localVal & 0x00000400) >> 10;
    *ch6srcgaten = (localVal & 0x00000200) >> 9;
    *ch6dstscaen = (localVal & 0x00000100) >> 8;
    *ch6statsrc = (localVal & 0x00000080) >> 7;
    *ch6statdst = (localVal & 0x00000040) >> 6;
    *ch6stw = (localVal & 0x00000038) >> 3;
    *ch6dtw = (localVal & 0x00000007) >> 0;
}

__INLINE uint8_t dma_comp_param_5_l__ch6_fifo_depth__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_L_REG;
    return ((localVal & 0x70000000) >> 28);
}

__INLINE uint8_t dma_comp_param_5_l__ch6_sms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_L_REG;
    return ((localVal & 0x0E000000) >> 25);
}

__INLINE uint8_t dma_comp_param_5_l__ch6_lms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_L_REG;
    return ((localVal & 0x01C00000) >> 22);
}

__INLINE uint8_t dma_comp_param_5_l__ch6_dms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_L_REG;
    return ((localVal & 0x00380000) >> 19);
}

__INLINE uint8_t dma_comp_param_5_l__ch6_max_mult_size__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_L_REG;
    return ((localVal & 0x00070000) >> 16);
}

__INLINE uint8_t dma_comp_param_5_l__ch6_fc__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_L_REG;
    return ((localVal & 0x0000C000) >> 14);
}

__INLINE uint8_t dma_comp_param_5_l__ch6_hc_llp__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_L_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE uint8_t dma_comp_param_5_l__ch6_ctl_wb_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_L_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE uint8_t dma_comp_param_5_l__ch6_multi_blk_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_L_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE uint8_t dma_comp_param_5_l__ch6_lock_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_L_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE uint8_t dma_comp_param_5_l__ch6_src_gat_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_L_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE uint8_t dma_comp_param_5_l__ch6_dst_sca_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_L_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE uint8_t dma_comp_param_5_l__ch6_stat_src__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_L_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE uint8_t dma_comp_param_5_l__ch6_stat_dst__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_L_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE uint8_t dma_comp_param_5_l__ch6_stw__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_L_REG;
    return ((localVal & 0x00000038) >> 3);
}

__INLINE uint8_t dma_comp_param_5_l__ch6_dtw__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_L_REG;
    return ((localVal & 0x00000007) >> 0);
}

/**
 * @brief DMA_COMP_PARAM_5_H register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  30:28       CH5_FIFO_DEPTH   0x0
 *  27:25              CH5_SMS   0x0
 *  24:22              CH5_LMS   0x0
 *  21:19              CH5_DMS   0x0
 *  18:16    CH5_MAX_MULT_SIZE   0x0
 *  15:14               CH5_FC   0x0
 *     13           CH5_HC_LLP   0
 *     12        CH5_CTL_WB_EN   0
 *     11     CH5_MULTI_BLK_EN   0
 *     10          CH5_LOCK_EN   0
 *     09       CH5_SRC_GAT_EN   0
 *     08       CH5_DST_SCA_EN   0
 *     07         CH5_STAT_SRC   0
 *     06         CH5_STAT_DST   0
 *  05:03              CH5_STW   0x0
 *  02:00              CH5_DTW   0x0
 * </pre>
 */
#define DMA_COMP_PARAM_5_H_REG    (*(volatile uint32_t *)(0x500013D4))
#define DMA_COMP_PARAM_5_H_ADDR   0x500013D4
#define DMA_COMP_PARAM_5_H_OFFSET 0x000003D4

__INLINE uint32_t dma_comp_param_5_h_get(void)
{
    return DMA_COMP_PARAM_5_H_REG;
}

// field definitions
#define CH5_FIFO_DEPTH_MASK      0x70000000
#define CH5_FIFO_DEPTH_LSB       28
#define CH5_FIFO_DEPTH_WIDTH     0x00000003
#define CH5_SMS_MASK             0x0E000000
#define CH5_SMS_LSB              25
#define CH5_SMS_WIDTH            0x00000003
#define CH5_LMS_MASK             0x01C00000
#define CH5_LMS_LSB              22
#define CH5_LMS_WIDTH            0x00000003
#define CH5_DMS_MASK             0x00380000
#define CH5_DMS_LSB              19
#define CH5_DMS_WIDTH            0x00000003
#define CH5_MAX_MULT_SIZE_MASK   0x00070000
#define CH5_MAX_MULT_SIZE_LSB    16
#define CH5_MAX_MULT_SIZE_WIDTH  0x00000003
#define CH5_FC_MASK              0x0000C000
#define CH5_FC_LSB               14
#define CH5_FC_WIDTH             0x00000002
#define CH5_HC_LLP_BIT           0x00002000
#define CH5_HC_LLP_POS           13
#define CH5_CTL_WB_EN_BIT        0x00001000
#define CH5_CTL_WB_EN_POS        12
#define CH5_MULTI_BLK_EN_BIT     0x00000800
#define CH5_MULTI_BLK_EN_POS     11
#define CH5_LOCK_EN_BIT          0x00000400
#define CH5_LOCK_EN_POS          10
#define CH5_SRC_GAT_EN_BIT       0x00000200
#define CH5_SRC_GAT_EN_POS       9
#define CH5_DST_SCA_EN_BIT       0x00000100
#define CH5_DST_SCA_EN_POS       8
#define CH5_STAT_SRC_BIT         0x00000080
#define CH5_STAT_SRC_POS         7
#define CH5_STAT_DST_BIT         0x00000040
#define CH5_STAT_DST_POS         6
#define CH5_STW_MASK             0x00000038
#define CH5_STW_LSB              3
#define CH5_STW_WIDTH            0x00000003
#define CH5_DTW_MASK             0x00000007
#define CH5_DTW_LSB              0
#define CH5_DTW_WIDTH            0x00000003

#define CH5_FIFO_DEPTH_RST       0x0
#define CH5_SMS_RST              0x0
#define CH5_LMS_RST              0x0
#define CH5_DMS_RST              0x0
#define CH5_MAX_MULT_SIZE_RST    0x0
#define CH5_FC_RST               0x0
#define CH5_HC_LLP_RST           0x0
#define CH5_CTL_WB_EN_RST        0x0
#define CH5_MULTI_BLK_EN_RST     0x0
#define CH5_LOCK_EN_RST          0x0
#define CH5_SRC_GAT_EN_RST       0x0
#define CH5_DST_SCA_EN_RST       0x0
#define CH5_STAT_SRC_RST         0x0
#define CH5_STAT_DST_RST         0x0
#define CH5_STW_RST              0x0
#define CH5_DTW_RST              0x0

__INLINE void dma_comp_param_5_h_unpack(uint8_t* ch5fifodepth, uint8_t* ch5sms, uint8_t* ch5lms, uint8_t* ch5dms, uint8_t* ch5maxmultsize, uint8_t* ch5fc, uint8_t* ch5hcllp, uint8_t* ch5ctlwben, uint8_t* ch5multiblken, uint8_t* ch5locken, uint8_t* ch5srcgaten, uint8_t* ch5dstscaen, uint8_t* ch5statsrc, uint8_t* ch5statdst, uint8_t* ch5stw, uint8_t* ch5dtw)
{
    uint32_t localVal = DMA_COMP_PARAM_5_H_REG;

    *ch5fifodepth = (localVal & 0x70000000) >> 28;
    *ch5sms = (localVal & 0x0E000000) >> 25;
    *ch5lms = (localVal & 0x01C00000) >> 22;
    *ch5dms = (localVal & 0x00380000) >> 19;
    *ch5maxmultsize = (localVal & 0x00070000) >> 16;
    *ch5fc = (localVal & 0x0000C000) >> 14;
    *ch5hcllp = (localVal & 0x00002000) >> 13;
    *ch5ctlwben = (localVal & 0x00001000) >> 12;
    *ch5multiblken = (localVal & 0x00000800) >> 11;
    *ch5locken = (localVal & 0x00000400) >> 10;
    *ch5srcgaten = (localVal & 0x00000200) >> 9;
    *ch5dstscaen = (localVal & 0x00000100) >> 8;
    *ch5statsrc = (localVal & 0x00000080) >> 7;
    *ch5statdst = (localVal & 0x00000040) >> 6;
    *ch5stw = (localVal & 0x00000038) >> 3;
    *ch5dtw = (localVal & 0x00000007) >> 0;
}

__INLINE uint8_t dma_comp_param_5_h__ch5_fifo_depth__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_H_REG;
    return ((localVal & 0x70000000) >> 28);
}

__INLINE uint8_t dma_comp_param_5_h__ch5_sms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_H_REG;
    return ((localVal & 0x0E000000) >> 25);
}

__INLINE uint8_t dma_comp_param_5_h__ch5_lms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_H_REG;
    return ((localVal & 0x01C00000) >> 22);
}

__INLINE uint8_t dma_comp_param_5_h__ch5_dms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_H_REG;
    return ((localVal & 0x00380000) >> 19);
}

__INLINE uint8_t dma_comp_param_5_h__ch5_max_mult_size__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_H_REG;
    return ((localVal & 0x00070000) >> 16);
}

__INLINE uint8_t dma_comp_param_5_h__ch5_fc__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_H_REG;
    return ((localVal & 0x0000C000) >> 14);
}

__INLINE uint8_t dma_comp_param_5_h__ch5_hc_llp__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_H_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE uint8_t dma_comp_param_5_h__ch5_ctl_wb_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_H_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE uint8_t dma_comp_param_5_h__ch5_multi_blk_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_H_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE uint8_t dma_comp_param_5_h__ch5_lock_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_H_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE uint8_t dma_comp_param_5_h__ch5_src_gat_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_H_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE uint8_t dma_comp_param_5_h__ch5_dst_sca_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_H_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE uint8_t dma_comp_param_5_h__ch5_stat_src__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_H_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE uint8_t dma_comp_param_5_h__ch5_stat_dst__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_H_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE uint8_t dma_comp_param_5_h__ch5_stw__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_H_REG;
    return ((localVal & 0x00000038) >> 3);
}

__INLINE uint8_t dma_comp_param_5_h__ch5_dtw__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_5_H_REG;
    return ((localVal & 0x00000007) >> 0);
}

/**
 * @brief DMA_COMP_PARAM_4_L register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  30:28       CH4_FIFO_DEPTH   0x0
 *  27:25              CH4_SMS   0x0
 *  24:22              CH4_LMS   0x0
 *  21:19              CH4_DMS   0x0
 *  18:16    CH4_MAX_MULT_SIZE   0x0
 *  15:14               CH4_FC   0x0
 *     13           CH4_HC_LLP   0
 *     12        CH4_CTL_WB_EN   0
 *     11     CH4_MULTI_BLK_EN   0
 *     10          CH4_LOCK_EN   0
 *     09       CH4_SRC_GAT_EN   0
 *     08       CH4_DST_SCA_EN   0
 *     07         CH4_STAT_SRC   0
 *     06         CH4_STAT_DST   0
 *  05:03              CH4_STW   0x0
 *  02:00              CH4_DTW   0x0
 * </pre>
 */
#define DMA_COMP_PARAM_4_L_REG    (*(volatile uint32_t *)(0x500013D8))
#define DMA_COMP_PARAM_4_L_ADDR   0x500013D8
#define DMA_COMP_PARAM_4_L_OFFSET 0x000003D8

__INLINE uint32_t dma_comp_param_4_l_get(void)
{
    return DMA_COMP_PARAM_4_L_REG;
}

// field definitions
#define CH4_FIFO_DEPTH_MASK      0x70000000
#define CH4_FIFO_DEPTH_LSB       28
#define CH4_FIFO_DEPTH_WIDTH     0x00000003
#define CH4_SMS_MASK             0x0E000000
#define CH4_SMS_LSB              25
#define CH4_SMS_WIDTH            0x00000003
#define CH4_LMS_MASK             0x01C00000
#define CH4_LMS_LSB              22
#define CH4_LMS_WIDTH            0x00000003
#define CH4_DMS_MASK             0x00380000
#define CH4_DMS_LSB              19
#define CH4_DMS_WIDTH            0x00000003
#define CH4_MAX_MULT_SIZE_MASK   0x00070000
#define CH4_MAX_MULT_SIZE_LSB    16
#define CH4_MAX_MULT_SIZE_WIDTH  0x00000003
#define CH4_FC_MASK              0x0000C000
#define CH4_FC_LSB               14
#define CH4_FC_WIDTH             0x00000002
#define CH4_HC_LLP_BIT           0x00002000
#define CH4_HC_LLP_POS           13
#define CH4_CTL_WB_EN_BIT        0x00001000
#define CH4_CTL_WB_EN_POS        12
#define CH4_MULTI_BLK_EN_BIT     0x00000800
#define CH4_MULTI_BLK_EN_POS     11
#define CH4_LOCK_EN_BIT          0x00000400
#define CH4_LOCK_EN_POS          10
#define CH4_SRC_GAT_EN_BIT       0x00000200
#define CH4_SRC_GAT_EN_POS       9
#define CH4_DST_SCA_EN_BIT       0x00000100
#define CH4_DST_SCA_EN_POS       8
#define CH4_STAT_SRC_BIT         0x00000080
#define CH4_STAT_SRC_POS         7
#define CH4_STAT_DST_BIT         0x00000040
#define CH4_STAT_DST_POS         6
#define CH4_STW_MASK             0x00000038
#define CH4_STW_LSB              3
#define CH4_STW_WIDTH            0x00000003
#define CH4_DTW_MASK             0x00000007
#define CH4_DTW_LSB              0
#define CH4_DTW_WIDTH            0x00000003

#define CH4_FIFO_DEPTH_RST       0x0
#define CH4_SMS_RST              0x0
#define CH4_LMS_RST              0x0
#define CH4_DMS_RST              0x0
#define CH4_MAX_MULT_SIZE_RST    0x0
#define CH4_FC_RST               0x0
#define CH4_HC_LLP_RST           0x0
#define CH4_CTL_WB_EN_RST        0x0
#define CH4_MULTI_BLK_EN_RST     0x0
#define CH4_LOCK_EN_RST          0x0
#define CH4_SRC_GAT_EN_RST       0x0
#define CH4_DST_SCA_EN_RST       0x0
#define CH4_STAT_SRC_RST         0x0
#define CH4_STAT_DST_RST         0x0
#define CH4_STW_RST              0x0
#define CH4_DTW_RST              0x0

__INLINE void dma_comp_param_4_l_unpack(uint8_t* ch4fifodepth, uint8_t* ch4sms, uint8_t* ch4lms, uint8_t* ch4dms, uint8_t* ch4maxmultsize, uint8_t* ch4fc, uint8_t* ch4hcllp, uint8_t* ch4ctlwben, uint8_t* ch4multiblken, uint8_t* ch4locken, uint8_t* ch4srcgaten, uint8_t* ch4dstscaen, uint8_t* ch4statsrc, uint8_t* ch4statdst, uint8_t* ch4stw, uint8_t* ch4dtw)
{
    uint32_t localVal = DMA_COMP_PARAM_4_L_REG;

    *ch4fifodepth = (localVal & 0x70000000) >> 28;
    *ch4sms = (localVal & 0x0E000000) >> 25;
    *ch4lms = (localVal & 0x01C00000) >> 22;
    *ch4dms = (localVal & 0x00380000) >> 19;
    *ch4maxmultsize = (localVal & 0x00070000) >> 16;
    *ch4fc = (localVal & 0x0000C000) >> 14;
    *ch4hcllp = (localVal & 0x00002000) >> 13;
    *ch4ctlwben = (localVal & 0x00001000) >> 12;
    *ch4multiblken = (localVal & 0x00000800) >> 11;
    *ch4locken = (localVal & 0x00000400) >> 10;
    *ch4srcgaten = (localVal & 0x00000200) >> 9;
    *ch4dstscaen = (localVal & 0x00000100) >> 8;
    *ch4statsrc = (localVal & 0x00000080) >> 7;
    *ch4statdst = (localVal & 0x00000040) >> 6;
    *ch4stw = (localVal & 0x00000038) >> 3;
    *ch4dtw = (localVal & 0x00000007) >> 0;
}

__INLINE uint8_t dma_comp_param_4_l__ch4_fifo_depth__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_L_REG;
    return ((localVal & 0x70000000) >> 28);
}

__INLINE uint8_t dma_comp_param_4_l__ch4_sms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_L_REG;
    return ((localVal & 0x0E000000) >> 25);
}

__INLINE uint8_t dma_comp_param_4_l__ch4_lms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_L_REG;
    return ((localVal & 0x01C00000) >> 22);
}

__INLINE uint8_t dma_comp_param_4_l__ch4_dms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_L_REG;
    return ((localVal & 0x00380000) >> 19);
}

__INLINE uint8_t dma_comp_param_4_l__ch4_max_mult_size__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_L_REG;
    return ((localVal & 0x00070000) >> 16);
}

__INLINE uint8_t dma_comp_param_4_l__ch4_fc__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_L_REG;
    return ((localVal & 0x0000C000) >> 14);
}

__INLINE uint8_t dma_comp_param_4_l__ch4_hc_llp__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_L_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE uint8_t dma_comp_param_4_l__ch4_ctl_wb_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_L_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE uint8_t dma_comp_param_4_l__ch4_multi_blk_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_L_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE uint8_t dma_comp_param_4_l__ch4_lock_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_L_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE uint8_t dma_comp_param_4_l__ch4_src_gat_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_L_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE uint8_t dma_comp_param_4_l__ch4_dst_sca_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_L_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE uint8_t dma_comp_param_4_l__ch4_stat_src__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_L_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE uint8_t dma_comp_param_4_l__ch4_stat_dst__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_L_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE uint8_t dma_comp_param_4_l__ch4_stw__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_L_REG;
    return ((localVal & 0x00000038) >> 3);
}

__INLINE uint8_t dma_comp_param_4_l__ch4_dtw__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_L_REG;
    return ((localVal & 0x00000007) >> 0);
}

/**
 * @brief DMA_COMP_PARAM_4_H register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  30:28       CH3_FIFO_DEPTH   0x0
 *  27:25              CH3_SMS   0x0
 *  24:22              CH3_LMS   0x0
 *  21:19              CH3_DMS   0x0
 *  18:16    CH3_MAX_MULT_SIZE   0x0
 *  15:14               CH3_FC   0x0
 *     13           CH3_HC_LLP   0
 *     12        CH3_CTL_WB_EN   0
 *     11     CH3_MULTI_BLK_EN   0
 *     10          CH3_LOCK_EN   0
 *     09       CH3_SRC_GAT_EN   0
 *     08       CH3_DST_SCA_EN   0
 *     07         CH3_STAT_SRC   0
 *     06         CH3_STAT_DST   0
 *  05:03              CH3_STW   0x0
 *  02:00              CH3_DTW   0x0
 * </pre>
 */
#define DMA_COMP_PARAM_4_H_REG    (*(volatile uint32_t *)(0x500013DC))
#define DMA_COMP_PARAM_4_H_ADDR   0x500013DC
#define DMA_COMP_PARAM_4_H_OFFSET 0x000003DC

__INLINE uint32_t dma_comp_param_4_h_get(void)
{
    return DMA_COMP_PARAM_4_H_REG;
}

// field definitions
#define CH3_FIFO_DEPTH_MASK      0x70000000
#define CH3_FIFO_DEPTH_LSB       28
#define CH3_FIFO_DEPTH_WIDTH     0x00000003
#define CH3_SMS_MASK             0x0E000000
#define CH3_SMS_LSB              25
#define CH3_SMS_WIDTH            0x00000003
#define CH3_LMS_MASK             0x01C00000
#define CH3_LMS_LSB              22
#define CH3_LMS_WIDTH            0x00000003
#define CH3_DMS_MASK             0x00380000
#define CH3_DMS_LSB              19
#define CH3_DMS_WIDTH            0x00000003
#define CH3_MAX_MULT_SIZE_MASK   0x00070000
#define CH3_MAX_MULT_SIZE_LSB    16
#define CH3_MAX_MULT_SIZE_WIDTH  0x00000003
#define CH3_FC_MASK              0x0000C000
#define CH3_FC_LSB               14
#define CH3_FC_WIDTH             0x00000002
#define CH3_HC_LLP_BIT           0x00002000
#define CH3_HC_LLP_POS           13
#define CH3_CTL_WB_EN_BIT        0x00001000
#define CH3_CTL_WB_EN_POS        12
#define CH3_MULTI_BLK_EN_BIT     0x00000800
#define CH3_MULTI_BLK_EN_POS     11
#define CH3_LOCK_EN_BIT          0x00000400
#define CH3_LOCK_EN_POS          10
#define CH3_SRC_GAT_EN_BIT       0x00000200
#define CH3_SRC_GAT_EN_POS       9
#define CH3_DST_SCA_EN_BIT       0x00000100
#define CH3_DST_SCA_EN_POS       8
#define CH3_STAT_SRC_BIT         0x00000080
#define CH3_STAT_SRC_POS         7
#define CH3_STAT_DST_BIT         0x00000040
#define CH3_STAT_DST_POS         6
#define CH3_STW_MASK             0x00000038
#define CH3_STW_LSB              3
#define CH3_STW_WIDTH            0x00000003
#define CH3_DTW_MASK             0x00000007
#define CH3_DTW_LSB              0
#define CH3_DTW_WIDTH            0x00000003

#define CH3_FIFO_DEPTH_RST       0x0
#define CH3_SMS_RST              0x0
#define CH3_LMS_RST              0x0
#define CH3_DMS_RST              0x0
#define CH3_MAX_MULT_SIZE_RST    0x0
#define CH3_FC_RST               0x0
#define CH3_HC_LLP_RST           0x0
#define CH3_CTL_WB_EN_RST        0x0
#define CH3_MULTI_BLK_EN_RST     0x0
#define CH3_LOCK_EN_RST          0x0
#define CH3_SRC_GAT_EN_RST       0x0
#define CH3_DST_SCA_EN_RST       0x0
#define CH3_STAT_SRC_RST         0x0
#define CH3_STAT_DST_RST         0x0
#define CH3_STW_RST              0x0
#define CH3_DTW_RST              0x0

__INLINE void dma_comp_param_4_h_unpack(uint8_t* ch3fifodepth, uint8_t* ch3sms, uint8_t* ch3lms, uint8_t* ch3dms, uint8_t* ch3maxmultsize, uint8_t* ch3fc, uint8_t* ch3hcllp, uint8_t* ch3ctlwben, uint8_t* ch3multiblken, uint8_t* ch3locken, uint8_t* ch3srcgaten, uint8_t* ch3dstscaen, uint8_t* ch3statsrc, uint8_t* ch3statdst, uint8_t* ch3stw, uint8_t* ch3dtw)
{
    uint32_t localVal = DMA_COMP_PARAM_4_H_REG;

    *ch3fifodepth = (localVal & 0x70000000) >> 28;
    *ch3sms = (localVal & 0x0E000000) >> 25;
    *ch3lms = (localVal & 0x01C00000) >> 22;
    *ch3dms = (localVal & 0x00380000) >> 19;
    *ch3maxmultsize = (localVal & 0x00070000) >> 16;
    *ch3fc = (localVal & 0x0000C000) >> 14;
    *ch3hcllp = (localVal & 0x00002000) >> 13;
    *ch3ctlwben = (localVal & 0x00001000) >> 12;
    *ch3multiblken = (localVal & 0x00000800) >> 11;
    *ch3locken = (localVal & 0x00000400) >> 10;
    *ch3srcgaten = (localVal & 0x00000200) >> 9;
    *ch3dstscaen = (localVal & 0x00000100) >> 8;
    *ch3statsrc = (localVal & 0x00000080) >> 7;
    *ch3statdst = (localVal & 0x00000040) >> 6;
    *ch3stw = (localVal & 0x00000038) >> 3;
    *ch3dtw = (localVal & 0x00000007) >> 0;
}

__INLINE uint8_t dma_comp_param_4_h__ch3_fifo_depth__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_H_REG;
    return ((localVal & 0x70000000) >> 28);
}

__INLINE uint8_t dma_comp_param_4_h__ch3_sms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_H_REG;
    return ((localVal & 0x0E000000) >> 25);
}

__INLINE uint8_t dma_comp_param_4_h__ch3_lms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_H_REG;
    return ((localVal & 0x01C00000) >> 22);
}

__INLINE uint8_t dma_comp_param_4_h__ch3_dms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_H_REG;
    return ((localVal & 0x00380000) >> 19);
}

__INLINE uint8_t dma_comp_param_4_h__ch3_max_mult_size__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_H_REG;
    return ((localVal & 0x00070000) >> 16);
}

__INLINE uint8_t dma_comp_param_4_h__ch3_fc__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_H_REG;
    return ((localVal & 0x0000C000) >> 14);
}

__INLINE uint8_t dma_comp_param_4_h__ch3_hc_llp__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_H_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE uint8_t dma_comp_param_4_h__ch3_ctl_wb_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_H_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE uint8_t dma_comp_param_4_h__ch3_multi_blk_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_H_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE uint8_t dma_comp_param_4_h__ch3_lock_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_H_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE uint8_t dma_comp_param_4_h__ch3_src_gat_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_H_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE uint8_t dma_comp_param_4_h__ch3_dst_sca_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_H_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE uint8_t dma_comp_param_4_h__ch3_stat_src__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_H_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE uint8_t dma_comp_param_4_h__ch3_stat_dst__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_H_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE uint8_t dma_comp_param_4_h__ch3_stw__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_H_REG;
    return ((localVal & 0x00000038) >> 3);
}

__INLINE uint8_t dma_comp_param_4_h__ch3_dtw__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_4_H_REG;
    return ((localVal & 0x00000007) >> 0);
}

/**
 * @brief DMA_COMP_PARAM_3_L register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  30:28       CH2_FIFO_DEPTH   0x0
 *  27:25              CH2_SMS   0x0
 *  24:22              CH2_LMS   0x0
 *  21:19              CH2_DMS   0x0
 *  18:16    CH2_MAX_MULT_SIZE   0x0
 *  15:14               CH2_FC   0x0
 *     13           CH2_HC_LLP   0
 *     12        CH2_CTL_WB_EN   0
 *     11     CH2_MULTI_BLK_EN   0
 *     10          CH2_LOCK_EN   0
 *     09       CH2_SRC_GAT_EN   0
 *     08       CH2_DST_SCA_EN   0
 *     07         CH2_STAT_SRC   0
 *     06         CH2_STAT_DST   0
 *  05:03              CH2_STW   0x0
 *  02:00              CH2_DTW   0x0
 * </pre>
 */
#define DMA_COMP_PARAM_3_L_REG    (*(volatile uint32_t *)(0x500013E0))
#define DMA_COMP_PARAM_3_L_ADDR   0x500013E0
#define DMA_COMP_PARAM_3_L_OFFSET 0x000003E0

__INLINE uint32_t dma_comp_param_3_l_get(void)
{
    return DMA_COMP_PARAM_3_L_REG;
}

// field definitions
#define CH2_FIFO_DEPTH_MASK      0x70000000
#define CH2_FIFO_DEPTH_LSB       28
#define CH2_FIFO_DEPTH_WIDTH     0x00000003
#define CH2_SMS_MASK             0x0E000000
#define CH2_SMS_LSB              25
#define CH2_SMS_WIDTH            0x00000003
#define CH2_LMS_MASK             0x01C00000
#define CH2_LMS_LSB              22
#define CH2_LMS_WIDTH            0x00000003
#define CH2_DMS_MASK             0x00380000
#define CH2_DMS_LSB              19
#define CH2_DMS_WIDTH            0x00000003
#define CH2_MAX_MULT_SIZE_MASK   0x00070000
#define CH2_MAX_MULT_SIZE_LSB    16
#define CH2_MAX_MULT_SIZE_WIDTH  0x00000003
#define CH2_FC_MASK              0x0000C000
#define CH2_FC_LSB               14
#define CH2_FC_WIDTH             0x00000002
#define CH2_HC_LLP_BIT           0x00002000
#define CH2_HC_LLP_POS           13
#define CH2_CTL_WB_EN_BIT        0x00001000
#define CH2_CTL_WB_EN_POS        12
#define CH2_MULTI_BLK_EN_BIT     0x00000800
#define CH2_MULTI_BLK_EN_POS     11
#define CH2_LOCK_EN_BIT          0x00000400
#define CH2_LOCK_EN_POS          10
#define CH2_SRC_GAT_EN_BIT       0x00000200
#define CH2_SRC_GAT_EN_POS       9
#define CH2_DST_SCA_EN_BIT       0x00000100
#define CH2_DST_SCA_EN_POS       8
#define CH2_STAT_SRC_BIT         0x00000080
#define CH2_STAT_SRC_POS         7
#define CH2_STAT_DST_BIT         0x00000040
#define CH2_STAT_DST_POS         6
#define CH2_STW_MASK             0x00000038
#define CH2_STW_LSB              3
#define CH2_STW_WIDTH            0x00000003
#define CH2_DTW_MASK             0x00000007
#define CH2_DTW_LSB              0
#define CH2_DTW_WIDTH            0x00000003

#define CH2_FIFO_DEPTH_RST       0x0
#define CH2_SMS_RST              0x0
#define CH2_LMS_RST              0x0
#define CH2_DMS_RST              0x0
#define CH2_MAX_MULT_SIZE_RST    0x0
#define CH2_FC_RST               0x0
#define CH2_HC_LLP_RST           0x0
#define CH2_CTL_WB_EN_RST        0x0
#define CH2_MULTI_BLK_EN_RST     0x0
#define CH2_LOCK_EN_RST          0x0
#define CH2_SRC_GAT_EN_RST       0x0
#define CH2_DST_SCA_EN_RST       0x0
#define CH2_STAT_SRC_RST         0x0
#define CH2_STAT_DST_RST         0x0
#define CH2_STW_RST              0x0
#define CH2_DTW_RST              0x0

__INLINE void dma_comp_param_3_l_unpack(uint8_t* ch2fifodepth, uint8_t* ch2sms, uint8_t* ch2lms, uint8_t* ch2dms, uint8_t* ch2maxmultsize, uint8_t* ch2fc, uint8_t* ch2hcllp, uint8_t* ch2ctlwben, uint8_t* ch2multiblken, uint8_t* ch2locken, uint8_t* ch2srcgaten, uint8_t* ch2dstscaen, uint8_t* ch2statsrc, uint8_t* ch2statdst, uint8_t* ch2stw, uint8_t* ch2dtw)
{
    uint32_t localVal = DMA_COMP_PARAM_3_L_REG;

    *ch2fifodepth = (localVal & 0x70000000) >> 28;
    *ch2sms = (localVal & 0x0E000000) >> 25;
    *ch2lms = (localVal & 0x01C00000) >> 22;
    *ch2dms = (localVal & 0x00380000) >> 19;
    *ch2maxmultsize = (localVal & 0x00070000) >> 16;
    *ch2fc = (localVal & 0x0000C000) >> 14;
    *ch2hcllp = (localVal & 0x00002000) >> 13;
    *ch2ctlwben = (localVal & 0x00001000) >> 12;
    *ch2multiblken = (localVal & 0x00000800) >> 11;
    *ch2locken = (localVal & 0x00000400) >> 10;
    *ch2srcgaten = (localVal & 0x00000200) >> 9;
    *ch2dstscaen = (localVal & 0x00000100) >> 8;
    *ch2statsrc = (localVal & 0x00000080) >> 7;
    *ch2statdst = (localVal & 0x00000040) >> 6;
    *ch2stw = (localVal & 0x00000038) >> 3;
    *ch2dtw = (localVal & 0x00000007) >> 0;
}

__INLINE uint8_t dma_comp_param_3_l__ch2_fifo_depth__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_L_REG;
    return ((localVal & 0x70000000) >> 28);
}

__INLINE uint8_t dma_comp_param_3_l__ch2_sms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_L_REG;
    return ((localVal & 0x0E000000) >> 25);
}

__INLINE uint8_t dma_comp_param_3_l__ch2_lms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_L_REG;
    return ((localVal & 0x01C00000) >> 22);
}

__INLINE uint8_t dma_comp_param_3_l__ch2_dms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_L_REG;
    return ((localVal & 0x00380000) >> 19);
}

__INLINE uint8_t dma_comp_param_3_l__ch2_max_mult_size__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_L_REG;
    return ((localVal & 0x00070000) >> 16);
}

__INLINE uint8_t dma_comp_param_3_l__ch2_fc__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_L_REG;
    return ((localVal & 0x0000C000) >> 14);
}

__INLINE uint8_t dma_comp_param_3_l__ch2_hc_llp__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_L_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE uint8_t dma_comp_param_3_l__ch2_ctl_wb_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_L_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE uint8_t dma_comp_param_3_l__ch2_multi_blk_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_L_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE uint8_t dma_comp_param_3_l__ch2_lock_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_L_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE uint8_t dma_comp_param_3_l__ch2_src_gat_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_L_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE uint8_t dma_comp_param_3_l__ch2_dst_sca_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_L_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE uint8_t dma_comp_param_3_l__ch2_stat_src__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_L_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE uint8_t dma_comp_param_3_l__ch2_stat_dst__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_L_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE uint8_t dma_comp_param_3_l__ch2_stw__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_L_REG;
    return ((localVal & 0x00000038) >> 3);
}

__INLINE uint8_t dma_comp_param_3_l__ch2_dtw__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_L_REG;
    return ((localVal & 0x00000007) >> 0);
}

/**
 * @brief DMA_COMP_PARAM_3_H register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  30:28       CH1_FIFO_DEPTH   0x0
 *  27:25              CH1_SMS   0x0
 *  24:22              CH1_LMS   0x0
 *  21:19              CH1_DMS   0x0
 *  18:16    CH1_MAX_MULT_SIZE   0x0
 *  15:14               CH1_FC   0x0
 *     13           CH1_HC_LLP   0
 *     12        CH1_CTL_WB_EN   0
 *     11     CH1_MULTI_BLK_EN   0
 *     10          CH1_LOCK_EN   0
 *     09       CH1_SRC_GAT_EN   0
 *     08       CH1_DST_SCA_EN   0
 *     07         CH1_STAT_SRC   0
 *     06         CH1_STAT_DST   0
 *  05:03              CH1_STW   0x0
 *  02:00              CH1_DTW   0x0
 * </pre>
 */
#define DMA_COMP_PARAM_3_H_REG    (*(volatile uint32_t *)(0x500013E4))
#define DMA_COMP_PARAM_3_H_ADDR   0x500013E4
#define DMA_COMP_PARAM_3_H_OFFSET 0x000003E4

__INLINE uint32_t dma_comp_param_3_h_get(void)
{
    return DMA_COMP_PARAM_3_H_REG;
}

// field definitions
#define CH1_FIFO_DEPTH_MASK      0x70000000
#define CH1_FIFO_DEPTH_LSB       28
#define CH1_FIFO_DEPTH_WIDTH     0x00000003
#define CH1_SMS_MASK             0x0E000000
#define CH1_SMS_LSB              25
#define CH1_SMS_WIDTH            0x00000003
#define CH1_LMS_MASK             0x01C00000
#define CH1_LMS_LSB              22
#define CH1_LMS_WIDTH            0x00000003
#define CH1_DMS_MASK             0x00380000
#define CH1_DMS_LSB              19
#define CH1_DMS_WIDTH            0x00000003
#define CH1_MAX_MULT_SIZE_MASK   0x00070000
#define CH1_MAX_MULT_SIZE_LSB    16
#define CH1_MAX_MULT_SIZE_WIDTH  0x00000003
#define CH1_FC_MASK              0x0000C000
#define CH1_FC_LSB               14
#define CH1_FC_WIDTH             0x00000002
#define CH1_HC_LLP_BIT           0x00002000
#define CH1_HC_LLP_POS           13
#define CH1_CTL_WB_EN_BIT        0x00001000
#define CH1_CTL_WB_EN_POS        12
#define CH1_MULTI_BLK_EN_BIT     0x00000800
#define CH1_MULTI_BLK_EN_POS     11
#define CH1_LOCK_EN_BIT          0x00000400
#define CH1_LOCK_EN_POS          10
#define CH1_SRC_GAT_EN_BIT       0x00000200
#define CH1_SRC_GAT_EN_POS       9
#define CH1_DST_SCA_EN_BIT       0x00000100
#define CH1_DST_SCA_EN_POS       8
#define CH1_STAT_SRC_BIT         0x00000080
#define CH1_STAT_SRC_POS         7
#define CH1_STAT_DST_BIT         0x00000040
#define CH1_STAT_DST_POS         6
#define CH1_STW_MASK             0x00000038
#define CH1_STW_LSB              3
#define CH1_STW_WIDTH            0x00000003
#define CH1_DTW_MASK             0x00000007
#define CH1_DTW_LSB              0
#define CH1_DTW_WIDTH            0x00000003

#define CH1_FIFO_DEPTH_RST       0x0
#define CH1_SMS_RST              0x0
#define CH1_LMS_RST              0x0
#define CH1_DMS_RST              0x0
#define CH1_MAX_MULT_SIZE_RST    0x0
#define CH1_FC_RST               0x0
#define CH1_HC_LLP_RST           0x0
#define CH1_CTL_WB_EN_RST        0x0
#define CH1_MULTI_BLK_EN_RST     0x0
#define CH1_LOCK_EN_RST          0x0
#define CH1_SRC_GAT_EN_RST       0x0
#define CH1_DST_SCA_EN_RST       0x0
#define CH1_STAT_SRC_RST         0x0
#define CH1_STAT_DST_RST         0x0
#define CH1_STW_RST              0x0
#define CH1_DTW_RST              0x0

__INLINE void dma_comp_param_3_h_unpack(uint8_t* ch1fifodepth, uint8_t* ch1sms, uint8_t* ch1lms, uint8_t* ch1dms, uint8_t* ch1maxmultsize, uint8_t* ch1fc, uint8_t* ch1hcllp, uint8_t* ch1ctlwben, uint8_t* ch1multiblken, uint8_t* ch1locken, uint8_t* ch1srcgaten, uint8_t* ch1dstscaen, uint8_t* ch1statsrc, uint8_t* ch1statdst, uint8_t* ch1stw, uint8_t* ch1dtw)
{
    uint32_t localVal = DMA_COMP_PARAM_3_H_REG;

    *ch1fifodepth = (localVal & 0x70000000) >> 28;
    *ch1sms = (localVal & 0x0E000000) >> 25;
    *ch1lms = (localVal & 0x01C00000) >> 22;
    *ch1dms = (localVal & 0x00380000) >> 19;
    *ch1maxmultsize = (localVal & 0x00070000) >> 16;
    *ch1fc = (localVal & 0x0000C000) >> 14;
    *ch1hcllp = (localVal & 0x00002000) >> 13;
    *ch1ctlwben = (localVal & 0x00001000) >> 12;
    *ch1multiblken = (localVal & 0x00000800) >> 11;
    *ch1locken = (localVal & 0x00000400) >> 10;
    *ch1srcgaten = (localVal & 0x00000200) >> 9;
    *ch1dstscaen = (localVal & 0x00000100) >> 8;
    *ch1statsrc = (localVal & 0x00000080) >> 7;
    *ch1statdst = (localVal & 0x00000040) >> 6;
    *ch1stw = (localVal & 0x00000038) >> 3;
    *ch1dtw = (localVal & 0x00000007) >> 0;
}

__INLINE uint8_t dma_comp_param_3_h__ch1_fifo_depth__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_H_REG;
    return ((localVal & 0x70000000) >> 28);
}

__INLINE uint8_t dma_comp_param_3_h__ch1_sms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_H_REG;
    return ((localVal & 0x0E000000) >> 25);
}

__INLINE uint8_t dma_comp_param_3_h__ch1_lms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_H_REG;
    return ((localVal & 0x01C00000) >> 22);
}

__INLINE uint8_t dma_comp_param_3_h__ch1_dms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_H_REG;
    return ((localVal & 0x00380000) >> 19);
}

__INLINE uint8_t dma_comp_param_3_h__ch1_max_mult_size__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_H_REG;
    return ((localVal & 0x00070000) >> 16);
}

__INLINE uint8_t dma_comp_param_3_h__ch1_fc__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_H_REG;
    return ((localVal & 0x0000C000) >> 14);
}

__INLINE uint8_t dma_comp_param_3_h__ch1_hc_llp__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_H_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE uint8_t dma_comp_param_3_h__ch1_ctl_wb_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_H_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE uint8_t dma_comp_param_3_h__ch1_multi_blk_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_H_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE uint8_t dma_comp_param_3_h__ch1_lock_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_H_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE uint8_t dma_comp_param_3_h__ch1_src_gat_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_H_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE uint8_t dma_comp_param_3_h__ch1_dst_sca_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_H_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE uint8_t dma_comp_param_3_h__ch1_stat_src__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_H_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE uint8_t dma_comp_param_3_h__ch1_stat_dst__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_H_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE uint8_t dma_comp_param_3_h__ch1_stw__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_H_REG;
    return ((localVal & 0x00000038) >> 3);
}

__INLINE uint8_t dma_comp_param_3_h__ch1_dtw__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_3_H_REG;
    return ((localVal & 0x00000007) >> 0);
}

/**
 * @brief DMA_COMP_PARAM_2_L register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  30:28       CH0_FIFO_DEPTH   0x0
 *  27:25              CH0_SMS   0x0
 *  24:22              CH0_LMS   0x0
 *  21:19              CH0_DMS   0x0
 *  18:16    CH0_MAX_MULT_SIZE   0x0
 *  15:14               CH0_FC   0x0
 *     13           CH0_HC_LLP   0
 *     12        CH0_CTL_WB_EN   0
 *     11     CH0_MULTI_BLK_EN   0
 *     10          CH0_LOCK_EN   0
 *     09       CH0_SRC_GAT_EN   0
 *     08       CH0_DST_SCA_EN   0
 *     07         CH0_STAT_SRC   0
 *     06         CH0_STAT_DST   0
 *  05:03              CH0_STW   0x0
 *  02:00              CH0_DTW   0x0
 * </pre>
 */
#define DMA_COMP_PARAM_2_L_REG    (*(volatile uint32_t *)(0x500013E8))
#define DMA_COMP_PARAM_2_L_ADDR   0x500013E8
#define DMA_COMP_PARAM_2_L_OFFSET 0x000003E8

__INLINE uint32_t dma_comp_param_2_l_get(void)
{
    return DMA_COMP_PARAM_2_L_REG;
}

// field definitions
#define CH0_FIFO_DEPTH_MASK      0x70000000
#define CH0_FIFO_DEPTH_LSB       28
#define CH0_FIFO_DEPTH_WIDTH     0x00000003
#define CH0_SMS_MASK             0x0E000000
#define CH0_SMS_LSB              25
#define CH0_SMS_WIDTH            0x00000003
#define CH0_LMS_MASK             0x01C00000
#define CH0_LMS_LSB              22
#define CH0_LMS_WIDTH            0x00000003
#define CH0_DMS_MASK             0x00380000
#define CH0_DMS_LSB              19
#define CH0_DMS_WIDTH            0x00000003
#define CH0_MAX_MULT_SIZE_MASK   0x00070000
#define CH0_MAX_MULT_SIZE_LSB    16
#define CH0_MAX_MULT_SIZE_WIDTH  0x00000003
#define CH0_FC_MASK              0x0000C000
#define CH0_FC_LSB               14
#define CH0_FC_WIDTH             0x00000002
#define CH0_HC_LLP_BIT           0x00002000
#define CH0_HC_LLP_POS           13
#define CH0_CTL_WB_EN_BIT        0x00001000
#define CH0_CTL_WB_EN_POS        12
#define CH0_MULTI_BLK_EN_BIT     0x00000800
#define CH0_MULTI_BLK_EN_POS     11
#define CH0_LOCK_EN_BIT          0x00000400
#define CH0_LOCK_EN_POS          10
#define CH0_SRC_GAT_EN_BIT       0x00000200
#define CH0_SRC_GAT_EN_POS       9
#define CH0_DST_SCA_EN_BIT       0x00000100
#define CH0_DST_SCA_EN_POS       8
#define CH0_STAT_SRC_BIT         0x00000080
#define CH0_STAT_SRC_POS         7
#define CH0_STAT_DST_BIT         0x00000040
#define CH0_STAT_DST_POS         6
#define CH0_STW_MASK             0x00000038
#define CH0_STW_LSB              3
#define CH0_STW_WIDTH            0x00000003
#define CH0_DTW_MASK             0x00000007
#define CH0_DTW_LSB              0
#define CH0_DTW_WIDTH            0x00000003

#define CH0_FIFO_DEPTH_RST       0x0
#define CH0_SMS_RST              0x0
#define CH0_LMS_RST              0x0
#define CH0_DMS_RST              0x0
#define CH0_MAX_MULT_SIZE_RST    0x0
#define CH0_FC_RST               0x0
#define CH0_HC_LLP_RST           0x0
#define CH0_CTL_WB_EN_RST        0x0
#define CH0_MULTI_BLK_EN_RST     0x0
#define CH0_LOCK_EN_RST          0x0
#define CH0_SRC_GAT_EN_RST       0x0
#define CH0_DST_SCA_EN_RST       0x0
#define CH0_STAT_SRC_RST         0x0
#define CH0_STAT_DST_RST         0x0
#define CH0_STW_RST              0x0
#define CH0_DTW_RST              0x0

__INLINE void dma_comp_param_2_l_unpack(uint8_t* ch0fifodepth, uint8_t* ch0sms, uint8_t* ch0lms, uint8_t* ch0dms, uint8_t* ch0maxmultsize, uint8_t* ch0fc, uint8_t* ch0hcllp, uint8_t* ch0ctlwben, uint8_t* ch0multiblken, uint8_t* ch0locken, uint8_t* ch0srcgaten, uint8_t* ch0dstscaen, uint8_t* ch0statsrc, uint8_t* ch0statdst, uint8_t* ch0stw, uint8_t* ch0dtw)
{
    uint32_t localVal = DMA_COMP_PARAM_2_L_REG;

    *ch0fifodepth = (localVal & 0x70000000) >> 28;
    *ch0sms = (localVal & 0x0E000000) >> 25;
    *ch0lms = (localVal & 0x01C00000) >> 22;
    *ch0dms = (localVal & 0x00380000) >> 19;
    *ch0maxmultsize = (localVal & 0x00070000) >> 16;
    *ch0fc = (localVal & 0x0000C000) >> 14;
    *ch0hcllp = (localVal & 0x00002000) >> 13;
    *ch0ctlwben = (localVal & 0x00001000) >> 12;
    *ch0multiblken = (localVal & 0x00000800) >> 11;
    *ch0locken = (localVal & 0x00000400) >> 10;
    *ch0srcgaten = (localVal & 0x00000200) >> 9;
    *ch0dstscaen = (localVal & 0x00000100) >> 8;
    *ch0statsrc = (localVal & 0x00000080) >> 7;
    *ch0statdst = (localVal & 0x00000040) >> 6;
    *ch0stw = (localVal & 0x00000038) >> 3;
    *ch0dtw = (localVal & 0x00000007) >> 0;
}

__INLINE uint8_t dma_comp_param_2_l__ch0_fifo_depth__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_L_REG;
    return ((localVal & 0x70000000) >> 28);
}

__INLINE uint8_t dma_comp_param_2_l__ch0_sms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_L_REG;
    return ((localVal & 0x0E000000) >> 25);
}

__INLINE uint8_t dma_comp_param_2_l__ch0_lms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_L_REG;
    return ((localVal & 0x01C00000) >> 22);
}

__INLINE uint8_t dma_comp_param_2_l__ch0_dms__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_L_REG;
    return ((localVal & 0x00380000) >> 19);
}

__INLINE uint8_t dma_comp_param_2_l__ch0_max_mult_size__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_L_REG;
    return ((localVal & 0x00070000) >> 16);
}

__INLINE uint8_t dma_comp_param_2_l__ch0_fc__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_L_REG;
    return ((localVal & 0x0000C000) >> 14);
}

__INLINE uint8_t dma_comp_param_2_l__ch0_hc_llp__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_L_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE uint8_t dma_comp_param_2_l__ch0_ctl_wb_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_L_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE uint8_t dma_comp_param_2_l__ch0_multi_blk_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_L_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE uint8_t dma_comp_param_2_l__ch0_lock_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_L_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE uint8_t dma_comp_param_2_l__ch0_src_gat_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_L_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE uint8_t dma_comp_param_2_l__ch0_dst_sca_en__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_L_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE uint8_t dma_comp_param_2_l__ch0_stat_src__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_L_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE uint8_t dma_comp_param_2_l__ch0_stat_dst__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_L_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE uint8_t dma_comp_param_2_l__ch0_stw__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_L_REG;
    return ((localVal & 0x00000038) >> 3);
}

__INLINE uint8_t dma_comp_param_2_l__ch0_dtw__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_L_REG;
    return ((localVal & 0x00000007) >> 0);
}

/**
 * @brief DMA_COMP_PARAM_2_H register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:28   CH7_MULTI_BLK_TYPE   0x0
 *  27:24   CH6_MULTI_BLK_TYPE   0x0
 *  23:20   CH5_MULTI_BLK_TYPE   0x0
 *  19:16   CH4_MULTI_BLK_TYPE   0x0
 *  15:12   CH3_MULTI_BLK_TYPE   0x0
 *  11:08   CH2_MULTI_BLK_TYPE   0x0
 *  07:04   CH1_MULTI_BLK_TYPE   0x0
 *  03:00   CH0_MULTI_BLK_TYPE   0x0
 * </pre>
 */
#define DMA_COMP_PARAM_2_H_REG    (*(volatile uint32_t *)(0x500013EC))
#define DMA_COMP_PARAM_2_H_ADDR   0x500013EC
#define DMA_COMP_PARAM_2_H_OFFSET 0x000003EC

__INLINE uint32_t dma_comp_param_2_h_get(void)
{
    return DMA_COMP_PARAM_2_H_REG;
}

// field definitions
#define CH7_MULTI_BLK_TYPE_MASK   0xF0000000
#define CH7_MULTI_BLK_TYPE_LSB    28
#define CH7_MULTI_BLK_TYPE_WIDTH  0x00000004
#define CH6_MULTI_BLK_TYPE_MASK   0x0F000000
#define CH6_MULTI_BLK_TYPE_LSB    24
#define CH6_MULTI_BLK_TYPE_WIDTH  0x00000004
#define CH5_MULTI_BLK_TYPE_MASK   0x00F00000
#define CH5_MULTI_BLK_TYPE_LSB    20
#define CH5_MULTI_BLK_TYPE_WIDTH  0x00000004
#define CH4_MULTI_BLK_TYPE_MASK   0x000F0000
#define CH4_MULTI_BLK_TYPE_LSB    16
#define CH4_MULTI_BLK_TYPE_WIDTH  0x00000004
#define CH3_MULTI_BLK_TYPE_MASK   0x0000F000
#define CH3_MULTI_BLK_TYPE_LSB    12
#define CH3_MULTI_BLK_TYPE_WIDTH  0x00000004
#define CH2_MULTI_BLK_TYPE_MASK   0x00000F00
#define CH2_MULTI_BLK_TYPE_LSB    8
#define CH2_MULTI_BLK_TYPE_WIDTH  0x00000004
#define CH1_MULTI_BLK_TYPE_MASK   0x000000F0
#define CH1_MULTI_BLK_TYPE_LSB    4
#define CH1_MULTI_BLK_TYPE_WIDTH  0x00000004
#define CH0_MULTI_BLK_TYPE_MASK   0x0000000F
#define CH0_MULTI_BLK_TYPE_LSB    0
#define CH0_MULTI_BLK_TYPE_WIDTH  0x00000004

#define CH7_MULTI_BLK_TYPE_RST    0x0
#define CH6_MULTI_BLK_TYPE_RST    0x0
#define CH5_MULTI_BLK_TYPE_RST    0x0
#define CH4_MULTI_BLK_TYPE_RST    0x0
#define CH3_MULTI_BLK_TYPE_RST    0x0
#define CH2_MULTI_BLK_TYPE_RST    0x0
#define CH1_MULTI_BLK_TYPE_RST    0x0
#define CH0_MULTI_BLK_TYPE_RST    0x0

__INLINE void dma_comp_param_2_h_unpack(uint8_t* ch7multiblktype, uint8_t* ch6multiblktype, uint8_t* ch5multiblktype, uint8_t* ch4multiblktype, uint8_t* ch3multiblktype, uint8_t* ch2multiblktype, uint8_t* ch1multiblktype, uint8_t* ch0multiblktype)
{
    uint32_t localVal = DMA_COMP_PARAM_2_H_REG;

    *ch7multiblktype = (localVal & 0xF0000000) >> 28;
    *ch6multiblktype = (localVal & 0x0F000000) >> 24;
    *ch5multiblktype = (localVal & 0x00F00000) >> 20;
    *ch4multiblktype = (localVal & 0x000F0000) >> 16;
    *ch3multiblktype = (localVal & 0x0000F000) >> 12;
    *ch2multiblktype = (localVal & 0x00000F00) >> 8;
    *ch1multiblktype = (localVal & 0x000000F0) >> 4;
    *ch0multiblktype = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t dma_comp_param_2_h__ch7_multi_blk_type__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_H_REG;
    return ((localVal & 0xF0000000) >> 28);
}

__INLINE uint8_t dma_comp_param_2_h__ch6_multi_blk_type__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_H_REG;
    return ((localVal & 0x0F000000) >> 24);
}

__INLINE uint8_t dma_comp_param_2_h__ch5_multi_blk_type__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_H_REG;
    return ((localVal & 0x00F00000) >> 20);
}

__INLINE uint8_t dma_comp_param_2_h__ch4_multi_blk_type__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_H_REG;
    return ((localVal & 0x000F0000) >> 16);
}

__INLINE uint8_t dma_comp_param_2_h__ch3_multi_blk_type__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_H_REG;
    return ((localVal & 0x0000F000) >> 12);
}

__INLINE uint8_t dma_comp_param_2_h__ch2_multi_blk_type__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_H_REG;
    return ((localVal & 0x00000F00) >> 8);
}

__INLINE uint8_t dma_comp_param_2_h__ch1_multi_blk_type__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_H_REG;
    return ((localVal & 0x000000F0) >> 4);
}

__INLINE uint8_t dma_comp_param_2_h__ch0_multi_blk_type__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_2_H_REG;
    return ((localVal & 0x0000000F) >> 0);
}

/**
 * @brief DMA_COMP_PARAM_1_L register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:28     CH7_MAX_BLK_SIZE   0x0
 *  27:24     CH6_MAX_BLK_SIZE   0x0
 *  23:20     CH5_MAX_BLK_SIZE   0x0
 *  19:16     CH4_MAX_BLK_SIZE   0x0
 *  15:12     CH3_MAX_BLK_SIZE   0x0
 *  11:08     CH2_MAX_BLK_SIZE   0x0
 *  07:04     CH1_MAX_BLK_SIZE   0x0
 *  03:00     CH0_MAX_BLK_SIZE   0x0
 * </pre>
 */
#define DMA_COMP_PARAM_1_L_REG    (*(volatile uint32_t *)(0x500013F0))
#define DMA_COMP_PARAM_1_L_ADDR   0x500013F0
#define DMA_COMP_PARAM_1_L_OFFSET 0x000003F0

__INLINE uint32_t dma_comp_param_1_l_get(void)
{
    return DMA_COMP_PARAM_1_L_REG;
}

// field definitions
#define CH7_MAX_BLK_SIZE_MASK   0xF0000000
#define CH7_MAX_BLK_SIZE_LSB    28
#define CH7_MAX_BLK_SIZE_WIDTH  0x00000004
#define CH6_MAX_BLK_SIZE_MASK   0x0F000000
#define CH6_MAX_BLK_SIZE_LSB    24
#define CH6_MAX_BLK_SIZE_WIDTH  0x00000004
#define CH5_MAX_BLK_SIZE_MASK   0x00F00000
#define CH5_MAX_BLK_SIZE_LSB    20
#define CH5_MAX_BLK_SIZE_WIDTH  0x00000004
#define CH4_MAX_BLK_SIZE_MASK   0x000F0000
#define CH4_MAX_BLK_SIZE_LSB    16
#define CH4_MAX_BLK_SIZE_WIDTH  0x00000004
#define CH3_MAX_BLK_SIZE_MASK   0x0000F000
#define CH3_MAX_BLK_SIZE_LSB    12
#define CH3_MAX_BLK_SIZE_WIDTH  0x00000004
#define CH2_MAX_BLK_SIZE_MASK   0x00000F00
#define CH2_MAX_BLK_SIZE_LSB    8
#define CH2_MAX_BLK_SIZE_WIDTH  0x00000004
#define CH1_MAX_BLK_SIZE_MASK   0x000000F0
#define CH1_MAX_BLK_SIZE_LSB    4
#define CH1_MAX_BLK_SIZE_WIDTH  0x00000004
#define CH0_MAX_BLK_SIZE_MASK   0x0000000F
#define CH0_MAX_BLK_SIZE_LSB    0
#define CH0_MAX_BLK_SIZE_WIDTH  0x00000004

#define CH7_MAX_BLK_SIZE_RST    0x0
#define CH6_MAX_BLK_SIZE_RST    0x0
#define CH5_MAX_BLK_SIZE_RST    0x0
#define CH4_MAX_BLK_SIZE_RST    0x0
#define CH3_MAX_BLK_SIZE_RST    0x0
#define CH2_MAX_BLK_SIZE_RST    0x0
#define CH1_MAX_BLK_SIZE_RST    0x0
#define CH0_MAX_BLK_SIZE_RST    0x0

__INLINE void dma_comp_param_1_l_unpack(uint8_t* ch7maxblksize, uint8_t* ch6maxblksize, uint8_t* ch5maxblksize, uint8_t* ch4maxblksize, uint8_t* ch3maxblksize, uint8_t* ch2maxblksize, uint8_t* ch1maxblksize, uint8_t* ch0maxblksize)
{
    uint32_t localVal = DMA_COMP_PARAM_1_L_REG;

    *ch7maxblksize = (localVal & 0xF0000000) >> 28;
    *ch6maxblksize = (localVal & 0x0F000000) >> 24;
    *ch5maxblksize = (localVal & 0x00F00000) >> 20;
    *ch4maxblksize = (localVal & 0x000F0000) >> 16;
    *ch3maxblksize = (localVal & 0x0000F000) >> 12;
    *ch2maxblksize = (localVal & 0x00000F00) >> 8;
    *ch1maxblksize = (localVal & 0x000000F0) >> 4;
    *ch0maxblksize = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t dma_comp_param_1_l__ch7_max_blk_size__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_L_REG;
    return ((localVal & 0xF0000000) >> 28);
}

__INLINE uint8_t dma_comp_param_1_l__ch6_max_blk_size__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_L_REG;
    return ((localVal & 0x0F000000) >> 24);
}

__INLINE uint8_t dma_comp_param_1_l__ch5_max_blk_size__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_L_REG;
    return ((localVal & 0x00F00000) >> 20);
}

__INLINE uint8_t dma_comp_param_1_l__ch4_max_blk_size__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_L_REG;
    return ((localVal & 0x000F0000) >> 16);
}

__INLINE uint8_t dma_comp_param_1_l__ch3_max_blk_size__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_L_REG;
    return ((localVal & 0x0000F000) >> 12);
}

__INLINE uint8_t dma_comp_param_1_l__ch2_max_blk_size__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_L_REG;
    return ((localVal & 0x00000F00) >> 8);
}

__INLINE uint8_t dma_comp_param_1_l__ch1_max_blk_size__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_L_REG;
    return ((localVal & 0x000000F0) >> 4);
}

__INLINE uint8_t dma_comp_param_1_l__ch0_max_blk_size__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_L_REG;
    return ((localVal & 0x0000000F) >> 0);
}

/**
 * @brief DMA_COMP_PARAM_1_H register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     29   STATIC_ENDIAN_SELECT   0
 *     28   ADD_ENCODED_PARAMS   0
 *  27:23           NUM_HS_INT   0x0
 *  22:21       M1_HDATA_WIDTH   0x0
 *  20:19       M2_HDATA_WIDTH   0x0
 *  18:17       M3_HDATA_WIDTH   0x0
 *  16:15       M4_HDATA_WIDTH   0x0
 *  14:13        S_HDATA_WIDTH   0x0
 *  12:11       NUM_MASTER_INT   0x0
 *  10:08         NUM_CHANNELS   0x0
 *     03            MAX_ABRST   0
 *  02:01              INTR_IO   0x0
 *     00           BIG_ENDIAN   0
 * </pre>
 */
#define DMA_COMP_PARAM_1_H_REG    (*(volatile uint32_t *)(0x500013F4))
#define DMA_COMP_PARAM_1_H_ADDR   0x500013F4
#define DMA_COMP_PARAM_1_H_OFFSET 0x000003F4

__INLINE uint32_t dma_comp_param_1_h_get(void)
{
    return DMA_COMP_PARAM_1_H_REG;
}

// field definitions
#define STATIC_ENDIAN_SELECT_BIT    0x20000000
#define STATIC_ENDIAN_SELECT_POS    29
#define ADD_ENCODED_PARAMS_BIT      0x10000000
#define ADD_ENCODED_PARAMS_POS      28
#define NUM_HS_INT_MASK             0x0F800000
#define NUM_HS_INT_LSB              23
#define NUM_HS_INT_WIDTH            0x00000005
#define M1_HDATA_WIDTH_MASK         0x00600000
#define M1_HDATA_WIDTH_LSB          21
#define M1_HDATA_WIDTH_WIDTH        0x00000002
#define M2_HDATA_WIDTH_MASK         0x00180000
#define M2_HDATA_WIDTH_LSB          19
#define M2_HDATA_WIDTH_WIDTH        0x00000002
#define M3_HDATA_WIDTH_MASK         0x00060000
#define M3_HDATA_WIDTH_LSB          17
#define M3_HDATA_WIDTH_WIDTH        0x00000002
#define M4_HDATA_WIDTH_MASK         0x00018000
#define M4_HDATA_WIDTH_LSB          15
#define M4_HDATA_WIDTH_WIDTH        0x00000002
#define S_HDATA_WIDTH_MASK          0x00006000
#define S_HDATA_WIDTH_LSB           13
#define S_HDATA_WIDTH_WIDTH         0x00000002
#define NUM_MASTER_INT_MASK         0x00001800
#define NUM_MASTER_INT_LSB          11
#define NUM_MASTER_INT_WIDTH        0x00000002
#define NUM_CHANNELS_MASK           0x00000700
#define NUM_CHANNELS_LSB            8
#define NUM_CHANNELS_WIDTH          0x00000003
#define MAX_ABRST_BIT               0x00000008
#define MAX_ABRST_POS               3
#define INTR_IO_MASK                0x00000006
#define INTR_IO_LSB                 1
#define INTR_IO_WIDTH               0x00000002
#define BIG_ENDIAN_BIT              0x00000001
#define BIG_ENDIAN_POS              0

#define STATIC_ENDIAN_SELECT_RST    0x0
#define ADD_ENCODED_PARAMS_RST      0x0
#define NUM_HS_INT_RST              0x0
#define M1_HDATA_WIDTH_RST          0x0
#define M2_HDATA_WIDTH_RST          0x0
#define M3_HDATA_WIDTH_RST          0x0
#define M4_HDATA_WIDTH_RST          0x0
#define S_HDATA_WIDTH_RST           0x0
#define NUM_MASTER_INT_RST          0x0
#define NUM_CHANNELS_RST            0x0
#define MAX_ABRST_RST               0x0
#define INTR_IO_RST                 0x0
#define BIG_ENDIAN_RST              0x0

__INLINE void dma_comp_param_1_h_unpack(uint8_t* staticendianselect, uint8_t* addencodedparams, uint8_t* numhsint, uint8_t* m1hdatawidth, uint8_t* m2hdatawidth, uint8_t* m3hdatawidth, uint8_t* m4hdatawidth, uint8_t* shdatawidth, uint8_t* nummasterint, uint8_t* numchannels, uint8_t* maxabrst, uint8_t* intrio, uint8_t* bigendian)
{
    uint32_t localVal = DMA_COMP_PARAM_1_H_REG;

    *staticendianselect = (localVal & 0x20000000) >> 29;
    *addencodedparams = (localVal & 0x10000000) >> 28;
    *numhsint = (localVal & 0x0F800000) >> 23;
    *m1hdatawidth = (localVal & 0x00600000) >> 21;
    *m2hdatawidth = (localVal & 0x00180000) >> 19;
    *m3hdatawidth = (localVal & 0x00060000) >> 17;
    *m4hdatawidth = (localVal & 0x00018000) >> 15;
    *shdatawidth = (localVal & 0x00006000) >> 13;
    *nummasterint = (localVal & 0x00001800) >> 11;
    *numchannels = (localVal & 0x00000700) >> 8;
    *maxabrst = (localVal & 0x00000008) >> 3;
    *intrio = (localVal & 0x00000006) >> 1;
    *bigendian = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t dma_comp_param_1_h__static_endian_select__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_H_REG;
    return ((localVal & 0x20000000) >> 29);
}

__INLINE uint8_t dma_comp_param_1_h__add_encoded_params__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_H_REG;
    return ((localVal & 0x10000000) >> 28);
}

__INLINE uint8_t dma_comp_param_1_h__num_hs_int__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_H_REG;
    return ((localVal & 0x0F800000) >> 23);
}

__INLINE uint8_t dma_comp_param_1_h__m1_hdata_width__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_H_REG;
    return ((localVal & 0x00600000) >> 21);
}

__INLINE uint8_t dma_comp_param_1_h__m2_hdata_width__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_H_REG;
    return ((localVal & 0x00180000) >> 19);
}

__INLINE uint8_t dma_comp_param_1_h__m3_hdata_width__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_H_REG;
    return ((localVal & 0x00060000) >> 17);
}

__INLINE uint8_t dma_comp_param_1_h__m4_hdata_width__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_H_REG;
    return ((localVal & 0x00018000) >> 15);
}

__INLINE uint8_t dma_comp_param_1_h__s_hdata_width__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_H_REG;
    return ((localVal & 0x00006000) >> 13);
}

__INLINE uint8_t dma_comp_param_1_h__num_master_int__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_H_REG;
    return ((localVal & 0x00001800) >> 11);
}

__INLINE uint8_t dma_comp_param_1_h__num_channels__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_H_REG;
    return ((localVal & 0x00000700) >> 8);
}

__INLINE uint8_t dma_comp_param_1_h__max_abrst__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_H_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE uint8_t dma_comp_param_1_h__intr_io__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_H_REG;
    return ((localVal & 0x00000006) >> 1);
}

__INLINE uint8_t dma_comp_param_1_h__big_endian__getf(void)
{
    uint32_t localVal = DMA_COMP_PARAM_1_H_REG;
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief DMA_VER_ID_L register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00        DMA_COMP_TYPE   0x0
 * </pre>
 */
#define DMA_VER_ID_L_REG    (*(volatile uint32_t *)(0x500013F8))
#define DMA_VER_ID_L_ADDR   0x500013F8
#define DMA_VER_ID_L_OFFSET 0x000003F8

__INLINE uint32_t dma_ver_id_l_get(void)
{
    return DMA_VER_ID_L_REG;
}

// field definitions
#define DMA_COMP_TYPE_MASK   0xFFFFFFFF
#define DMA_COMP_TYPE_LSB    0
#define DMA_COMP_TYPE_WIDTH  0x00000020

#define DMA_COMP_TYPE_RST    0x0

__INLINE uint32_t dma_ver_id_l__dma_comp_type__getf(void)
{
    uint32_t localVal = DMA_VER_ID_L_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

/**
 * @brief DMA_VER_ID_H register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00     DMA_COMP_VERSION   0x0
 * </pre>
 */
#define DMA_VER_ID_H_REG    (*(volatile uint32_t *)(0x500013FC))
#define DMA_VER_ID_H_ADDR   0x500013FC
#define DMA_VER_ID_H_OFFSET 0x000003FC

__INLINE uint32_t dma_ver_id_h_get(void)
{
    return DMA_VER_ID_H_REG;
}

// field definitions
#define DMA_COMP_VERSION_MASK   0xFFFFFFFF
#define DMA_COMP_VERSION_LSB    0
#define DMA_COMP_VERSION_WIDTH  0x00000020

#define DMA_COMP_VERSION_RST    0x0

__INLINE uint32_t dma_ver_id_h__dma_comp_version__getf(void)
{
    uint32_t localVal = DMA_VER_ID_H_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}


#endif // _xl_REG_DMA_H_

