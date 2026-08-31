#ifndef _xl_REG_SPI_H_
#define _xl_REG_SPI_H_

#include <stdint.h>
#include "xl_reg_offset.h"

#define xl_REG_SPI_BASE_ADDR 0x40013000

#define xl_REG_SPI_DECODING_MASK 0x0000007F

/**
 * @brief SPI_CTRL0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     24             SSI_SSTE   0
 *  22:21          SSI_SPI_FRF   0x0
 *  15:12              SSI_CFS   0x0
 *     11              SSI_SRL   0
 *     10           SSI_SLV_OE   0
 *  09:08             SSI_TMOD   0x0
 *     07            SSI_SCPOL   0
 *     06            SSI_SCPHA   0
 *  05:04              SSI_FRF   0x0
 *  03:00              SSI_DFS   0x0
 * </pre>
 */
#define SPI_CTRL0_REG(i)    (* ((volatile uint32_t *)(0x40013000 + spi_offset[i])) )
#define SPI_CTRL0_ADDR(i)   (0x40013000 + spi_offset[i])
#define SPI_CTRL0_OFFSET 0x00000000

__INLINE uint32_t spi_ctrl0_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_CTRL0_REG(reg_idx);
}

__INLINE void spi_ctrl0_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    SPI_CTRL0_REG(reg_idx) = value;
}

// field definitions
#define SSI_SSTE_BIT       0x01000000
#define SSI_SSTE_POS       24
#define SSI_SPI_FRF_MASK   0x00600000
#define SSI_SPI_FRF_LSB    21
#define SSI_SPI_FRF_WIDTH  0x00000002
#define SSI_CFS_MASK       0x0000F000
#define SSI_CFS_LSB        12
#define SSI_CFS_WIDTH      0x00000004
#define SSI_SRL_BIT        0x00000800
#define SSI_SRL_POS        11
#define SSI_SLV_OE_BIT     0x00000400
#define SSI_SLV_OE_POS     10
#define SSI_TMOD_MASK      0x00000300
#define SSI_TMOD_LSB       8
#define SSI_TMOD_WIDTH     0x00000002
#define SSI_SCPOL_BIT      0x00000080
#define SSI_SCPOL_POS      7
#define SSI_SCPHA_BIT      0x00000040
#define SSI_SCPHA_POS      6
#define SSI_FRF_MASK       0x00000030
#define SSI_FRF_LSB        4
#define SSI_FRF_WIDTH      0x00000002
#define SSI_DFS_MASK       0x0000000F
#define SSI_DFS_LSB        0
#define SSI_DFS_WIDTH      0x00000004

#define SSI_SSTE_RST       0x0
#define SSI_SPI_FRF_RST    0x0
#define SSI_CFS_RST        0x0
#define SSI_SRL_RST        0x0
#define SSI_SLV_OE_RST     0x0
#define SSI_TMOD_RST       0x0
#define SSI_SCPOL_RST      0x0
#define SSI_SCPHA_RST      0x0
#define SSI_FRF_RST        0x0
#define SSI_DFS_RST        0x0

__INLINE void spi_ctrl0_pack(uint32_t reg_idx, uint8_t ssi_sste, uint8_t ssi_spi_frf, uint8_t ssi_cfs, uint8_t ssi_srl, uint8_t ssi_slv_oe, uint8_t ssi_tmod, uint8_t ssi_scpol, uint8_t ssi_scpha, uint8_t ssi_frf, uint8_t ssi_dfs)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_sste << 24) & ~0x01000000) == 0);
    ASSERT_ERR(((ssi_spi_frf << 21) & ~0x00600000) == 0);
    ASSERT_ERR(((ssi_cfs << 12) & ~0x0000F000) == 0);
    ASSERT_ERR(((ssi_srl << 11) & ~0x00000800) == 0);
    ASSERT_ERR(((ssi_slv_oe << 10) & ~0x00000400) == 0);
    ASSERT_ERR(((ssi_tmod << 8) & ~0x00000300) == 0);
    ASSERT_ERR(((ssi_scpol << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((ssi_scpha << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((ssi_frf << 4) & ~0x00000030) == 0);
    ASSERT_ERR(((ssi_dfs << 0) & ~0x0000000F) == 0);
    SPI_CTRL0_REG(reg_idx) =  (ssi_sste << 24) | (ssi_spi_frf << 21) | (ssi_cfs << 12) | (ssi_srl << 11) | (ssi_slv_oe << 10) | (ssi_tmod << 8) | (ssi_scpol << 7) | (ssi_scpha << 6) | (ssi_frf << 4) | (ssi_dfs << 0);
}

__INLINE void spi_ctrl0_unpack(uint32_t reg_idx, uint8_t* ssi_sste, uint8_t* ssi_spi_frf, uint8_t* ssi_cfs, uint8_t* ssi_srl, uint8_t* ssi_slv_oe, uint8_t* ssi_tmod, uint8_t* ssi_scpol, uint8_t* ssi_scpha, uint8_t* ssi_frf, uint8_t* ssi_dfs)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_CTRL0_REG(reg_idx);

    *ssi_sste = (localVal & 0x01000000) >> 24;
    *ssi_spi_frf = (localVal & 0x00600000) >> 21;
    *ssi_cfs = (localVal & 0x0000F000) >> 12;
    *ssi_srl = (localVal & 0x00000800) >> 11;
    *ssi_slv_oe = (localVal & 0x00000400) >> 10;
    *ssi_tmod = (localVal & 0x00000300) >> 8;
    *ssi_scpol = (localVal & 0x00000080) >> 7;
    *ssi_scpha = (localVal & 0x00000040) >> 6;
    *ssi_frf = (localVal & 0x00000030) >> 4;
    *ssi_dfs = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t spi_ctrl0__ssi_sste__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_CTRL0_REG(reg_idx);
    return ((localVal & 0x01000000) >> 24);
}

__INLINE void spi_ctrl0__ssi_sste__setf(uint32_t reg_idx, uint8_t ssi_sste)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_sste << 24) & ~0x01000000) == 0);
    SPI_CTRL0_REG(reg_idx) = (SPI_CTRL0_REG(reg_idx) & ~0x01000000) | (ssi_sste << 24);
}

