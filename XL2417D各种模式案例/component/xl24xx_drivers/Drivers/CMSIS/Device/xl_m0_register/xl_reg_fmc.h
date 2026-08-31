#ifndef _xl_REG_FMC_H_
#define _xl_REG_FMC_H_

#include <stdint.h>
#include "xl_reg_offset.h"

#define xl_REG_FMC_BASE_ADDR 0x51000000

#define xl_REG_FMC_DECODING_MASK 0x000001FF

/**
 * @brief FMC_CTRL0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     24      SPI_HYPERBUS_EN   0
 *  23:22              SPI_FRF   0x0
 *  19:16                  CFS   0x0
 *     14                 SSTE   0
 *     13                  SRL   0
 *     12               SLV_OE   0
 *  11:10                 TMOD   0x0
 *     09                SCPOL   0
 *     08                SCPHA   0
 *  07:06                 FRF0   0x0
 *  04:00                  DFS   0x0
 * </pre>
 */
#define FMC_CTRL0_REG    (*(volatile uint32_t *)(0x51000000))
#define FMC_CTRL0_ADDR   0x51000000
#define FMC_CTRL0_OFFSET 0x00000000

__INLINE uint32_t fmc_ctrl0_get(void)
{
    return FMC_CTRL0_REG;
}

__INLINE void fmc_ctrl0_set(uint32_t value)
{
    FMC_CTRL0_REG = value;
}

// field definitions
#define SPI_HYPERBUS_EN_BIT    0x01000000
#define SPI_HYPERBUS_EN_POS    24
#define SPI_FRF_MASK           0x00C00000
#define SPI_FRF_LSB            22
#define SPI_FRF_WIDTH          0x00000002
#define CFS_MASK               0x000F0000
#define CFS_LSB                16
#define CFS_WIDTH              0x00000004
#define SSTE_BIT               0x00004000
#define SSTE_POS               14
#define SRL_BIT                0x00002000
#define SRL_POS                13
#define SLV_OE_BIT             0x00001000
#define SLV_OE_POS             12
#define TMOD_MASK              0x00000C00
#define TMOD_LSB               10
#define TMOD_WIDTH             0x00000002
#define SCPOL_BIT              0x00000200
#define SCPOL_POS              9
#define SCPHA_BIT              0x00000100
#define SCPHA_POS              8
#define FRF0_MASK              0x000000C0
#define FRF0_LSB               6
#define FRF0_WIDTH             0x00000002
#define DFS_MASK               0x0000001F
#define DFS_LSB                0
#define DFS_WIDTH              0x00000005

#define SPI_HYPERBUS_EN_RST    0x0
#define SPI_FRF_RST            0x0
#define CFS_RST                0x0
#define SSTE_RST               0x0
#define SRL_RST                0x0
#define SLV_OE_RST             0x0
#define TMOD_RST               0x0
#define SCPOL_RST              0x0
#define SCPHA_RST              0x0
#define FRF0_RST               0x0
#define DFS_RST                0x0