__INLINE uint8_t spi_ctrl0__ssi_spi_frf__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_CTRL0_REG(reg_idx);
    return ((localVal & 0x00600000) >> 21);
}

__INLINE void spi_ctrl0__ssi_spi_frf__setf(uint32_t reg_idx, uint8_t ssi_spi_frf)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_spi_frf << 21) & ~0x00600000) == 0);
    SPI_CTRL0_REG(reg_idx) = (SPI_CTRL0_REG(reg_idx) & ~0x00600000) | (ssi_spi_frf << 21);
}

__INLINE uint8_t spi_ctrl0__ssi_cfs__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_CTRL0_REG(reg_idx);
    return ((localVal & 0x0000F000) >> 12);
}

__INLINE void spi_ctrl0__ssi_cfs__setf(uint32_t reg_idx, uint8_t ssi_cfs)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_cfs << 12) & ~0x0000F000) == 0);
    SPI_CTRL0_REG(reg_idx) = (SPI_CTRL0_REG(reg_idx) & ~0x0000F000) | (ssi_cfs << 12);
}

__INLINE uint8_t spi_ctrl0__ssi_srl__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_CTRL0_REG(reg_idx);
    return ((localVal & 0x00000800) >> 11);
}

__INLINE void spi_ctrl0__ssi_srl__setf(uint32_t reg_idx, uint8_t ssi_srl)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_srl << 11) & ~0x00000800) == 0);
    SPI_CTRL0_REG(reg_idx) = (SPI_CTRL0_REG(reg_idx) & ~0x00000800) | (ssi_srl << 11);
}

__INLINE uint8_t spi_ctrl0__ssi_slv_oe__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_CTRL0_REG(reg_idx);
    return ((localVal & 0x00000400) >> 10);
}

__INLINE void spi_ctrl0__ssi_slv_oe__setf(uint32_t reg_idx, uint8_t ssi_slv_oe)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_slv_oe << 10) & ~0x00000400) == 0);
    SPI_CTRL0_REG(reg_idx) = (SPI_CTRL0_REG(reg_idx) & ~0x00000400) | (ssi_slv_oe << 10);
}

__INLINE uint8_t spi_ctrl0__ssi_tmod__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_CTRL0_REG(reg_idx);
    return ((localVal & 0x00000300) >> 8);
}

__INLINE void spi_ctrl0__ssi_tmod__setf(uint32_t reg_idx, uint8_t ssi_tmod)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_tmod << 8) & ~0x00000300) == 0);
    SPI_CTRL0_REG(reg_idx) = (SPI_CTRL0_REG(reg_idx) & ~0x00000300) | (ssi_tmod << 8);
}

__INLINE uint8_t spi_ctrl0__ssi_scpol__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_CTRL0_REG(reg_idx);
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void spi_ctrl0__ssi_scpol__setf(uint32_t reg_idx, uint8_t ssi_scpol)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_scpol << 7) & ~0x00000080) == 0);
    SPI_CTRL0_REG(reg_idx) = (SPI_CTRL0_REG(reg_idx) & ~0x00000080) | (ssi_scpol << 7);
}

__INLINE uint8_t spi_ctrl0__ssi_scpha__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_CTRL0_REG(reg_idx);
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void spi_ctrl0__ssi_scpha__setf(uint32_t reg_idx, uint8_t ssi_scpha)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_scpha << 6) & ~0x00000040) == 0);
    SPI_CTRL0_REG(reg_idx) = (SPI_CTRL0_REG(reg_idx) & ~0x00000040) | (ssi_scpha << 6);
}

__INLINE uint8_t spi_ctrl0__ssi_frf__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_CTRL0_REG(reg_idx);
    return ((localVal & 0x00000030) >> 4);
}

__INLINE void spi_ctrl0__ssi_frf__setf(uint32_t reg_idx, uint8_t ssi_frf)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_frf << 4) & ~0x00000030) == 0);
    SPI_CTRL0_REG(reg_idx) = (SPI_CTRL0_REG(reg_idx) & ~0x00000030) | (ssi_frf << 4);
}

__INLINE uint8_t spi_ctrl0__ssi_dfs__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_CTRL0_REG(reg_idx);
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void spi_ctrl0__ssi_dfs__setf(uint32_t reg_idx, uint8_t ssi_dfs)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_dfs << 0) & ~0x0000000F) == 0);
    SPI_CTRL0_REG(reg_idx) = (SPI_CTRL0_REG(reg_idx) & ~0x0000000F) | (ssi_dfs << 0);
}

/**
 * @brief SPI_CTRL1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00              SSI_NDF   0x0
 * </pre>
 */
#define SPI_CTRL1_REG(i)    (* ((volatile uint32_t *)(0x40013004 + spi_offset[i])) )
#define SPI_CTRL1_ADDR(i)   (0x40013004 + spi_offset[i])
#define SPI_CTRL1_OFFSET 0x00000004

__INLINE uint32_t spi_ctrl1_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_CTRL1_REG(reg_idx);
}

__INLINE void spi_ctrl1_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    SPI_CTRL1_REG(reg_idx) = value;
}

// field definitions
#define SSI_NDF_MASK   0x0000FFFF
#define SSI_NDF_LSB    0
#define SSI_NDF_WIDTH  0x00000010

#define SSI_NDF_RST    0x0

__INLINE uint16_t spi_ctrl1__ssi_ndf__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_CTRL1_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

__INLINE void spi_ctrl1__ssi_ndf__setf(uint32_t reg_idx, uint16_t ssi_ndf)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_ndf << 0) & ~0x0000FFFF) == 0);
    SPI_CTRL1_REG(reg_idx) = ssi_ndf << 0;
}

/**
 * @brief SPI_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00              SSI_SEN   0
 * </pre>
 */
#define SPI_EN_REG(i)    (* ((volatile uint32_t *)(0x40013008 + spi_offset[i])) )
#define SPI_EN_ADDR(i)   (0x40013008 + spi_offset[i])
#define SPI_EN_OFFSET 0x00000008

__INLINE uint32_t spi_en_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_EN_REG(reg_idx);
}

__INLINE void spi_en_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    SPI_EN_REG(reg_idx) = value;
}

// field definitions
#define SSI_SEN_BIT    0x00000001
#define SSI_SEN_POS    0

#define SSI_SEN_RST    0x0

__INLINE uint8_t spi_en__ssi_sen__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_EN_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void spi_en__ssi_sen__setf(uint32_t reg_idx, uint8_t ssi_sen)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_sen << 0) & ~0x00000001) == 0);
    SPI_EN_REG(reg_idx) = ssi_sen << 0;
}

/**
 * @brief SPI_SE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     01              SSI_SS1   0
 *     00              SSI_SS0   0
 * </pre>
 */
#define SPI_SE_REG(i)    (* ((volatile uint32_t *)(0x40013010 + spi_offset[i])) )
#define SPI_SE_ADDR(i)   (0x40013010 + spi_offset[i])
#define SPI_SE_OFFSET 0x00000010

__INLINE uint32_t spi_se_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_SE_REG(reg_idx);
}

__INLINE void spi_se_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    SPI_SE_REG(reg_idx) = value;
}

// field definitions
#define SSI_SS1_BIT    0x00000002
#define SSI_SS1_POS    1
#define SSI_SS0_BIT    0x00000001
#define SSI_SS0_POS    0

#define SSI_SS1_RST    0x0
#define SSI_SS0_RST    0x0

__INLINE void spi_se_pack(uint32_t reg_idx, uint8_t ssi_ss1, uint8_t ssi_ss0)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_ss1 << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((ssi_ss0 << 0) & ~0x00000001) == 0);
    SPI_SE_REG(reg_idx) =  (ssi_ss1 << 1) | (ssi_ss0 << 0);
}

__INLINE void spi_se_unpack(uint32_t reg_idx, uint8_t* ssi_ss1, uint8_t* ssi_ss0)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_SE_REG(reg_idx);

    *ssi_ss1 = (localVal & 0x00000002) >> 1;
    *ssi_ss0 = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t spi_se__ssi_ss1__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_SE_REG(reg_idx);
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void spi_se__ssi_ss1__setf(uint32_t reg_idx, uint8_t ssi_ss1)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_ss1 << 1) & ~0x00000002) == 0);
    SPI_SE_REG(reg_idx) = (SPI_SE_REG(reg_idx) & ~0x00000002) | (ssi_ss1 << 1);
}

__INLINE uint8_t spi_se__ssi_ss0__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_SE_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void spi_se__ssi_ss0__setf(uint32_t reg_idx, uint8_t ssi_ss0)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_ss0 << 0) & ~0x00000001) == 0);
    SPI_SE_REG(reg_idx) = (SPI_SE_REG(reg_idx) & ~0x00000001) | (ssi_ss0 << 0);
}

/**
 * @brief SPI_BAUD register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00            SSI_SCKDV   0x0
 * </pre>
 */
#define SPI_BAUD_REG(i)    (* ((volatile uint32_t *)(0x40013014 + spi_offset[i])) )
#define SPI_BAUD_ADDR(i)   (0x40013014 + spi_offset[i])
#define SPI_BAUD_OFFSET 0x00000014

__INLINE uint32_t spi_baud_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_BAUD_REG(reg_idx);
}