__INLINE void fmc_ctrl0_pack(uint8_t spi_hyperbus_en, uint8_t spi_frf, uint8_t cfs, uint8_t sste, uint8_t srl, uint8_t slv_oe, uint8_t tmod, uint8_t scpol, uint8_t scpha, uint8_t frf0, uint8_t dfs)
{
    ASSERT_ERR(((spi_hyperbus_en << 24) & ~0x01000000) == 0);
    ASSERT_ERR(((spi_frf << 22) & ~0x00C00000) == 0);
    ASSERT_ERR(((cfs << 16) & ~0x000F0000) == 0);
    ASSERT_ERR(((sste << 14) & ~0x00004000) == 0);
    ASSERT_ERR(((srl << 13) & ~0x00002000) == 0);
    ASSERT_ERR(((slv_oe << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((tmod << 10) & ~0x00000C00) == 0);
    ASSERT_ERR(((scpol << 9) & ~0x00000200) == 0);
    ASSERT_ERR(((scpha << 8) & ~0x00000100) == 0);
    ASSERT_ERR(((frf0 << 6) & ~0x000000C0) == 0);
    ASSERT_ERR(((dfs << 0) & ~0x0000001F) == 0);
    FMC_CTRL0_REG =  (spi_hyperbus_en << 24) | (spi_frf << 22) | (cfs << 16) | (sste << 14) | (srl << 13) | (slv_oe << 12) | (tmod << 10) | (scpol << 9) | (scpha << 8) | (frf0 << 6) | (dfs << 0);
}

__INLINE void fmc_ctrl0_unpack(uint8_t* spi_hyperbus_en, uint8_t* spi_frf, uint8_t* cfs, uint8_t* sste, uint8_t* srl, uint8_t* slv_oe, uint8_t* tmod, uint8_t* scpol, uint8_t* scpha, uint8_t* frf0, uint8_t* dfs)
{
    uint32_t localVal = FMC_CTRL0_REG;

    *spi_hyperbus_en = (localVal & 0x01000000) >> 24;
    *spi_frf = (localVal & 0x00C00000) >> 22;
    *cfs = (localVal & 0x000F0000) >> 16;
    *sste = (localVal & 0x00004000) >> 14;
    *srl = (localVal & 0x00002000) >> 13;
    *slv_oe = (localVal & 0x00001000) >> 12;
    *tmod = (localVal & 0x00000C00) >> 10;
    *scpol = (localVal & 0x00000200) >> 9;
    *scpha = (localVal & 0x00000100) >> 8;
    *frf0 = (localVal & 0x000000C0) >> 6;
    *dfs = (localVal & 0x0000001F) >> 0;
}

__INLINE uint8_t fmc_ctrl0__spi_hyperbus_en__getf(void)
{
    uint32_t localVal = FMC_CTRL0_REG;
    return ((localVal & 0x01000000) >> 24);
}

__INLINE void fmc_ctrl0__spi_hyperbus_en__setf(uint8_t spi_hyperbus_en)
{
    ASSERT_ERR(((spi_hyperbus_en << 24) & ~0x01000000) == 0);
    FMC_CTRL0_REG = (FMC_CTRL0_REG & ~0x01000000) | (spi_hyperbus_en << 24);
}

__INLINE uint8_t fmc_ctrl0__spi_frf__getf(void)
{
    uint32_t localVal = FMC_CTRL0_REG;
    return ((localVal & 0x00C00000) >> 22);
}

__INLINE void fmc_ctrl0__spi_frf__setf(uint8_t spi_frf)
{
    ASSERT_ERR(((spi_frf << 22) & ~0x00C00000) == 0);
    FMC_CTRL0_REG = (FMC_CTRL0_REG & ~0x00C00000) | (spi_frf << 22);
}

__INLINE uint8_t fmc_ctrl0__cfs__getf(void)
{
    uint32_t localVal = FMC_CTRL0_REG;
    return ((localVal & 0x000F0000) >> 16);
}

__INLINE void fmc_ctrl0__cfs__setf(uint8_t cfs)
{
    ASSERT_ERR(((cfs << 16) & ~0x000F0000) == 0);
    FMC_CTRL0_REG = (FMC_CTRL0_REG & ~0x000F0000) | (cfs << 16);
}

__INLINE uint8_t fmc_ctrl0__sste__getf(void)
{
    uint32_t localVal = FMC_CTRL0_REG;
    return ((localVal & 0x00004000) >> 14);
}

__INLINE void fmc_ctrl0__sste__setf(uint8_t sste)
{
    ASSERT_ERR(((sste << 14) & ~0x00004000) == 0);
    FMC_CTRL0_REG = (FMC_CTRL0_REG & ~0x00004000) | (sste << 14);
}

__INLINE uint8_t fmc_ctrl0__srl__getf(void)
{
    uint32_t localVal = FMC_CTRL0_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE void fmc_ctrl0__srl__setf(uint8_t srl)
{
    ASSERT_ERR(((srl << 13) & ~0x00002000) == 0);
    FMC_CTRL0_REG = (FMC_CTRL0_REG & ~0x00002000) | (srl << 13);
}

__INLINE uint8_t fmc_ctrl0__slv_oe__getf(void)
{
    uint32_t localVal = FMC_CTRL0_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void fmc_ctrl0__slv_oe__setf(uint8_t slv_oe)
{
    ASSERT_ERR(((slv_oe << 12) & ~0x00001000) == 0);
    FMC_CTRL0_REG = (FMC_CTRL0_REG & ~0x00001000) | (slv_oe << 12);
}

__INLINE uint8_t fmc_ctrl0__tmod__getf(void)
{
    uint32_t localVal = FMC_CTRL0_REG;
    return ((localVal & 0x00000C00) >> 10);
}

__INLINE void fmc_ctrl0__tmod__setf(uint8_t tmod)
{
    ASSERT_ERR(((tmod << 10) & ~0x00000C00) == 0);
    FMC_CTRL0_REG = (FMC_CTRL0_REG & ~0x00000C00) | (tmod << 10);
}

__INLINE uint8_t fmc_ctrl0__scpol__getf(void)
{
    uint32_t localVal = FMC_CTRL0_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE void fmc_ctrl0__scpol__setf(uint8_t scpol)
{
    ASSERT_ERR(((scpol << 9) & ~0x00000200) == 0);
    FMC_CTRL0_REG = (FMC_CTRL0_REG & ~0x00000200) | (scpol << 9);
}

__INLINE uint8_t fmc_ctrl0__scpha__getf(void)
{
    uint32_t localVal = FMC_CTRL0_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE void fmc_ctrl0__scpha__setf(uint8_t scpha)
{
    ASSERT_ERR(((scpha << 8) & ~0x00000100) == 0);
    FMC_CTRL0_REG = (FMC_CTRL0_REG & ~0x00000100) | (scpha << 8);
}

__INLINE uint8_t fmc_ctrl0__frf0__getf(void)
{
    uint32_t localVal = FMC_CTRL0_REG;
    return ((localVal & 0x000000C0) >> 6);
}

__INLINE void fmc_ctrl0__frf0__setf(uint8_t frf0)
{
    ASSERT_ERR(((frf0 << 6) & ~0x000000C0) == 0);
    FMC_CTRL0_REG = (FMC_CTRL0_REG & ~0x000000C0) | (frf0 << 6);
}

__INLINE uint8_t fmc_ctrl0__dfs__getf(void)
{
    uint32_t localVal = FMC_CTRL0_REG;
    return ((localVal & 0x0000001F) >> 0);
}

__INLINE void fmc_ctrl0__dfs__setf(uint8_t dfs)
{
    ASSERT_ERR(((dfs << 0) & ~0x0000001F) == 0);
    FMC_CTRL0_REG = (FMC_CTRL0_REG & ~0x0000001F) | (dfs << 0);
}

/**
 * @brief FMC_CTRL1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00                  NDF   0x0
 * </pre>
 */
#define FMC_CTRL1_REG    (*(volatile uint32_t *)(0x51000004))
#define FMC_CTRL1_ADDR   0x51000004
#define FMC_CTRL1_OFFSET 0x00000004

__INLINE uint32_t fmc_ctrl1_get(void)
{
    return FMC_CTRL1_REG;
}

__INLINE void fmc_ctrl1_set(uint32_t value)
{
    FMC_CTRL1_REG = value;
}

// field definitions
#define NDF_MASK   0x0000FFFF
#define NDF_LSB    0
#define NDF_WIDTH  0x00000010

#define NDF_RST    0x0

__INLINE uint16_t fmc_ctrl1__ndf__getf(void)
{
    uint32_t localVal = FMC_CTRL1_REG;
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_ctrl1__ndf__setf(uint16_t ndf)
{
    ASSERT_ERR(((ndf << 0) & ~0x0000FFFF) == 0);
    FMC_CTRL1_REG = ndf << 0;
}

/**
 * @brief FMC_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00              SSIC_EN   0
 * </pre>
 */
#define FMC_EN_REG    (*(volatile uint32_t *)(0x51000008))
#define FMC_EN_ADDR   0x51000008
#define FMC_EN_OFFSET 0x00000008

__INLINE uint32_t fmc_en_get(void)
{
    return FMC_EN_REG;
}

__INLINE void fmc_en_set(uint32_t value)
{
    FMC_EN_REG = value;
}

// field definitions
#define SSIC_EN_BIT    0x00000001
#define SSIC_EN_POS    0

#define SSIC_EN_RST    0x0

__INLINE uint8_t fmc_en__ssic_en__getf(void)
{
    uint32_t localVal = FMC_EN_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_en__ssic_en__setf(uint8_t ssic_en)
{
    ASSERT_ERR(((ssic_en << 0) & ~0x00000001) == 0);
    FMC_EN_REG = ssic_en << 0;
}

/**
 * @brief FMC_SE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00                  SS0   0
 * </pre>
 */
#define FMC_SE_REG    (*(volatile uint32_t *)(0x51000010))
#define FMC_SE_ADDR   0x51000010
#define FMC_SE_OFFSET 0x00000010

__INLINE uint32_t fmc_se_get(void)
{
    return FMC_SE_REG;
}

__INLINE void fmc_se_set(uint32_t value)
{
    FMC_SE_REG = value;
}

// field definitions
#define SS0_BIT    0x00000001
#define SS0_POS    0

#define SS0_RST    0x0

__INLINE uint8_t fmc_se__ss0__getf(void)
{
    uint32_t localVal = FMC_SE_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_se__ss0__setf(uint8_t ss0)
{
    ASSERT_ERR(((ss0 << 0) & ~0x00000001) == 0);
    FMC_SE_REG = ss0 << 0;
}

/**
 * @brief FMC_BAUD register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00                SCKDV   0x0
 * </pre>
 */
#define FMC_BAUD_REG    (*(volatile uint32_t *)(0x51000014))
#define FMC_BAUD_ADDR   0x51000014
#define FMC_BAUD_OFFSET 0x00000014

__INLINE uint32_t fmc_baud_get(void)
{
    return FMC_BAUD_REG;
}

__INLINE void fmc_baud_set(uint32_t value)
{
    FMC_BAUD_REG = value;
}

// field definitions
#define SCKDV_MASK   0x0000FFFF
#define SCKDV_LSB    0
#define SCKDV_WIDTH  0x00000010

#define SCKDV_RST    0x0

__INLINE uint16_t fmc_baud__sckdv__getf(void)
{
    uint32_t localVal = FMC_BAUD_REG;
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_baud__sckdv__setf(uint16_t sckdv)
{
    ASSERT_ERR(((sckdv << 0) & ~0x0000FFFF) == 0);
    FMC_BAUD_REG = sckdv << 0;
}

/**
 * @brief FMC_TXFTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  04:00                  TFT   0x0
 * </pre>
 */
#define FMC_TXFTL_REG    (*(volatile uint32_t *)(0x51000018))
#define FMC_TXFTL_ADDR   0x51000018
#define FMC_TXFTL_OFFSET 0x00000018

__INLINE uint32_t fmc_txftl_get(void)
{
    return FMC_TXFTL_REG;
}

__INLINE void fmc_txftl_set(uint32_t value)
{
    FMC_TXFTL_REG = value;
}

// field definitions
#define TFT_MASK   0x0000001F
#define TFT_LSB    0
#define TFT_WIDTH  0x00000005

#define TFT_RST    0x0

__INLINE uint8_t fmc_txftl__tft__getf(void)
{
    uint32_t localVal = FMC_TXFTL_REG;
    ASSERT_ERR((localVal & ~0x0000001F) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_txftl__tft__setf(uint8_t tft)
{
    ASSERT_ERR(((tft << 0) & ~0x0000001F) == 0);
    FMC_TXFTL_REG = tft << 0;
}

/**
 * @brief FMC_RXFTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  02:00                  RFT   0x0
 * </pre>
 */
#define FMC_RXFTL_REG    (*(volatile uint32_t *)(0x5100001C))
#define FMC_RXFTL_ADDR   0x5100001C
#define FMC_RXFTL_OFFSET 0x0000001C

__INLINE uint32_t fmc_rxftl_get(void)
{
    return FMC_RXFTL_REG;
}

__INLINE void fmc_rxftl_set(uint32_t value)
{
    FMC_RXFTL_REG = value;
}

// field definitions
#define RFT_MASK   0x00000007
#define RFT_LSB    0
#define RFT_WIDTH  0x00000003

#define RFT_RST    0x0

__INLINE uint8_t fmc_rxftl__rft__getf(void)
{
    uint32_t localVal = FMC_RXFTL_REG;
    ASSERT_ERR((localVal & ~0x00000007) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_rxftl__rft__setf(uint8_t rft)
{
    ASSERT_ERR(((rft << 0) & ~0x00000007) == 0);
    FMC_RXFTL_REG = rft << 0;
}

/**
 * @brief FMC_TXFL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  05:00                TXTFL   0x0
 * </pre>
 */
#define FMC_TXFL_REG    (*(volatile uint32_t *)(0x51000020))
#define FMC_TXFL_ADDR   0x51000020
#define FMC_TXFL_OFFSET 0x00000020

__INLINE uint32_t fmc_txfl_get(void)
{
    return FMC_TXFL_REG;
}

__INLINE void fmc_txfl_set(uint32_t value)
{
    FMC_TXFL_REG = value;
}

// field definitions
#define TXTFL_MASK   0x0000003F
#define TXTFL_LSB    0
#define TXTFL_WIDTH  0x00000006

#define TXTFL_RST    0x0

__INLINE uint8_t fmc_txfl__txtfl__getf(void)
{
    uint32_t localVal = FMC_TXFL_REG;
    ASSERT_ERR((localVal & ~0x0000003F) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_txfl__txtfl__setf(uint8_t txtfl)
{
    ASSERT_ERR(((txtfl << 0) & ~0x0000003F) == 0);
    FMC_TXFL_REG = txtfl << 0;
}

/**
 * @brief FMC_RXFL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  05:00                RXTFL   0x0
 * </pre>
 */
#define FMC_RXFL_REG    (*(volatile uint32_t *)(0x51000024))
#define FMC_RXFL_ADDR   0x51000024
#define FMC_RXFL_OFFSET 0x00000024

__INLINE uint32_t fmc_rxfl_get(void)
{
    return FMC_RXFL_REG;
}

__INLINE void fmc_rxfl_set(uint32_t value)
{
    FMC_RXFL_REG = value;
}

// field definitions
#define RXTFL_MASK   0x0000003F
#define RXTFL_LSB    0
#define RXTFL_WIDTH  0x00000006

#define RXTFL_RST    0x0

__INLINE uint8_t fmc_rxfl__rxtfl__getf(void)
{
    uint32_t localVal = FMC_RXFL_REG;
    ASSERT_ERR((localVal & ~0x0000003F) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_rxfl__rxtfl__setf(uint8_t rxtfl)
{
    ASSERT_ERR(((rxtfl << 0) & ~0x0000003F) == 0);
    FMC_RXFL_REG = rxtfl << 0;
}

/**
 * @brief FMC_STS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     05                  TXE   0
 *     04                  RFF   0
 *     03                 RFNE   0
 *     02                  TFE   0
 *     01                 TFNF   0
 *     00                 BUSY   0
 * </pre>
 */
#define FMC_STS_REG    (*(volatile uint32_t *)(0x51000028))
#define FMC_STS_ADDR   0x51000028
#define FMC_STS_OFFSET 0x00000028

__INLINE uint32_t fmc_sts_get(void)
{
    return FMC_STS_REG;
}

__INLINE void fmc_sts_set(uint32_t value)
{
    FMC_STS_REG = value;
}

// field definitions
#define TXE_BIT     0x00000020
#define TXE_POS     5
#define RFF_BIT     0x00000010
#define RFF_POS     4
#define RFNE_BIT    0x00000008
#define RFNE_POS    3
#define TFE_BIT     0x00000004
#define TFE_POS     2
#define TFNF_BIT    0x00000002
#define TFNF_POS    1
#define BUSY_BIT    0x00000001
#define BUSY_POS    0

#define TXE_RST     0x0
#define RFF_RST     0x0
#define RFNE_RST    0x0
#define TFE_RST     0x0
#define TFNF_RST    0x0
#define BUSY_RST    0x0

__INLINE void fmc_sts_pack(uint8_t txe, uint8_t rff, uint8_t rfne, uint8_t tfe, uint8_t tfnf, uint8_t busy)
{
    ASSERT_ERR(((txe << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((rff << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((rfne << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((tfe << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((tfnf << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((busy << 0) & ~0x00000001) == 0);
    FMC_STS_REG =  (txe << 5) | (rff << 4) | (rfne << 3) | (tfe << 2) | (tfnf << 1) | (busy << 0);
}

__INLINE void fmc_sts_unpack(uint8_t* txe, uint8_t* rff, uint8_t* rfne, uint8_t* tfe, uint8_t* tfnf, uint8_t* busy)
{
    uint32_t localVal = FMC_STS_REG;

    *txe = (localVal & 0x00000020) >> 5;
    *rff = (localVal & 0x00000010) >> 4;
    *rfne = (localVal & 0x00000008) >> 3;
    *tfe = (localVal & 0x00000004) >> 2;
    *tfnf = (localVal & 0x00000002) >> 1;
    *busy = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t fmc_sts__txe__getf(void)
{
    uint32_t localVal = FMC_STS_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void fmc_sts__txe__setf(uint8_t txe)
{
    ASSERT_ERR(((txe << 5) & ~0x00000020) == 0);
    FMC_STS_REG = (FMC_STS_REG & ~0x00000020) | (txe << 5);
}

__INLINE uint8_t fmc_sts__rff__getf(void)
{
    uint32_t localVal = FMC_STS_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void fmc_sts__rff__setf(uint8_t rff)
{
    ASSERT_ERR(((rff << 4) & ~0x00000010) == 0);
    FMC_STS_REG = (FMC_STS_REG & ~0x00000010) | (rff << 4);
}

__INLINE uint8_t fmc_sts__rfne__getf(void)
{
    uint32_t localVal = FMC_STS_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void fmc_sts__rfne__setf(uint8_t rfne)
{
    ASSERT_ERR(((rfne << 3) & ~0x00000008) == 0);
    FMC_STS_REG = (FMC_STS_REG & ~0x00000008) | (rfne << 3);
}

__INLINE uint8_t fmc_sts__tfe__getf(void)
{
    uint32_t localVal = FMC_STS_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void fmc_sts__tfe__setf(uint8_t tfe)
{
    ASSERT_ERR(((tfe << 2) & ~0x00000004) == 0);
    FMC_STS_REG = (FMC_STS_REG & ~0x00000004) | (tfe << 2);
}

__INLINE uint8_t fmc_sts__tfnf__getf(void)
{
    uint32_t localVal = FMC_STS_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void fmc_sts__tfnf__setf(uint8_t tfnf)
{
    ASSERT_ERR(((tfnf << 1) & ~0x00000002) == 0);
    FMC_STS_REG = (FMC_STS_REG & ~0x00000002) | (tfnf << 1);
}

__INLINE uint8_t fmc_sts__busy__getf(void)
{
    uint32_t localVal = FMC_STS_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void fmc_sts__busy__setf(uint8_t busy)
{
    ASSERT_ERR(((busy << 0) & ~0x00000001) == 0);
    FMC_STS_REG = (FMC_STS_REG & ~0x00000001) | (busy << 0);
}

/**
 * @brief FMC_IE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04                RXFIE   0
 *     03                RXOIE   0
 *     02                RXUIE   0
 *     01                TXOIE   0
 *     00                TXEIE   0
 * </pre>
 */
#define FMC_IE_REG    (*(volatile uint32_t *)(0x5100002C))
#define FMC_IE_ADDR   0x5100002C
#define FMC_IE_OFFSET 0x0000002C

__INLINE uint32_t fmc_ie_get(void)
{
    return FMC_IE_REG;
}

__INLINE void fmc_ie_set(uint32_t value)
{
    FMC_IE_REG = value;
}

// field definitions
#define RXFIE_BIT    0x00000010
#define RXFIE_POS    4
#define RXOIE_BIT    0x00000008
#define RXOIE_POS    3
#define RXUIE_BIT    0x00000004
#define RXUIE_POS    2
#define TXOIE_BIT    0x00000002
#define TXOIE_POS    1
#define TXEIE_BIT    0x00000001
#define TXEIE_POS    0

#define RXFIE_RST    0x0
#define RXOIE_RST    0x0
#define RXUIE_RST    0x0
#define TXOIE_RST    0x0
#define TXEIE_RST    0x0

__INLINE void fmc_ie_pack(uint8_t rxfie, uint8_t rxoie, uint8_t rxuie, uint8_t txoie, uint8_t txeie)
{
    ASSERT_ERR(((rxfie << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((rxoie << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((rxuie << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((txoie << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((txeie << 0) & ~0x00000001) == 0);
    FMC_IE_REG =  (rxfie << 4) | (rxoie << 3) | (rxuie << 2) | (txoie << 1) | (txeie << 0);
}

__INLINE void fmc_ie_unpack(uint8_t* rxfie, uint8_t* rxoie, uint8_t* rxuie, uint8_t* txoie, uint8_t* txeie)
{
    uint32_t localVal = FMC_IE_REG;

    *rxfie = (localVal & 0x00000010) >> 4;
    *rxoie = (localVal & 0x00000008) >> 3;
    *rxuie = (localVal & 0x00000004) >> 2;
    *txoie = (localVal & 0x00000002) >> 1;
    *txeie = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t fmc_ie__rxfie__getf(void)
{
    uint32_t localVal = FMC_IE_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void fmc_ie__rxfie__setf(uint8_t rxfie)
{
    ASSERT_ERR(((rxfie << 4) & ~0x00000010) == 0);
    FMC_IE_REG = (FMC_IE_REG & ~0x00000010) | (rxfie << 4);
}

__INLINE uint8_t fmc_ie__rxoie__getf(void)
{
    uint32_t localVal = FMC_IE_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void fmc_ie__rxoie__setf(uint8_t rxoie)
{
    ASSERT_ERR(((rxoie << 3) & ~0x00000008) == 0);
    FMC_IE_REG = (FMC_IE_REG & ~0x00000008) | (rxoie << 3);
}

__INLINE uint8_t fmc_ie__rxuie__getf(void)
{
    uint32_t localVal = FMC_IE_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void fmc_ie__rxuie__setf(uint8_t rxuie)
{
    ASSERT_ERR(((rxuie << 2) & ~0x00000004) == 0);
    FMC_IE_REG = (FMC_IE_REG & ~0x00000004) | (rxuie << 2);
}

__INLINE uint8_t fmc_ie__txoie__getf(void)
{
    uint32_t localVal = FMC_IE_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void fmc_ie__txoie__setf(uint8_t txoie)
{
    ASSERT_ERR(((txoie << 1) & ~0x00000002) == 0);
    FMC_IE_REG = (FMC_IE_REG & ~0x00000002) | (txoie << 1);
}

__INLINE uint8_t fmc_ie__txeie__getf(void)
{
    uint32_t localVal = FMC_IE_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void fmc_ie__txeie__setf(uint8_t txeie)
{
    ASSERT_ERR(((txeie << 0) & ~0x00000001) == 0);
    FMC_IE_REG = (FMC_IE_REG & ~0x00000001) | (txeie << 0);
}

/**
 * @brief FMC_IS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04                RXFIS   0
 *     03                RXOIS   0
 *     02                RXUIS   0
 *     01                TXOIS   0
 *     00                TXEIS   0
 * </pre>
 */
#define FMC_IS_REG    (*(volatile uint32_t *)(0x51000030))
#define FMC_IS_ADDR   0x51000030
#define FMC_IS_OFFSET 0x00000030

__INLINE uint32_t fmc_is_get(void)
{
    return FMC_IS_REG;
}

__INLINE void fmc_is_set(uint32_t value)
{
    FMC_IS_REG = value;
}

// field definitions
#define RXFIS_BIT    0x00000010
#define RXFIS_POS    4
#define RXOIS_BIT    0x00000008
#define RXOIS_POS    3
#define RXUIS_BIT    0x00000004
#define RXUIS_POS    2
#define TXOIS_BIT    0x00000002
#define TXOIS_POS    1
#define TXEIS_BIT    0x00000001
#define TXEIS_POS    0

#define RXFIS_RST    0x0
#define RXOIS_RST    0x0
#define RXUIS_RST    0x0
#define TXOIS_RST    0x0
#define TXEIS_RST    0x0

__INLINE void fmc_is_pack(uint8_t rxfis, uint8_t rxois, uint8_t rxuis, uint8_t txois, uint8_t txeis)
{
    ASSERT_ERR(((rxfis << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((rxois << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((rxuis << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((txois << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((txeis << 0) & ~0x00000001) == 0);
    FMC_IS_REG =  (rxfis << 4) | (rxois << 3) | (rxuis << 2) | (txois << 1) | (txeis << 0);
}

__INLINE void fmc_is_unpack(uint8_t* rxfis, uint8_t* rxois, uint8_t* rxuis, uint8_t* txois, uint8_t* txeis)
{
    uint32_t localVal = FMC_IS_REG;

    *rxfis = (localVal & 0x00000010) >> 4;
    *rxois = (localVal & 0x00000008) >> 3;
    *rxuis = (localVal & 0x00000004) >> 2;
    *txois = (localVal & 0x00000002) >> 1;
    *txeis = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t fmc_is__rxfis__getf(void)
{
    uint32_t localVal = FMC_IS_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void fmc_is__rxfis__setf(uint8_t rxfis)
{
    ASSERT_ERR(((rxfis << 4) & ~0x00000010) == 0);
    FMC_IS_REG = (FMC_IS_REG & ~0x00000010) | (rxfis << 4);
}

__INLINE uint8_t fmc_is__rxois__getf(void)
{
    uint32_t localVal = FMC_IS_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void fmc_is__rxois__setf(uint8_t rxois)
{
    ASSERT_ERR(((rxois << 3) & ~0x00000008) == 0);
    FMC_IS_REG = (FMC_IS_REG & ~0x00000008) | (rxois << 3);
}

__INLINE uint8_t fmc_is__rxuis__getf(void)
{
    uint32_t localVal = FMC_IS_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void fmc_is__rxuis__setf(uint8_t rxuis)
{
    ASSERT_ERR(((rxuis << 2) & ~0x00000004) == 0);
    FMC_IS_REG = (FMC_IS_REG & ~0x00000004) | (rxuis << 2);
}

__INLINE uint8_t fmc_is__txois__getf(void)
{
    uint32_t localVal = FMC_IS_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void fmc_is__txois__setf(uint8_t txois)
{
    ASSERT_ERR(((txois << 1) & ~0x00000002) == 0);
    FMC_IS_REG = (FMC_IS_REG & ~0x00000002) | (txois << 1);
}

__INLINE uint8_t fmc_is__txeis__getf(void)
{
    uint32_t localVal = FMC_IS_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void fmc_is__txeis__setf(uint8_t txeis)
{
    ASSERT_ERR(((txeis << 0) & ~0x00000001) == 0);
    FMC_IS_REG = (FMC_IS_REG & ~0x00000001) | (txeis << 0);
}

/**
 * @brief FMC_RIS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04                RXFIR   0
 *     03                RXOIR   0
 *     02                RXUIR   0
 *     01                TXOIR   0
 *     00                TXEIR   0
 * </pre>
 */
#define FMC_RIS_REG    (*(volatile uint32_t *)(0x51000034))
#define FMC_RIS_ADDR   0x51000034
#define FMC_RIS_OFFSET 0x00000034

__INLINE uint32_t fmc_ris_get(void)
{
    return FMC_RIS_REG;
}

__INLINE void fmc_ris_set(uint32_t value)
{
    FMC_RIS_REG = value;
}

// field definitions
#define RXFIR_BIT    0x00000010
#define RXFIR_POS    4
#define RXOIR_BIT    0x00000008
#define RXOIR_POS    3
#define RXUIR_BIT    0x00000004
#define RXUIR_POS    2
#define TXOIR_BIT    0x00000002
#define TXOIR_POS    1
#define TXEIR_BIT    0x00000001
#define TXEIR_POS    0

#define RXFIR_RST    0x0
#define RXOIR_RST    0x0
#define RXUIR_RST    0x0
#define TXOIR_RST    0x0
#define TXEIR_RST    0x0

__INLINE void fmc_ris_pack(uint8_t rxfir, uint8_t rxoir, uint8_t rxuir, uint8_t txoir, uint8_t txeir)
{
    ASSERT_ERR(((rxfir << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((rxoir << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((rxuir << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((txoir << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((txeir << 0) & ~0x00000001) == 0);
    FMC_RIS_REG =  (rxfir << 4) | (rxoir << 3) | (rxuir << 2) | (txoir << 1) | (txeir << 0);
}

__INLINE void fmc_ris_unpack(uint8_t* rxfir, uint8_t* rxoir, uint8_t* rxuir, uint8_t* txoir, uint8_t* txeir)
{
    uint32_t localVal = FMC_RIS_REG;

    *rxfir = (localVal & 0x00000010) >> 4;
    *rxoir = (localVal & 0x00000008) >> 3;
    *rxuir = (localVal & 0x00000004) >> 2;
    *txoir = (localVal & 0x00000002) >> 1;
    *txeir = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t fmc_ris__rxfir__getf(void)
{
    uint32_t localVal = FMC_RIS_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void fmc_ris__rxfir__setf(uint8_t rxfir)
{
    ASSERT_ERR(((rxfir << 4) & ~0x00000010) == 0);
    FMC_RIS_REG = (FMC_RIS_REG & ~0x00000010) | (rxfir << 4);
}

__INLINE uint8_t fmc_ris__rxoir__getf(void)
{
    uint32_t localVal = FMC_RIS_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void fmc_ris__rxoir__setf(uint8_t rxoir)
{
    ASSERT_ERR(((rxoir << 3) & ~0x00000008) == 0);
    FMC_RIS_REG = (FMC_RIS_REG & ~0x00000008) | (rxoir << 3);
}

__INLINE uint8_t fmc_ris__rxuir__getf(void)
{
    uint32_t localVal = FMC_RIS_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void fmc_ris__rxuir__setf(uint8_t rxuir)
{
    ASSERT_ERR(((rxuir << 2) & ~0x00000004) == 0);
    FMC_RIS_REG = (FMC_RIS_REG & ~0x00000004) | (rxuir << 2);
}

__INLINE uint8_t fmc_ris__txoir__getf(void)
{
    uint32_t localVal = FMC_RIS_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void fmc_ris__txoir__setf(uint8_t txoir)
{
    ASSERT_ERR(((txoir << 1) & ~0x00000002) == 0);
    FMC_RIS_REG = (FMC_RIS_REG & ~0x00000002) | (txoir << 1);
}

__INLINE uint8_t fmc_ris__txeir__getf(void)
{
    uint32_t localVal = FMC_RIS_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void fmc_ris__txeir__setf(uint8_t txeir)
{
    ASSERT_ERR(((txeir << 0) & ~0x00000001) == 0);
    FMC_RIS_REG = (FMC_RIS_REG & ~0x00000001) | (txeir << 0);
}

/**
 * @brief FMC_TXOIC register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00                TXOIC   0
 * </pre>
 */
#define FMC_TXOIC_REG    (*(volatile uint32_t *)(0x51000038))
#define FMC_TXOIC_ADDR   0x51000038
#define FMC_TXOIC_OFFSET 0x00000038

__INLINE uint32_t fmc_txoic_get(void)
{
    return FMC_TXOIC_REG;
}

__INLINE void fmc_txoic_set(uint32_t value)
{
    FMC_TXOIC_REG = value;
}

// field definitions
#define TXOIC_BIT    0x00000001
#define TXOIC_POS    0

#define TXOIC_RST    0x0

__INLINE uint8_t fmc_txoic__txoic__getf(void)
{
    uint32_t localVal = FMC_TXOIC_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_txoic__txoic__setf(uint8_t txoic)
{
    ASSERT_ERR(((txoic << 0) & ~0x00000001) == 0);
    FMC_TXOIC_REG = txoic << 0;
}

/**
 * @brief FMC_RXOIC register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00                RXOIC   0
 * </pre>
 */
#define FMC_RXOIC_REG    (*(volatile uint32_t *)(0x5100003C))
#define FMC_RXOIC_ADDR   0x5100003C
#define FMC_RXOIC_OFFSET 0x0000003C

__INLINE uint32_t fmc_rxoic_get(void)
{
    return FMC_RXOIC_REG;
}

__INLINE void fmc_rxoic_set(uint32_t value)
{
    FMC_RXOIC_REG = value;
}

// field definitions
#define RXOIC_BIT    0x00000001
#define RXOIC_POS    0

#define RXOIC_RST    0x0

__INLINE uint8_t fmc_rxoic__rxoic__getf(void)
{
    uint32_t localVal = FMC_RXOIC_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_rxoic__rxoic__setf(uint8_t rxoic)
{
    ASSERT_ERR(((rxoic << 0) & ~0x00000001) == 0);
    FMC_RXOIC_REG = rxoic << 0;
}

/**
 * @brief FMC_RXUIC register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00                RXUIC   0
 * </pre>
 */
#define FMC_RXUIC_REG    (*(volatile uint32_t *)(0x51000040))
#define FMC_RXUIC_ADDR   0x51000040
#define FMC_RXUIC_OFFSET 0x00000040

__INLINE uint32_t fmc_rxuic_get(void)
{
    return FMC_RXUIC_REG;
}

__INLINE void fmc_rxuic_set(uint32_t value)
{
    FMC_RXUIC_REG = value;
}

// field definitions
#define RXUIC_BIT    0x00000001
#define RXUIC_POS    0

#define RXUIC_RST    0x0

__INLINE uint8_t fmc_rxuic__rxuic__getf(void)
{
    uint32_t localVal = FMC_RXUIC_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_rxuic__rxuic__setf(uint8_t rxuic)
{
    ASSERT_ERR(((rxuic << 0) & ~0x00000001) == 0);
    FMC_RXUIC_REG = rxuic << 0;
}

/**
 * @brief FMC_IC register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00                   IC   0
 * </pre>
 */
#define FMC_IC_REG    (*(volatile uint32_t *)(0x51000048))
#define FMC_IC_ADDR   0x51000048
#define FMC_IC_OFFSET 0x00000048

__INLINE uint32_t fmc_ic_get(void)
{
    return FMC_IC_REG;
}

__INLINE void fmc_ic_set(uint32_t value)
{
    FMC_IC_REG = value;
}

// field definitions
#define IC_BIT    0x00000001
#define IC_POS    0

#define IC_RST    0x0

__INLINE uint8_t fmc_ic__ic__getf(void)
{
    uint32_t localVal = FMC_IC_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_ic__ic__setf(uint8_t ic)
{
    ASSERT_ERR(((ic << 0) & ~0x00000001) == 0);
    FMC_IC_REG = ic << 0;
}

/**
 * @brief FMC_DMAC register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     01                TDMAE   0
 *     00                RDMAE   0
 * </pre>
 */
#define FMC_DMAC_REG    (*(volatile uint32_t *)(0x5100004C))
#define FMC_DMAC_ADDR   0x5100004C
#define FMC_DMAC_OFFSET 0x0000004C

__INLINE uint32_t fmc_dmac_get(void)
{
    return FMC_DMAC_REG;
}

__INLINE void fmc_dmac_set(uint32_t value)
{
    FMC_DMAC_REG = value;
}

// field definitions
#define TDMAE_BIT    0x00000002
#define TDMAE_POS    1
#define RDMAE_BIT    0x00000001
#define RDMAE_POS    0

#define TDMAE_RST    0x0
#define RDMAE_RST    0x0

__INLINE void fmc_dmac_pack(uint8_t tdmae, uint8_t rdmae)
{
    ASSERT_ERR(((tdmae << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((rdmae << 0) & ~0x00000001) == 0);
    FMC_DMAC_REG =  (tdmae << 1) | (rdmae << 0);
}

__INLINE void fmc_dmac_unpack(uint8_t* tdmae, uint8_t* rdmae)
{
    uint32_t localVal = FMC_DMAC_REG;

    *tdmae = (localVal & 0x00000002) >> 1;
    *rdmae = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t fmc_dmac__tdmae__getf(void)
{
    uint32_t localVal = FMC_DMAC_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void fmc_dmac__tdmae__setf(uint8_t tdmae)
{
    ASSERT_ERR(((tdmae << 1) & ~0x00000002) == 0);
    FMC_DMAC_REG = (FMC_DMAC_REG & ~0x00000002) | (tdmae << 1);
}

__INLINE uint8_t fmc_dmac__rdmae__getf(void)
{
    uint32_t localVal = FMC_DMAC_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void fmc_dmac__rdmae__setf(uint8_t rdmae)
{
    ASSERT_ERR(((rdmae << 0) & ~0x00000001) == 0);
    FMC_DMAC_REG = (FMC_DMAC_REG & ~0x00000001) | (rdmae << 0);
}

/**
 * @brief FMC_DMATDL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  02:00               DMATDL   0x0
 * </pre>
 */
#define FMC_DMATDL_REG    (*(volatile uint32_t *)(0x51000050))
#define FMC_DMATDL_ADDR   0x51000050
#define FMC_DMATDL_OFFSET 0x00000050

__INLINE uint32_t fmc_dmatdl_get(void)
{
    return FMC_DMATDL_REG;
}

__INLINE void fmc_dmatdl_set(uint32_t value)
{
    FMC_DMATDL_REG = value;
}

// field definitions
#define DMATDL_MASK   0x00000007
#define DMATDL_LSB    0
#define DMATDL_WIDTH  0x00000003

#define DMATDL_RST    0x0

__INLINE uint8_t fmc_dmatdl__dmatdl__getf(void)
{
    uint32_t localVal = FMC_DMATDL_REG;
    ASSERT_ERR((localVal & ~0x00000007) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_dmatdl__dmatdl__setf(uint8_t dmatdl)
{
    ASSERT_ERR(((dmatdl << 0) & ~0x00000007) == 0);
    FMC_DMATDL_REG = dmatdl << 0;
}

/**
 * @brief FMC_DMARDL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  02:00               DMARDL   0x0
 * </pre>
 */
#define FMC_DMARDL_REG    (*(volatile uint32_t *)(0x51000054))
#define FMC_DMARDL_ADDR   0x51000054
#define FMC_DMARDL_OFFSET 0x00000054

__INLINE uint32_t fmc_dmardl_get(void)
{
    return FMC_DMARDL_REG;
}

__INLINE void fmc_dmardl_set(uint32_t value)
{
    FMC_DMARDL_REG = value;
}

// field definitions
#define DMARDL_MASK   0x00000007
#define DMARDL_LSB    0
#define DMARDL_WIDTH  0x00000003

#define DMARDL_RST    0x0

__INLINE uint8_t fmc_dmardl__dmardl__getf(void)
{
    uint32_t localVal = FMC_DMARDL_REG;
    ASSERT_ERR((localVal & ~0x00000007) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_dmardl__dmardl__setf(uint8_t dmardl)
{
    ASSERT_ERR(((dmardl << 0) & ~0x00000007) == 0);
    FMC_DMARDL_REG = dmardl << 0;
}

/**
 * @brief FMC_DATA register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00               FMC_DR   0x0
 * </pre>
 */
#define FMC_DATA_REG    (*(volatile uint32_t *)(0x51000060))
#define FMC_DATA_ADDR   0x51000060
#define FMC_DATA_OFFSET 0x00000060

__INLINE uint32_t fmc_data_get(void)
{
    return FMC_DATA_REG;
}

__INLINE void fmc_data_set(uint32_t value)
{
    FMC_DATA_REG = value;
}

// field definitions
#define FMC_DR_MASK   0xFFFFFFFF
#define FMC_DR_LSB    0
#define FMC_DR_WIDTH  0x00000020

#define FMC_DR_RST    0x0

__INLINE uint32_t fmc_data__fmc_dr__getf(void)
{
    uint32_t localVal = FMC_DATA_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_data__fmc_dr__setf(uint32_t fmc_dr)
{
    ASSERT_ERR(((fmc_dr << 0) & ~0xFFFFFFFF) == 0);
    FMC_DATA_REG = fmc_dr << 0;
}

/**
 * @brief FMC_SPI_CTRLR0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     30       CLK_STRETCH_EN   0
 *     29      XIP_PREFETCH_EN   0
 *  27:26             XIP_MBL0   0x0
 *     25      SPI_RXDS_SIG_EN   0
 *     24            SPI_DM_EN   0
 *     21   SSIC_XIP_CONT_XFER_EN   0
 *     20          XIP_INST_EN   0
 *     19           XIP_DFS_HC   0
 *     18          SPI_RXDS_EN   0
 *     17         INST_DDR_EN0   0
 *     16           SPI_DDR_EN   0
 *  15:11         WAIT_CYCLES0   0x0
 *  09:08              INST_L0   0x0
 *     07        XIP_MD_BIT_EN   0
 *  05:02              ADDR_L0   0x0
 *  01:00          TRANS_TYPE0   0x0
 * </pre>
 */
#define FMC_SPI_CTRLR0_REG    (*(volatile uint32_t *)(0x510000F4))
#define FMC_SPI_CTRLR0_ADDR   0x510000F4
#define FMC_SPI_CTRLR0_OFFSET 0x000000F4

__INLINE uint32_t fmc_spi_ctrlr0_get(void)
{
    return FMC_SPI_CTRLR0_REG;
}

__INLINE void fmc_spi_ctrlr0_set(uint32_t value)
{
    FMC_SPI_CTRLR0_REG = value;
}

// field definitions
#define CLK_STRETCH_EN_BIT           0x40000000
#define CLK_STRETCH_EN_POS           30
#define XIP_PREFETCH_EN_BIT          0x20000000
#define XIP_PREFETCH_EN_POS          29
#define XIP_MBL0_MASK                0x0C000000
#define XIP_MBL0_LSB                 26
#define XIP_MBL0_WIDTH               0x00000002
#define SPI_RXDS_SIG_EN_BIT          0x02000000
#define SPI_RXDS_SIG_EN_POS          25
#define SPI_DM_EN_BIT                0x01000000
#define SPI_DM_EN_POS                24
#define SSIC_XIP_CONT_XFER_EN_BIT    0x00200000
#define SSIC_XIP_CONT_XFER_EN_POS    21
#define XIP_INST_EN_BIT              0x00100000
#define XIP_INST_EN_POS              20
#define XIP_DFS_HC_BIT               0x00080000
#define XIP_DFS_HC_POS               19
#define SPI_RXDS_EN_BIT              0x00040000
#define SPI_RXDS_EN_POS              18
#define INST_DDR_EN0_BIT             0x00020000
#define INST_DDR_EN0_POS             17
#define SPI_DDR_EN_BIT               0x00010000
#define SPI_DDR_EN_POS               16
#define WAIT_CYCLES0_MASK            0x0000F800
#define WAIT_CYCLES0_LSB             11
#define WAIT_CYCLES0_WIDTH           0x00000005
#define INST_L0_MASK                 0x00000300
#define INST_L0_LSB                  8
#define INST_L0_WIDTH                0x00000002
#define XIP_MD_BIT_EN_BIT            0x00000080
#define XIP_MD_BIT_EN_POS            7
#define ADDR_L0_MASK                 0x0000003C
#define ADDR_L0_LSB                  2
#define ADDR_L0_WIDTH                0x00000004
#define TRANS_TYPE0_MASK             0x00000003
#define TRANS_TYPE0_LSB              0
#define TRANS_TYPE0_WIDTH            0x00000002

#define CLK_STRETCH_EN_RST           0x0
#define XIP_PREFETCH_EN_RST          0x0
#define XIP_MBL0_RST                 0x0
#define SPI_RXDS_SIG_EN_RST          0x0
#define SPI_DM_EN_RST                0x0
#define SSIC_XIP_CONT_XFER_EN_RST    0x0
#define XIP_INST_EN_RST              0x0
#define XIP_DFS_HC_RST               0x0
#define SPI_RXDS_EN_RST              0x0
#define INST_DDR_EN0_RST             0x0
#define SPI_DDR_EN_RST               0x0
#define WAIT_CYCLES0_RST             0x0
#define INST_L0_RST                  0x0
#define XIP_MD_BIT_EN_RST            0x0
#define ADDR_L0_RST                  0x0
#define TRANS_TYPE0_RST              0x0

__INLINE void fmc_spi_ctrlr0_pack(uint8_t clk_stretch_en, uint8_t spi_rxds_sig_en, uint8_t spi_dm_en, uint8_t spi_rxds_en, uint8_t inst_ddr_en0, uint8_t wait_cycles0, uint8_t inst_l0, uint8_t addr_l0, uint8_t trans_type0)
{
    ASSERT_ERR(((clk_stretch_en << 30) & ~0x40000000) == 0);
    ASSERT_ERR(((spi_rxds_sig_en << 25) & ~0x02000000) == 0);
    ASSERT_ERR(((spi_dm_en << 24) & ~0x01000000) == 0);
    ASSERT_ERR(((spi_rxds_en << 18) & ~0x00040000) == 0);
    ASSERT_ERR(((inst_ddr_en0 << 17) & ~0x00020000) == 0);
    ASSERT_ERR(((wait_cycles0 << 11) & ~0x0000F800) == 0);
    ASSERT_ERR(((inst_l0 << 8) & ~0x00000300) == 0);
    ASSERT_ERR(((addr_l0 << 2) & ~0x0000003C) == 0);
    ASSERT_ERR(((trans_type0 << 0) & ~0x00000003) == 0);
    FMC_SPI_CTRLR0_REG =  (clk_stretch_en << 30) | (spi_rxds_sig_en << 25) | (spi_dm_en << 24) | (spi_rxds_en << 18) | (inst_ddr_en0 << 17) | (wait_cycles0 << 11) | (inst_l0 << 8) | (addr_l0 << 2) | (trans_type0 << 0);
}

__INLINE void fmc_spi_ctrlr0_unpack(uint8_t* clk_stretch_en, uint8_t* xip_prefetch_en, uint8_t* xip_mbl0, uint8_t* spi_rxds_sig_en, uint8_t* spi_dm_en, uint8_t* ssic_xip_cont_xfer_en, uint8_t* xip_inst_en, uint8_t* xip_dfs_hc, uint8_t* spi_rxds_en, uint8_t* inst_ddr_en0, uint8_t* spi_ddr_en, uint8_t* wait_cycles0, uint8_t* inst_l0, uint8_t* xip_md_bit_en, uint8_t* addr_l0, uint8_t* trans_type0)
{
    uint32_t localVal = FMC_SPI_CTRLR0_REG;

    *clk_stretch_en = (localVal & 0x40000000) >> 30;
    *xip_prefetch_en = (localVal & 0x20000000) >> 29;
    *xip_mbl0 = (localVal & 0x0C000000) >> 26;
    *spi_rxds_sig_en = (localVal & 0x02000000) >> 25;
    *spi_dm_en = (localVal & 0x01000000) >> 24;
    *ssic_xip_cont_xfer_en = (localVal & 0x00200000) >> 21;
    *xip_inst_en = (localVal & 0x00100000) >> 20;
    *xip_dfs_hc = (localVal & 0x00080000) >> 19;
    *spi_rxds_en = (localVal & 0x00040000) >> 18;
    *inst_ddr_en0 = (localVal & 0x00020000) >> 17;
    *spi_ddr_en = (localVal & 0x00010000) >> 16;
    *wait_cycles0 = (localVal & 0x0000F800) >> 11;
    *inst_l0 = (localVal & 0x00000300) >> 8;
    *xip_md_bit_en = (localVal & 0x00000080) >> 7;
    *addr_l0 = (localVal & 0x0000003C) >> 2;
    *trans_type0 = (localVal & 0x00000003) >> 0;
}

__INLINE uint8_t fmc_spi_ctrlr0__clk_stretch_en__getf(void)
{
    uint32_t localVal = FMC_SPI_CTRLR0_REG;
    return ((localVal & 0x40000000) >> 30);
}

__INLINE void fmc_spi_ctrlr0__clk_stretch_en__setf(uint8_t clk_stretch_en)
{
    ASSERT_ERR(((clk_stretch_en << 30) & ~0x40000000) == 0);
    FMC_SPI_CTRLR0_REG = (FMC_SPI_CTRLR0_REG & ~0x40000000) | (clk_stretch_en << 30);
}

__INLINE uint8_t fmc_spi_ctrlr0__xip_prefetch_en__getf(void)
{
    uint32_t localVal = FMC_SPI_CTRLR0_REG;
    return ((localVal & 0x20000000) >> 29);
}

__INLINE uint8_t fmc_spi_ctrlr0__xip_mbl0__getf(void)
{
    uint32_t localVal = FMC_SPI_CTRLR0_REG;
    return ((localVal & 0x0C000000) >> 26);
}

__INLINE uint8_t fmc_spi_ctrlr0__spi_rxds_sig_en__getf(void)
{
    uint32_t localVal = FMC_SPI_CTRLR0_REG;
    return ((localVal & 0x02000000) >> 25);
}

__INLINE void fmc_spi_ctrlr0__spi_rxds_sig_en__setf(uint8_t spi_rxds_sig_en)
{
    ASSERT_ERR(((spi_rxds_sig_en << 25) & ~0x02000000) == 0);
    FMC_SPI_CTRLR0_REG = (FMC_SPI_CTRLR0_REG & ~0x02000000) | (spi_rxds_sig_en << 25);
}

__INLINE uint8_t fmc_spi_ctrlr0__spi_dm_en__getf(void)
{
    uint32_t localVal = FMC_SPI_CTRLR0_REG;
    return ((localVal & 0x01000000) >> 24);
}

__INLINE void fmc_spi_ctrlr0__spi_dm_en__setf(uint8_t spi_dm_en)
{
    ASSERT_ERR(((spi_dm_en << 24) & ~0x01000000) == 0);
    FMC_SPI_CTRLR0_REG = (FMC_SPI_CTRLR0_REG & ~0x01000000) | (spi_dm_en << 24);
}

__INLINE uint8_t fmc_spi_ctrlr0__ssic_xip_cont_xfer_en__getf(void)
{
    uint32_t localVal = FMC_SPI_CTRLR0_REG;
    return ((localVal & 0x00200000) >> 21);
}

__INLINE uint8_t fmc_spi_ctrlr0__xip_inst_en__getf(void)
{
    uint32_t localVal = FMC_SPI_CTRLR0_REG;
    return ((localVal & 0x00100000) >> 20);
}

__INLINE uint8_t fmc_spi_ctrlr0__xip_dfs_hc__getf(void)
{
    uint32_t localVal = FMC_SPI_CTRLR0_REG;
    return ((localVal & 0x00080000) >> 19);
}

__INLINE uint8_t fmc_spi_ctrlr0__spi_rxds_en__getf(void)
{
    uint32_t localVal = FMC_SPI_CTRLR0_REG;
    return ((localVal & 0x00040000) >> 18);
}

__INLINE void fmc_spi_ctrlr0__spi_rxds_en__setf(uint8_t spi_rxds_en)
{
    ASSERT_ERR(((spi_rxds_en << 18) & ~0x00040000) == 0);
    FMC_SPI_CTRLR0_REG = (FMC_SPI_CTRLR0_REG & ~0x00040000) | (spi_rxds_en << 18);
}

__INLINE uint8_t fmc_spi_ctrlr0__inst_ddr_en0__getf(void)
{
    uint32_t localVal = FMC_SPI_CTRLR0_REG;
    return ((localVal & 0x00020000) >> 17);
}

__INLINE void fmc_spi_ctrlr0__inst_ddr_en0__setf(uint8_t inst_ddr_en0)
{
    ASSERT_ERR(((inst_ddr_en0 << 17) & ~0x00020000) == 0);
    FMC_SPI_CTRLR0_REG = (FMC_SPI_CTRLR0_REG & ~0x00020000) | (inst_ddr_en0 << 17);
}

__INLINE uint8_t fmc_spi_ctrlr0__spi_ddr_en__getf(void)
{
    uint32_t localVal = FMC_SPI_CTRLR0_REG;
    return ((localVal & 0x00010000) >> 16);
}

__INLINE uint8_t fmc_spi_ctrlr0__wait_cycles0__getf(void)
{
    uint32_t localVal = FMC_SPI_CTRLR0_REG;
    return ((localVal & 0x0000F800) >> 11);
}

__INLINE void fmc_spi_ctrlr0__wait_cycles0__setf(uint8_t wait_cycles0)
{
    ASSERT_ERR(((wait_cycles0 << 11) & ~0x0000F800) == 0);
    FMC_SPI_CTRLR0_REG = (FMC_SPI_CTRLR0_REG & ~0x0000F800) | (wait_cycles0 << 11);
}

__INLINE uint8_t fmc_spi_ctrlr0__inst_l0__getf(void)
{
    uint32_t localVal = FMC_SPI_CTRLR0_REG;
    return ((localVal & 0x00000300) >> 8);
}

__INLINE void fmc_spi_ctrlr0__inst_l0__setf(uint8_t inst_l0)
{
    ASSERT_ERR(((inst_l0 << 8) & ~0x00000300) == 0);
    FMC_SPI_CTRLR0_REG = (FMC_SPI_CTRLR0_REG & ~0x00000300) | (inst_l0 << 8);
}

__INLINE uint8_t fmc_spi_ctrlr0__xip_md_bit_en__getf(void)
{
    uint32_t localVal = FMC_SPI_CTRLR0_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE uint8_t fmc_spi_ctrlr0__addr_l0__getf(void)
{
    uint32_t localVal = FMC_SPI_CTRLR0_REG;
    return ((localVal & 0x0000003C) >> 2);
}

__INLINE void fmc_spi_ctrlr0__addr_l0__setf(uint8_t addr_l0)
{
    ASSERT_ERR(((addr_l0 << 2) & ~0x0000003C) == 0);
    FMC_SPI_CTRLR0_REG = (FMC_SPI_CTRLR0_REG & ~0x0000003C) | (addr_l0 << 2);
}

__INLINE uint8_t fmc_spi_ctrlr0__trans_type0__getf(void)
{
    uint32_t localVal = FMC_SPI_CTRLR0_REG;
    return ((localVal & 0x00000003) >> 0);
}

__INLINE void fmc_spi_ctrlr0__trans_type0__setf(uint8_t trans_type0)
{
    ASSERT_ERR(((trans_type0 << 0) & ~0x00000003) == 0);
    FMC_SPI_CTRLR0_REG = (FMC_SPI_CTRLR0_REG & ~0x00000003) | (trans_type0 << 0);
}

/**
 * @brief FMC_XIP_INCR_INST register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00            INCR_INST   0x0
 * </pre>
 */
#define FMC_XIP_INCR_INST_REG    (*(volatile uint32_t *)(0x51000100))
#define FMC_XIP_INCR_INST_ADDR   0x51000100
#define FMC_XIP_INCR_INST_OFFSET 0x00000100

__INLINE uint32_t fmc_xip_incr_inst_get(void)
{
    return FMC_XIP_INCR_INST_REG;
}

__INLINE void fmc_xip_incr_inst_set(uint32_t value)
{
    FMC_XIP_INCR_INST_REG = value;
}

// field definitions
#define INCR_INST_MASK   0x0000FFFF
#define INCR_INST_LSB    0
#define INCR_INST_WIDTH  0x00000010

#define INCR_INST_RST    0x0

__INLINE uint16_t fmc_xip_incr_inst__incr_inst__getf(void)
{
    uint32_t localVal = FMC_XIP_INCR_INST_REG;
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_xip_incr_inst__incr_inst__setf(uint16_t incr_inst)
{
    ASSERT_ERR(((incr_inst << 0) & ~0x0000FFFF) == 0);
    FMC_XIP_INCR_INST_REG = incr_inst << 0;
}

/**
 * @brief FMC_XIP_WRAP_INST register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00            WRAP_INST   0x0
 * </pre>
 */
#define FMC_XIP_WRAP_INST_REG    (*(volatile uint32_t *)(0x51000104))
#define FMC_XIP_WRAP_INST_ADDR   0x51000104
#define FMC_XIP_WRAP_INST_OFFSET 0x00000104

__INLINE uint32_t fmc_xip_wrap_inst_get(void)
{
    return FMC_XIP_WRAP_INST_REG;
}

__INLINE void fmc_xip_wrap_inst_set(uint32_t value)
{
    FMC_XIP_WRAP_INST_REG = value;
}

// field definitions
#define WRAP_INST_MASK   0x0000FFFF
#define WRAP_INST_LSB    0
#define WRAP_INST_WIDTH  0x00000010

#define WRAP_INST_RST    0x0

__INLINE uint16_t fmc_xip_wrap_inst__wrap_inst__getf(void)
{
    uint32_t localVal = FMC_XIP_WRAP_INST_REG;
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_xip_wrap_inst__wrap_inst__setf(uint16_t wrap_inst)
{
    ASSERT_ERR(((wrap_inst << 0) & ~0x0000FFFF) == 0);
    FMC_XIP_WRAP_INST_REG = wrap_inst << 0;
}

/**
 * @brief FMC_XIP_CTRL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     29      XIP_PREFETCH_EN   0
 *  27:26              XIP_MBL   0x0
 *     25          RXDS_SIG_EN   0
 *     24      XIP_HYPERBUS_EN   0
 *     23         CONT_XFER_EN   0
 *     22              INST_EN   0
 *     21              RXDS_EN   0
 *     20          INST_DDR_EN   0
 *     19               DDR_EN   0
 *     18               DFS_HC   0
 *  17:13          WAIT_CYCLES   0x0
 *     12           MD_BITS_EN   0
 *  10:09               INST_L   0x0
 *  07:04               ADDR_L   0x0
 *  03:02           TRANS_TYPE   0x0
 *  01:00                  FRF   0x0
 * </pre>
 */
#define FMC_XIP_CTRL_REG    (*(volatile uint32_t *)(0x51000108))
#define FMC_XIP_CTRL_ADDR   0x51000108
#define FMC_XIP_CTRL_OFFSET 0x00000108

__INLINE uint32_t fmc_xip_ctrl_get(void)
{
    return FMC_XIP_CTRL_REG;
}

__INLINE void fmc_xip_ctrl_set(uint32_t value)
{
    FMC_XIP_CTRL_REG = value;
}

// field definitions
#define XIP_PREFETCH_EN_BIT    0x20000000
#define XIP_PREFETCH_EN_POS    29
#define XIP_MBL_MASK           0x0C000000
#define XIP_MBL_LSB            26
#define XIP_MBL_WIDTH          0x00000002
#define RXDS_SIG_EN_BIT        0x02000000
#define RXDS_SIG_EN_POS        25
#define XIP_HYPERBUS_EN_BIT    0x01000000
#define XIP_HYPERBUS_EN_POS    24
#define CONT_XFER_EN_BIT       0x00800000
#define CONT_XFER_EN_POS       23
#define INST_EN_BIT            0x00400000
#define INST_EN_POS            22
#define RXDS_EN_BIT            0x00200000
#define RXDS_EN_POS            21
#define INST_DDR_EN_BIT        0x00100000
#define INST_DDR_EN_POS        20
#define DDR_EN_BIT             0x00080000
#define DDR_EN_POS             19
#define DFS_HC_BIT             0x00040000
#define DFS_HC_POS             18
#define WAIT_CYCLES_MASK       0x0003E000
#define WAIT_CYCLES_LSB        13
#define WAIT_CYCLES_WIDTH      0x00000005
#define MD_BITS_EN_BIT         0x00001000
#define MD_BITS_EN_POS         12
#define INST_L_MASK            0x00000600
#define INST_L_LSB             9
#define INST_L_WIDTH           0x00000002
#define ADDR_L_MASK            0x000000F0
#define ADDR_L_LSB             4
#define ADDR_L_WIDTH           0x00000004
#define TRANS_TYPE_MASK        0x0000000C
#define TRANS_TYPE_LSB         2
#define TRANS_TYPE_WIDTH       0x00000002
#define FRF_MASK               0x00000003
#define FRF_LSB                0
#define FRF_WIDTH              0x00000002

#define XIP_PREFETCH_EN_RST    0x0
#define XIP_MBL_RST            0x0
#define RXDS_SIG_EN_RST        0x0
#define XIP_HYPERBUS_EN_RST    0x0
#define CONT_XFER_EN_RST       0x0
#define INST_EN_RST            0x0
#define RXDS_EN_RST            0x0
#define INST_DDR_EN_RST        0x0
#define DDR_EN_RST             0x0
#define DFS_HC_RST             0x0
#define WAIT_CYCLES_RST        0x0
#define MD_BITS_EN_RST         0x0
#define INST_L_RST             0x0
#define ADDR_L_RST             0x0
#define TRANS_TYPE_RST         0x0
#define FRF_RST                0x0

__INLINE void fmc_xip_ctrl_pack(uint8_t xip_prefetch_en, uint8_t xip_mbl, uint8_t rxds_sig_en, uint8_t xip_hyperbus_en, uint8_t cont_xfer_en, uint8_t inst_en, uint8_t rxds_en, uint8_t inst_ddr_en, uint8_t ddr_en, uint8_t dfs_hc, uint8_t wait_cycles, uint8_t md_bits_en, uint8_t inst_l, uint8_t addr_l, uint8_t trans_type, uint8_t frf)
{
    ASSERT_ERR(((xip_prefetch_en << 29) & ~0x20000000) == 0);
    ASSERT_ERR(((xip_mbl << 26) & ~0x0C000000) == 0);
    ASSERT_ERR(((rxds_sig_en << 25) & ~0x02000000) == 0);
    ASSERT_ERR(((xip_hyperbus_en << 24) & ~0x01000000) == 0);
    ASSERT_ERR(((cont_xfer_en << 23) & ~0x00800000) == 0);
    ASSERT_ERR(((inst_en << 22) & ~0x00400000) == 0);
    ASSERT_ERR(((rxds_en << 21) & ~0x00200000) == 0);
    ASSERT_ERR(((inst_ddr_en << 20) & ~0x00100000) == 0);
    ASSERT_ERR(((ddr_en << 19) & ~0x00080000) == 0);
    ASSERT_ERR(((dfs_hc << 18) & ~0x00040000) == 0);
    ASSERT_ERR(((wait_cycles << 13) & ~0x0003E000) == 0);
    ASSERT_ERR(((md_bits_en << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((inst_l << 9) & ~0x00000600) == 0);
    ASSERT_ERR(((addr_l << 4) & ~0x000000F0) == 0);
    ASSERT_ERR(((trans_type << 2) & ~0x0000000C) == 0);
    ASSERT_ERR(((frf << 0) & ~0x00000003) == 0);
    FMC_XIP_CTRL_REG =  (xip_prefetch_en << 29) | (xip_mbl << 26) | (rxds_sig_en << 25) | (xip_hyperbus_en << 24) | (cont_xfer_en << 23) | (inst_en << 22) | (rxds_en << 21) | (inst_ddr_en << 20) | (ddr_en << 19) | (dfs_hc << 18) | (wait_cycles << 13) | (md_bits_en << 12) | (inst_l << 9) | (addr_l << 4) | (trans_type << 2) | (frf << 0);
}

__INLINE void fmc_xip_ctrl_unpack(uint8_t* xip_prefetch_en, uint8_t* xip_mbl, uint8_t* rxds_sig_en, uint8_t* xip_hyperbus_en, uint8_t* cont_xfer_en, uint8_t* inst_en, uint8_t* rxds_en, uint8_t* inst_ddr_en, uint8_t* ddr_en, uint8_t* dfs_hc, uint8_t* wait_cycles, uint8_t* md_bits_en, uint8_t* inst_l, uint8_t* addr_l, uint8_t* trans_type, uint8_t* frf)
{
    uint32_t localVal = FMC_XIP_CTRL_REG;

    *xip_prefetch_en = (localVal & 0x20000000) >> 29;
    *xip_mbl = (localVal & 0x0C000000) >> 26;
    *rxds_sig_en = (localVal & 0x02000000) >> 25;
    *xip_hyperbus_en = (localVal & 0x01000000) >> 24;
    *cont_xfer_en = (localVal & 0x00800000) >> 23;
    *inst_en = (localVal & 0x00400000) >> 22;
    *rxds_en = (localVal & 0x00200000) >> 21;
    *inst_ddr_en = (localVal & 0x00100000) >> 20;
    *ddr_en = (localVal & 0x00080000) >> 19;
    *dfs_hc = (localVal & 0x00040000) >> 18;
    *wait_cycles = (localVal & 0x0003E000) >> 13;
    *md_bits_en = (localVal & 0x00001000) >> 12;
    *inst_l = (localVal & 0x00000600) >> 9;
    *addr_l = (localVal & 0x000000F0) >> 4;
    *trans_type = (localVal & 0x0000000C) >> 2;
    *frf = (localVal & 0x00000003) >> 0;
}

__INLINE uint8_t fmc_xip_ctrl__xip_prefetch_en__getf(void)
{
    uint32_t localVal = FMC_XIP_CTRL_REG;
    return ((localVal & 0x20000000) >> 29);
}

__INLINE void fmc_xip_ctrl__xip_prefetch_en__setf(uint8_t xip_prefetch_en)
{
    ASSERT_ERR(((xip_prefetch_en << 29) & ~0x20000000) == 0);
    FMC_XIP_CTRL_REG = (FMC_XIP_CTRL_REG & ~0x20000000) | (xip_prefetch_en << 29);
}

__INLINE uint8_t fmc_xip_ctrl__xip_mbl__getf(void)
{
    uint32_t localVal = FMC_XIP_CTRL_REG;
    return ((localVal & 0x0C000000) >> 26);
}

__INLINE void fmc_xip_ctrl__xip_mbl__setf(uint8_t xip_mbl)
{
    ASSERT_ERR(((xip_mbl << 26) & ~0x0C000000) == 0);
    FMC_XIP_CTRL_REG = (FMC_XIP_CTRL_REG & ~0x0C000000) | (xip_mbl << 26);
}

__INLINE uint8_t fmc_xip_ctrl__rxds_sig_en__getf(void)
{
    uint32_t localVal = FMC_XIP_CTRL_REG;
    return ((localVal & 0x02000000) >> 25);
}

__INLINE void fmc_xip_ctrl__rxds_sig_en__setf(uint8_t rxds_sig_en)
{
    ASSERT_ERR(((rxds_sig_en << 25) & ~0x02000000) == 0);
    FMC_XIP_CTRL_REG = (FMC_XIP_CTRL_REG & ~0x02000000) | (rxds_sig_en << 25);
}

__INLINE uint8_t fmc_xip_ctrl__xip_hyperbus_en__getf(void)
{
    uint32_t localVal = FMC_XIP_CTRL_REG;
    return ((localVal & 0x01000000) >> 24);
}

__INLINE void fmc_xip_ctrl__xip_hyperbus_en__setf(uint8_t xip_hyperbus_en)
{
    ASSERT_ERR(((xip_hyperbus_en << 24) & ~0x01000000) == 0);
    FMC_XIP_CTRL_REG = (FMC_XIP_CTRL_REG & ~0x01000000) | (xip_hyperbus_en << 24);
}

__INLINE uint8_t fmc_xip_ctrl__cont_xfer_en__getf(void)
{
    uint32_t localVal = FMC_XIP_CTRL_REG;
    return ((localVal & 0x00800000) >> 23);
}

__INLINE void fmc_xip_ctrl__cont_xfer_en__setf(uint8_t cont_xfer_en)
{
    ASSERT_ERR(((cont_xfer_en << 23) & ~0x00800000) == 0);
    FMC_XIP_CTRL_REG = (FMC_XIP_CTRL_REG & ~0x00800000) | (cont_xfer_en << 23);
}

__INLINE uint8_t fmc_xip_ctrl__inst_en__getf(void)
{
    uint32_t localVal = FMC_XIP_CTRL_REG;
    return ((localVal & 0x00400000) >> 22);
}

__INLINE void fmc_xip_ctrl__inst_en__setf(uint8_t inst_en)
{
    ASSERT_ERR(((inst_en << 22) & ~0x00400000) == 0);
    FMC_XIP_CTRL_REG = (FMC_XIP_CTRL_REG & ~0x00400000) | (inst_en << 22);
}

__INLINE uint8_t fmc_xip_ctrl__rxds_en__getf(void)
{
    uint32_t localVal = FMC_XIP_CTRL_REG;
    return ((localVal & 0x00200000) >> 21);
}

__INLINE void fmc_xip_ctrl__rxds_en__setf(uint8_t rxds_en)
{
    ASSERT_ERR(((rxds_en << 21) & ~0x00200000) == 0);
    FMC_XIP_CTRL_REG = (FMC_XIP_CTRL_REG & ~0x00200000) | (rxds_en << 21);
}

__INLINE uint8_t fmc_xip_ctrl__inst_ddr_en__getf(void)
{
    uint32_t localVal = FMC_XIP_CTRL_REG;
    return ((localVal & 0x00100000) >> 20);
}

__INLINE void fmc_xip_ctrl__inst_ddr_en__setf(uint8_t inst_ddr_en)
{
    ASSERT_ERR(((inst_ddr_en << 20) & ~0x00100000) == 0);
    FMC_XIP_CTRL_REG = (FMC_XIP_CTRL_REG & ~0x00100000) | (inst_ddr_en << 20);
}

__INLINE uint8_t fmc_xip_ctrl__ddr_en__getf(void)
{
    uint32_t localVal = FMC_XIP_CTRL_REG;
    return ((localVal & 0x00080000) >> 19);
}

__INLINE void fmc_xip_ctrl__ddr_en__setf(uint8_t ddr_en)
{
    ASSERT_ERR(((ddr_en << 19) & ~0x00080000) == 0);
    FMC_XIP_CTRL_REG = (FMC_XIP_CTRL_REG & ~0x00080000) | (ddr_en << 19);
}

__INLINE uint8_t fmc_xip_ctrl__dfs_hc__getf(void)
{
    uint32_t localVal = FMC_XIP_CTRL_REG;
    return ((localVal & 0x00040000) >> 18);
}

__INLINE void fmc_xip_ctrl__dfs_hc__setf(uint8_t dfs_hc)
{
    ASSERT_ERR(((dfs_hc << 18) & ~0x00040000) == 0);
    FMC_XIP_CTRL_REG = (FMC_XIP_CTRL_REG & ~0x00040000) | (dfs_hc << 18);
}

__INLINE uint8_t fmc_xip_ctrl__wait_cycles__getf(void)
{
    uint32_t localVal = FMC_XIP_CTRL_REG;
    return ((localVal & 0x0003E000) >> 13);
}

__INLINE void fmc_xip_ctrl__wait_cycles__setf(uint8_t wait_cycles)
{
    ASSERT_ERR(((wait_cycles << 13) & ~0x0003E000) == 0);
    FMC_XIP_CTRL_REG = (FMC_XIP_CTRL_REG & ~0x0003E000) | (wait_cycles << 13);
}

__INLINE uint8_t fmc_xip_ctrl__md_bits_en__getf(void)
{
    uint32_t localVal = FMC_XIP_CTRL_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void fmc_xip_ctrl__md_bits_en__setf(uint8_t md_bits_en)
{
    ASSERT_ERR(((md_bits_en << 12) & ~0x00001000) == 0);
    FMC_XIP_CTRL_REG = (FMC_XIP_CTRL_REG & ~0x00001000) | (md_bits_en << 12);
}

__INLINE uint8_t fmc_xip_ctrl__inst_l__getf(void)
{
    uint32_t localVal = FMC_XIP_CTRL_REG;
    return ((localVal & 0x00000600) >> 9);
}

__INLINE void fmc_xip_ctrl__inst_l__setf(uint8_t inst_l)
{
    ASSERT_ERR(((inst_l << 9) & ~0x00000600) == 0);
    FMC_XIP_CTRL_REG = (FMC_XIP_CTRL_REG & ~0x00000600) | (inst_l << 9);
}

__INLINE uint8_t fmc_xip_ctrl__addr_l__getf(void)
{
    uint32_t localVal = FMC_XIP_CTRL_REG;
    return ((localVal & 0x000000F0) >> 4);
}

__INLINE void fmc_xip_ctrl__addr_l__setf(uint8_t addr_l)
{
    ASSERT_ERR(((addr_l << 4) & ~0x000000F0) == 0);
    FMC_XIP_CTRL_REG = (FMC_XIP_CTRL_REG & ~0x000000F0) | (addr_l << 4);
}

__INLINE uint8_t fmc_xip_ctrl__trans_type__getf(void)
{
    uint32_t localVal = FMC_XIP_CTRL_REG;
    return ((localVal & 0x0000000C) >> 2);
}

__INLINE void fmc_xip_ctrl__trans_type__setf(uint8_t trans_type)
{
    ASSERT_ERR(((trans_type << 2) & ~0x0000000C) == 0);
    FMC_XIP_CTRL_REG = (FMC_XIP_CTRL_REG & ~0x0000000C) | (trans_type << 2);
}

__INLINE uint8_t fmc_xip_ctrl__frf__getf(void)
{
    uint32_t localVal = FMC_XIP_CTRL_REG;
    return ((localVal & 0x00000003) >> 0);
}

__INLINE void fmc_xip_ctrl__frf__setf(uint8_t frf)
{
    ASSERT_ERR(((frf << 0) & ~0x00000003) == 0);
    FMC_XIP_CTRL_REG = (FMC_XIP_CTRL_REG & ~0x00000003) | (frf << 0);
}

/**
 * @brief FMC_XIP_SER register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00                  SER   0
 * </pre>
 */
#define FMC_XIP_SER_REG    (*(volatile uint32_t *)(0x5100010C))
#define FMC_XIP_SER_ADDR   0x5100010C
#define FMC_XIP_SER_OFFSET 0x0000010C

__INLINE uint32_t fmc_xip_ser_get(void)
{
    return FMC_XIP_SER_REG;
}

__INLINE void fmc_xip_ser_set(uint32_t value)
{
    FMC_XIP_SER_REG = value;
}

// field definitions
#define SER_BIT    0x00000001
#define SER_POS    0

#define SER_RST    0x0

__INLINE uint8_t fmc_xip_ser__ser__getf(void)
{
    uint32_t localVal = FMC_XIP_SER_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_xip_ser__ser__setf(uint8_t ser)
{
    ASSERT_ERR(((ser << 0) & ~0x00000001) == 0);
    FMC_XIP_SER_REG = ser << 0;
}

/**
 * @brief FMC_XRXOICR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00              XRXOICR   0
 * </pre>
 */
#define FMC_XRXOICR_REG    (*(volatile uint32_t *)(0x51000110))
#define FMC_XRXOICR_ADDR   0x51000110
#define FMC_XRXOICR_OFFSET 0x00000110

__INLINE uint32_t fmc_xrxoicr_get(void)
{
    return FMC_XRXOICR_REG;
}

// field definitions
#define XRXOICR_BIT    0x00000001
#define XRXOICR_POS    0

#define XRXOICR_RST    0x0

__INLINE uint8_t fmc_xrxoicr__xrxoicr__getf(void)
{
    uint32_t localVal = FMC_XRXOICR_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief FMC_XIP_CNT_TIME_OUT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:00                 XTOC   0x0
 * </pre>
 */
#define FMC_XIP_CNT_TIME_OUT_REG    (*(volatile uint32_t *)(0x51000114))
#define FMC_XIP_CNT_TIME_OUT_ADDR   0x51000114
#define FMC_XIP_CNT_TIME_OUT_OFFSET 0x00000114

__INLINE uint32_t fmc_xip_cnt_time_out_get(void)
{
    return FMC_XIP_CNT_TIME_OUT_REG;
}

__INLINE void fmc_xip_cnt_time_out_set(uint32_t value)
{
    FMC_XIP_CNT_TIME_OUT_REG = value;
}

// field definitions
#define XTOC_MASK   0x000000FF
#define XTOC_LSB    0
#define XTOC_WIDTH  0x00000008

#define XTOC_RST    0x0

__INLINE uint8_t fmc_xip_cnt_time_out__xtoc__getf(void)
{
    uint32_t localVal = FMC_XIP_CNT_TIME_OUT_REG;
    ASSERT_ERR((localVal & ~0x000000FF) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_xip_cnt_time_out__xtoc__setf(uint8_t xtoc)
{
    ASSERT_ERR(((xtoc << 0) & ~0x000000FF) == 0);
    FMC_XIP_CNT_TIME_OUT_REG = xtoc << 0;
}


#endif // _xl_REG_FMC_H_