__INLINE void spi_baud_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    SPI_BAUD_REG(reg_idx) = value;
}

// field definitions
#define SSI_SCKDV_MASK   0x0000FFFF
#define SSI_SCKDV_LSB    0
#define SSI_SCKDV_WIDTH  0x00000010

#define SSI_SCKDV_RST    0x0

__INLINE uint16_t spi_baud__ssi_sckdv__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_BAUD_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

__INLINE void spi_baud__ssi_sckdv__setf(uint32_t reg_idx, uint16_t ssi_sckdv)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_sckdv << 0) & ~0x0000FFFF) == 0);
    SPI_BAUD_REG(reg_idx) = ssi_sckdv << 0;
}

/**
 * @brief SPI_TXFTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  02:00              SSI_TFT   0x0
 * </pre>
 */
#define SPI_TXFTL_REG(i)    (* ((volatile uint32_t *)(0x40013018 + spi_offset[i])) )
#define SPI_TXFTL_ADDR(i)   (0x40013018 + spi_offset[i])
#define SPI_TXFTL_OFFSET 0x00000018

__INLINE uint32_t spi_txftl_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_TXFTL_REG(reg_idx);
}

__INLINE void spi_txftl_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    SPI_TXFTL_REG(reg_idx) = value;
}

// field definitions
#define SSI_TFT_MASK   0x00000007
#define SSI_TFT_LSB    0
#define SSI_TFT_WIDTH  0x00000003

#define SSI_TFT_RST    0x0

__INLINE uint8_t spi_txftl__ssi_tft__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_TXFTL_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000007) == 0);
    return (localVal >> 0);
}

__INLINE void spi_txftl__ssi_tft__setf(uint32_t reg_idx, uint8_t ssi_tft)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_tft << 0) & ~0x00000007) == 0);
    SPI_TXFTL_REG(reg_idx) = ssi_tft << 0;
}

/**
 * @brief SPI_RXFTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  02:00              SSI_RFT   0x0
 * </pre>
 */
#define SPI_RXFTL_REG(i)    (* ((volatile uint32_t *)(0x4001301C + spi_offset[i])) )
#define SPI_RXFTL_ADDR(i)   (0x4001301C + spi_offset[i])
#define SPI_RXFTL_OFFSET 0x0000001C

__INLINE uint32_t spi_rxftl_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_RXFTL_REG(reg_idx);
}

__INLINE void spi_rxftl_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    SPI_RXFTL_REG(reg_idx) = value;
}

// field definitions
#define SSI_RFT_MASK   0x00000007
#define SSI_RFT_LSB    0
#define SSI_RFT_WIDTH  0x00000003

#define SSI_RFT_RST    0x0

__INLINE uint8_t spi_rxftl__ssi_rft__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_RXFTL_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000007) == 0);
    return (localVal >> 0);
}

__INLINE void spi_rxftl__ssi_rft__setf(uint32_t reg_idx, uint8_t ssi_rft)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_rft << 0) & ~0x00000007) == 0);
    SPI_RXFTL_REG(reg_idx) = ssi_rft << 0;
}

/**
 * @brief SPI_TXFL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  03:00            SSI_TXTFL   0x0
 * </pre>
 */
#define SPI_TXFL_REG(i)    (* ((volatile uint32_t *)(0x40013020 + spi_offset[i])) )
#define SPI_TXFL_ADDR(i)   (0x40013020 + spi_offset[i])
#define SPI_TXFL_OFFSET 0x00000020

__INLINE uint32_t spi_txfl_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_TXFL_REG(reg_idx);
}

// field definitions
#define SSI_TXTFL_MASK   0x0000000F
#define SSI_TXTFL_LSB    0
#define SSI_TXTFL_WIDTH  0x00000004

#define SSI_TXTFL_RST    0x0

__INLINE uint8_t spi_txfl__ssi_txtfl__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_TXFL_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x0000000F) == 0);
    return (localVal >> 0);
}

/**
 * @brief SPI_RXFL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  03:00            SSI_RXTFL   0x0
 * </pre>
 */
#define SPI_RXFL_REG(i)    (* ((volatile uint32_t *)(0x40013024 + spi_offset[i])) )
#define SPI_RXFL_ADDR(i)   (0x40013024 + spi_offset[i])
#define SPI_RXFL_OFFSET 0x00000024

__INLINE uint32_t spi_rxfl_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_RXFL_REG(reg_idx);
}

// field definitions
#define SSI_RXTFL_MASK   0x0000000F
#define SSI_RXTFL_LSB    0
#define SSI_RXTFL_WIDTH  0x00000004

#define SSI_RXTFL_RST    0x0

__INLINE uint8_t spi_rxfl__ssi_rxtfl__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_RXFL_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x0000000F) == 0);
    return (localVal >> 0);
}

/**
 * @brief SPI_STS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04              SSI_RFF   0
 *     03             SSI_RFNE   0
 *     02              SSI_TFE   0
 *     01             SSI_TFNF   0
 *     00             SSI_BUSY   0
 * </pre>
 */
#define SPI_STS_REG(i)    (* ((volatile uint32_t *)(0x40013028 + spi_offset[i])) )
#define SPI_STS_ADDR(i)   (0x40013028 + spi_offset[i])
#define SPI_STS_OFFSET 0x00000028

__INLINE uint32_t spi_sts_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_STS_REG(reg_idx);
}

// field definitions
#define SSI_RFF_BIT     0x00000010
#define SSI_RFF_POS     4
#define SSI_RFNE_BIT    0x00000008
#define SSI_RFNE_POS    3
#define SSI_TFE_BIT     0x00000004
#define SSI_TFE_POS     2
#define SSI_TFNF_BIT    0x00000002
#define SSI_TFNF_POS    1
#define SSI_BUSY_BIT    0x00000001
#define SSI_BUSY_POS    0

#define SSI_RFF_RST     0x0
#define SSI_RFNE_RST    0x0
#define SSI_TFE_RST     0x0
#define SSI_TFNF_RST    0x0
#define SSI_BUSY_RST    0x0

__INLINE void spi_sts_unpack(uint32_t reg_idx, uint8_t* ssi_rff, uint8_t* ssi_rfne, uint8_t* ssi_tfe, uint8_t* ssi_tfnf, uint8_t* ssi_busy)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_STS_REG(reg_idx);

    *ssi_rff = (localVal & 0x00000010) >> 4;
    *ssi_rfne = (localVal & 0x00000008) >> 3;
    *ssi_tfe = (localVal & 0x00000004) >> 2;
    *ssi_tfnf = (localVal & 0x00000002) >> 1;
    *ssi_busy = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t spi_sts__ssi_rff__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_STS_REG(reg_idx);
    return ((localVal & 0x00000010) >> 4);
}

__INLINE uint8_t spi_sts__ssi_rfne__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_STS_REG(reg_idx);
    return ((localVal & 0x00000008) >> 3);
}

__INLINE uint8_t spi_sts__ssi_tfe__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_STS_REG(reg_idx);
    return ((localVal & 0x00000004) >> 2);
}

__INLINE uint8_t spi_sts__ssi_tfnf__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_STS_REG(reg_idx);
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t spi_sts__ssi_busy__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_STS_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief SPI_IE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04            SSI_RXFIE   0
 *     03            SSI_RXOIE   0
 *     02            SSI_RXUIE   0
 *     01            SSI_TXOIE   0
 *     00            SSI_TXEIE   0
 * </pre>
 */
#define SPI_IE_REG(i)    (* ((volatile uint32_t *)(0x4001302C + spi_offset[i])) )
#define SPI_IE_ADDR(i)   (0x4001302C + spi_offset[i])
#define SPI_IE_OFFSET 0x0000002C

__INLINE uint32_t spi_ie_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_IE_REG(reg_idx);
}

__INLINE void spi_ie_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    SPI_IE_REG(reg_idx) = value;
}

// field definitions
#define SSI_RXFIE_BIT    0x00000010
#define SSI_RXFIE_POS    4
#define SSI_RXOIE_BIT    0x00000008
#define SSI_RXOIE_POS    3
#define SSI_RXUIE_BIT    0x00000004
#define SSI_RXUIE_POS    2
#define SSI_TXOIE_BIT    0x00000002
#define SSI_TXOIE_POS    1
#define SSI_TXEIE_BIT    0x00000001
#define SSI_TXEIE_POS    0

#define SSI_RXFIE_RST    0x0
#define SSI_RXOIE_RST    0x0
#define SSI_RXUIE_RST    0x0
#define SSI_TXOIE_RST    0x0
#define SSI_TXEIE_RST    0x0

__INLINE void spi_ie_pack(uint32_t reg_idx, uint8_t ssi_rxfie, uint8_t ssi_rxoie, uint8_t ssi_rxuie, uint8_t ssi_txoie, uint8_t ssi_txeie)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_rxfie << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((ssi_rxoie << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((ssi_rxuie << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((ssi_txoie << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((ssi_txeie << 0) & ~0x00000001) == 0);
    SPI_IE_REG(reg_idx) =  (ssi_rxfie << 4) | (ssi_rxoie << 3) | (ssi_rxuie << 2) | (ssi_txoie << 1) | (ssi_txeie << 0);
}

__INLINE void spi_ie_unpack(uint32_t reg_idx, uint8_t* ssi_rxfie, uint8_t* ssi_rxoie, uint8_t* ssi_rxuie, uint8_t* ssi_txoie, uint8_t* ssi_txeie)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_IE_REG(reg_idx);

    *ssi_rxfie = (localVal & 0x00000010) >> 4;
    *ssi_rxoie = (localVal & 0x00000008) >> 3;
    *ssi_rxuie = (localVal & 0x00000004) >> 2;
    *ssi_txoie = (localVal & 0x00000002) >> 1;
    *ssi_txeie = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t spi_ie__ssi_rxfie__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_IE_REG(reg_idx);
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void spi_ie__ssi_rxfie__setf(uint32_t reg_idx, uint8_t ssi_rxfie)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_rxfie << 4) & ~0x00000010) == 0);
    SPI_IE_REG(reg_idx) = (SPI_IE_REG(reg_idx) & ~0x00000010) | (ssi_rxfie << 4);
}

__INLINE uint8_t spi_ie__ssi_rxoie__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_IE_REG(reg_idx);
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void spi_ie__ssi_rxoie__setf(uint32_t reg_idx, uint8_t ssi_rxoie)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_rxoie << 3) & ~0x00000008) == 0);
    SPI_IE_REG(reg_idx) = (SPI_IE_REG(reg_idx) & ~0x00000008) | (ssi_rxoie << 3);
}

__INLINE uint8_t spi_ie__ssi_rxuie__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_IE_REG(reg_idx);
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void spi_ie__ssi_rxuie__setf(uint32_t reg_idx, uint8_t ssi_rxuie)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_rxuie << 2) & ~0x00000004) == 0);
    SPI_IE_REG(reg_idx) = (SPI_IE_REG(reg_idx) & ~0x00000004) | (ssi_rxuie << 2);
}

__INLINE uint8_t spi_ie__ssi_txoie__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_IE_REG(reg_idx);
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void spi_ie__ssi_txoie__setf(uint32_t reg_idx, uint8_t ssi_txoie)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_txoie << 1) & ~0x00000002) == 0);
    SPI_IE_REG(reg_idx) = (SPI_IE_REG(reg_idx) & ~0x00000002) | (ssi_txoie << 1);
}

__INLINE uint8_t spi_ie__ssi_txeie__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_IE_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void spi_ie__ssi_txeie__setf(uint32_t reg_idx, uint8_t ssi_txeie)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_txeie << 0) & ~0x00000001) == 0);
    SPI_IE_REG(reg_idx) = (SPI_IE_REG(reg_idx) & ~0x00000001) | (ssi_txeie << 0);
}

/**
 * @brief SPI_IS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04            SSI_RXFIS   0
 *     03            SSI_RXOIS   0
 *     02            SSI_RXUIS   0
 *     01            SSI_TXOIS   0
 *     00            SSI_TXEIS   0
 * </pre>
 */
#define SPI_IS_REG(i)    (* ((volatile uint32_t *)(0x40013030 + spi_offset[i])) )
#define SPI_IS_ADDR(i)   (0x40013030 + spi_offset[i])
#define SPI_IS_OFFSET 0x00000030

__INLINE uint32_t spi_is_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_IS_REG(reg_idx);
}

// field definitions
#define SSI_RXFIS_BIT    0x00000010
#define SSI_RXFIS_POS    4
#define SSI_RXOIS_BIT    0x00000008
#define SSI_RXOIS_POS    3
#define SSI_RXUIS_BIT    0x00000004
#define SSI_RXUIS_POS    2
#define SSI_TXOIS_BIT    0x00000002
#define SSI_TXOIS_POS    1
#define SSI_TXEIS_BIT    0x00000001
#define SSI_TXEIS_POS    0

#define SSI_RXFIS_RST    0x0
#define SSI_RXOIS_RST    0x0
#define SSI_RXUIS_RST    0x0
#define SSI_TXOIS_RST    0x0
#define SSI_TXEIS_RST    0x0

__INLINE void spi_is_unpack(uint32_t reg_idx, uint8_t* ssi_rxfis, uint8_t* ssi_rxois, uint8_t* ssi_rxuis, uint8_t* ssi_txois, uint8_t* ssi_txeis)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_IS_REG(reg_idx);

    *ssi_rxfis = (localVal & 0x00000010) >> 4;
    *ssi_rxois = (localVal & 0x00000008) >> 3;
    *ssi_rxuis = (localVal & 0x00000004) >> 2;
    *ssi_txois = (localVal & 0x00000002) >> 1;
    *ssi_txeis = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t spi_is__ssi_rxfis__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_IS_REG(reg_idx);
    return ((localVal & 0x00000010) >> 4);
}

__INLINE uint8_t spi_is__ssi_rxois__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_IS_REG(reg_idx);
    return ((localVal & 0x00000008) >> 3);
}

__INLINE uint8_t spi_is__ssi_rxuis__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_IS_REG(reg_idx);
    return ((localVal & 0x00000004) >> 2);
}

__INLINE uint8_t spi_is__ssi_txois__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_IS_REG(reg_idx);
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t spi_is__ssi_txeis__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_IS_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief SPI_RIS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04            SSI_RXFIR   0
 *     03            SSI_RXOIR   0
 *     02            SSI_RXUIR   0
 *     01            SSI_TXOIR   0
 *     00            SSI_TXEIR   0
 * </pre>
 */
#define SPI_RIS_REG(i)    (* ((volatile uint32_t *)(0x40013034 + spi_offset[i])) )
#define SPI_RIS_ADDR(i)   (0x40013034 + spi_offset[i])
#define SPI_RIS_OFFSET 0x00000034

__INLINE uint32_t spi_ris_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_RIS_REG(reg_idx);
}

// field definitions
#define SSI_RXFIR_BIT    0x00000010
#define SSI_RXFIR_POS    4
#define SSI_RXOIR_BIT    0x00000008
#define SSI_RXOIR_POS    3
#define SSI_RXUIR_BIT    0x00000004
#define SSI_RXUIR_POS    2
#define SSI_TXOIR_BIT    0x00000002
#define SSI_TXOIR_POS    1
#define SSI_TXEIR_BIT    0x00000001
#define SSI_TXEIR_POS    0

#define SSI_RXFIR_RST    0x0
#define SSI_RXOIR_RST    0x0
#define SSI_RXUIR_RST    0x0
#define SSI_TXOIR_RST    0x0
#define SSI_TXEIR_RST    0x0

__INLINE void spi_ris_unpack(uint32_t reg_idx, uint8_t* ssi_rxfir, uint8_t* ssi_rxoir, uint8_t* ssi_rxuir, uint8_t* ssi_txoir, uint8_t* ssi_txeir)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_RIS_REG(reg_idx);

    *ssi_rxfir = (localVal & 0x00000010) >> 4;
    *ssi_rxoir = (localVal & 0x00000008) >> 3;
    *ssi_rxuir = (localVal & 0x00000004) >> 2;
    *ssi_txoir = (localVal & 0x00000002) >> 1;
    *ssi_txeir = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t spi_ris__ssi_rxfir__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_RIS_REG(reg_idx);
    return ((localVal & 0x00000010) >> 4);
}

__INLINE uint8_t spi_ris__ssi_rxoir__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_RIS_REG(reg_idx);
    return ((localVal & 0x00000008) >> 3);
}

__INLINE uint8_t spi_ris__ssi_rxuir__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_RIS_REG(reg_idx);
    return ((localVal & 0x00000004) >> 2);
}

__INLINE uint8_t spi_ris__ssi_txoir__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_RIS_REG(reg_idx);
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t spi_ris__ssi_txeir__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_RIS_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief SPI_TXOIC register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00            SSI_TXOIC   0
 * </pre>
 */
#define SPI_TXOIC_REG(i)    (* ((volatile uint32_t *)(0x40013038 + spi_offset[i])) )
#define SPI_TXOIC_ADDR(i)   (0x40013038 + spi_offset[i])
#define SPI_TXOIC_OFFSET 0x00000038

__INLINE uint32_t spi_txoic_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_TXOIC_REG(reg_idx);
}

// field definitions
#define SSI_TXOIC_BIT    0x00000001
#define SSI_TXOIC_POS    0

#define SSI_TXOIC_RST    0x0

__INLINE uint8_t spi_txoic__ssi_txoic__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_TXOIC_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief SPI_RXOIC register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00            SSI_RXOIC   0
 * </pre>
 */
#define SPI_RXOIC_REG(i)    (* ((volatile uint32_t *)(0x4001303C + spi_offset[i])) )
#define SPI_RXOIC_ADDR(i)   (0x4001303C + spi_offset[i])
#define SPI_RXOIC_OFFSET 0x0000003C

__INLINE uint32_t spi_rxoic_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_RXOIC_REG(reg_idx);
}

// field definitions
#define SSI_RXOIC_BIT    0x00000001
#define SSI_RXOIC_POS    0

#define SSI_RXOIC_RST    0x0

__INLINE uint8_t spi_rxoic__ssi_rxoic__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_RXOIC_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief SPI_RXUIC register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00            SSI_RXUIC   0
 * </pre>
 */
#define SPI_RXUIC_REG(i)    (* ((volatile uint32_t *)(0x40013040 + spi_offset[i])) )
#define SPI_RXUIC_ADDR(i)   (0x40013040 + spi_offset[i])
#define SPI_RXUIC_OFFSET 0x00000040

__INLINE uint32_t spi_rxuic_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_RXUIC_REG(reg_idx);
}

// field definitions
#define SSI_RXUIC_BIT    0x00000001
#define SSI_RXUIC_POS    0

#define SSI_RXUIC_RST    0x0

__INLINE uint8_t spi_rxuic__ssi_rxuic__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_RXUIC_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief SPI_IC register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00               SSI_IC   0
 * </pre>
 */
#define SPI_IC_REG(i)    (* ((volatile uint32_t *)(0x40013048 + spi_offset[i])) )
#define SPI_IC_ADDR(i)   (0x40013048 + spi_offset[i])
#define SPI_IC_OFFSET 0x00000048

__INLINE uint32_t spi_ic_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_IC_REG(reg_idx);
}

// field definitions
#define SSI_IC_BIT    0x00000001
#define SSI_IC_POS    0

#define SSI_IC_RST    0x0

__INLINE uint8_t spi_ic__ssi_ic__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_IC_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief SPI_DMAS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     01            SSI_TDMAE   0
 *     00            SSI_RDMAE   0
 * </pre>
 */
#define SPI_DMAS_REG(i)    (* ((volatile uint32_t *)(0x4001304C + spi_offset[i])) )
#define SPI_DMAS_ADDR(i)   (0x4001304C + spi_offset[i])
#define SPI_DMAS_OFFSET 0x0000004C

__INLINE uint32_t spi_dmas_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_DMAS_REG(reg_idx);
}

__INLINE void spi_dmas_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    SPI_DMAS_REG(reg_idx) = value;
}

// field definitions
#define SSI_TDMAE_BIT    0x00000002
#define SSI_TDMAE_POS    1
#define SSI_RDMAE_BIT    0x00000001
#define SSI_RDMAE_POS    0

#define SSI_TDMAE_RST    0x0
#define SSI_RDMAE_RST    0x0

__INLINE void spi_dmas_pack(uint32_t reg_idx, uint8_t ssi_tdmae, uint8_t ssi_rdmae)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_tdmae << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((ssi_rdmae << 0) & ~0x00000001) == 0);
    SPI_DMAS_REG(reg_idx) =  (ssi_tdmae << 1) | (ssi_rdmae << 0);
}

__INLINE void spi_dmas_unpack(uint32_t reg_idx, uint8_t* ssi_tdmae, uint8_t* ssi_rdmae)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_DMAS_REG(reg_idx);

    *ssi_tdmae = (localVal & 0x00000002) >> 1;
    *ssi_rdmae = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t spi_dmas__ssi_tdmae__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_DMAS_REG(reg_idx);
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void spi_dmas__ssi_tdmae__setf(uint32_t reg_idx, uint8_t ssi_tdmae)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_tdmae << 1) & ~0x00000002) == 0);
    SPI_DMAS_REG(reg_idx) = (SPI_DMAS_REG(reg_idx) & ~0x00000002) | (ssi_tdmae << 1);
}

__INLINE uint8_t spi_dmas__ssi_rdmae__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_DMAS_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void spi_dmas__ssi_rdmae__setf(uint32_t reg_idx, uint8_t ssi_rdmae)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_rdmae << 0) & ~0x00000001) == 0);
    SPI_DMAS_REG(reg_idx) = (SPI_DMAS_REG(reg_idx) & ~0x00000001) | (ssi_rdmae << 0);
}

/**
 * @brief SPI_DMATDL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  02:00           SSI_DMATDL   0x0
 * </pre>
 */
#define SPI_DMATDL_REG(i)    (* ((volatile uint32_t *)(0x40013050 + spi_offset[i])) )
#define SPI_DMATDL_ADDR(i)   (0x40013050 + spi_offset[i])
#define SPI_DMATDL_OFFSET 0x00000050

__INLINE uint32_t spi_dmatdl_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_DMATDL_REG(reg_idx);
}

__INLINE void spi_dmatdl_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    SPI_DMATDL_REG(reg_idx) = value;
}

// field definitions
#define SSI_DMATDL_MASK   0x00000007
#define SSI_DMATDL_LSB    0
#define SSI_DMATDL_WIDTH  0x00000003

#define SSI_DMATDL_RST    0x0

__INLINE uint8_t spi_dmatdl__ssi_dmatdl__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_DMATDL_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000007) == 0);
    return (localVal >> 0);
}

__INLINE void spi_dmatdl__ssi_dmatdl__setf(uint32_t reg_idx, uint8_t ssi_dmatdl)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_dmatdl << 0) & ~0x00000007) == 0);
    SPI_DMATDL_REG(reg_idx) = ssi_dmatdl << 0;
}

/**
 * @brief SPI_DMARDL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  02:00           SSI_DMARDL   0x0
 * </pre>
 */
#define SPI_DMARDL_REG(i)    (* ((volatile uint32_t *)(0x40013054 + spi_offset[i])) )
#define SPI_DMARDL_ADDR(i)   (0x40013054 + spi_offset[i])
#define SPI_DMARDL_OFFSET 0x00000054

__INLINE uint32_t spi_dmardl_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_DMARDL_REG(reg_idx);
}

__INLINE void spi_dmardl_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    SPI_DMARDL_REG(reg_idx) = value;
}

// field definitions
#define SSI_DMARDL_MASK   0x00000007
#define SSI_DMARDL_LSB    0
#define SSI_DMARDL_WIDTH  0x00000003

#define SSI_DMARDL_RST    0x0

__INLINE uint8_t spi_dmardl__ssi_dmardl__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_DMARDL_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000007) == 0);
    return (localVal >> 0);
}

__INLINE void spi_dmardl__ssi_dmardl__setf(uint32_t reg_idx, uint8_t ssi_dmardl)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_dmardl << 0) & ~0x00000007) == 0);
    SPI_DMARDL_REG(reg_idx) = ssi_dmardl << 0;
}

/**
 * @brief SPI_DATA register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00               SSI_DR   0x0
 * </pre>
 */
#define SPI_DATA_REG(i)    (* ((volatile uint32_t *)(0x40013060 + spi_offset[i])) )
#define SPI_DATA_ADDR(i)   (0x40013060 + spi_offset[i])
#define SPI_DATA_OFFSET 0x00000060

__INLINE uint32_t spi_data_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return SPI_DATA_REG(reg_idx);
}

__INLINE void spi_data_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    SPI_DATA_REG(reg_idx) = value;
}

// field definitions
#define SSI_DR_MASK   0x0000FFFF
#define SSI_DR_LSB    0
#define SSI_DR_WIDTH  0x00000010

#define SSI_DR_RST    0x0

__INLINE uint16_t spi_data__ssi_dr__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = SPI_DATA_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

__INLINE void spi_data__ssi_dr__setf(uint32_t reg_idx, uint16_t ssi_dr)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((ssi_dr << 0) & ~0x0000FFFF) == 0);
    SPI_DATA_REG(reg_idx) = ssi_dr << 0;
}


#endif // _xl_REG_SPI_H_

