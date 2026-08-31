#ifndef _xl_REG_RF_H_
#define _xl_REG_RF_H_

#include <stdint.h>

#define xl_REG_RF_BASE_ADDR 0x53021000

#define xl_REG_RF_DECODING_MASK 0x000000FF

/**
 * @brief RF_ANA26 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     15         clk_bbpll_en   0
 *     14       clk_bbpll_rstn   0
 *     13             bbpll_en   0
 *     12     bbpll_core64m_en   0
 *     11      bbpll_rc16m_sel   0
 *  10:09        bbpll_bufmsel   0x1
 *  08:06            bbpll_res   0x2
 *  05:00        bbpll_loopdiv   0x4
 * </pre>
 */
#define RF_ANA26_REG    (*(volatile uint32_t *)(0x53021068))
#define RF_ANA26_ADDR   0x53021068
#define RF_ANA26_OFFSET 0x00000068

__INLINE uint16_t rf_ana26_get(void)
{
    return RF_ANA26_REG;
}

__INLINE void rf_ana26_set(uint16_t value)
{
    RF_ANA26_REG = value;
}

// field definitions
#define CLK_BBPLL_EN_BIT         0x00008000
#define CLK_BBPLL_EN_POS         15
#define CLK_BBPLL_RSTN_BIT       0x00004000
#define CLK_BBPLL_RSTN_POS       14
#define BBPLL_EN_BIT             0x00002000
#define BBPLL_EN_POS             13
#define BBPLL_CORE_64M_EN_BIT    0x00001000
#define BBPLL_CORE_64M_EN_POS    12
#define BBPLL_RC_16M_SEL_BIT     0x00000800
#define BBPLL_RC_16M_SEL_POS     11
#define BBPLL_BUFMSEL_MASK       0x00000600
#define BBPLL_BUFMSEL_LSB        9
#define BBPLL_BUFMSEL_WIDTH      0x00000002
#define BBPLL_RES_MASK           0x000001C0
#define BBPLL_RES_LSB            6
#define BBPLL_RES_WIDTH          0x00000003
#define BBPLL_LOOPDIV_MASK       0x0000003F
#define BBPLL_LOOPDIV_LSB        0
#define BBPLL_LOOPDIV_WIDTH      0x00000006

#define CLK_BBPLL_EN_RST         0x0
#define CLK_BBPLL_RSTN_RST       0x0
#define BBPLL_EN_RST             0x0
#define BBPLL_CORE_64M_EN_RST    0x0
#define BBPLL_RC_16M_SEL_RST     0x0
#define BBPLL_BUFMSEL_RST        0x1
#define BBPLL_RES_RST            0x2
#define BBPLL_LOOPDIV_RST        0x4

__INLINE void rf_ana26_pack(uint8_t clk_bbpll_en, uint8_t clk_bbpll_rstn, uint8_t bbpll_en, uint8_t bbpll_core64m_en, uint8_t bbpll_rc16m_sel, uint8_t bbpll_bufmsel, uint8_t bbpll_res, uint8_t bbpll_loopdiv)
{
    ASSERT_ERR(((clk_bbpll_en << 15) & ~0x00008000) == 0);
    ASSERT_ERR(((clk_bbpll_rstn << 14) & ~0x00004000) == 0);
    ASSERT_ERR(((bbpll_en << 13) & ~0x00002000) == 0);
    ASSERT_ERR(((bbpll_core64m_en << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((bbpll_rc16m_sel << 11) & ~0x00000800) == 0);
    ASSERT_ERR(((bbpll_bufmsel << 9) & ~0x00000600) == 0);
    ASSERT_ERR(((bbpll_res << 6) & ~0x000001C0) == 0);
    ASSERT_ERR(((bbpll_loopdiv << 0) & ~0x0000003F) == 0);
    RF_ANA26_REG =  (clk_bbpll_en << 15) | (clk_bbpll_rstn << 14) | (bbpll_en << 13) | (bbpll_core64m_en << 12) | (bbpll_rc16m_sel << 11) | (bbpll_bufmsel << 9) | (bbpll_res << 6) | (bbpll_loopdiv << 0);
}

__INLINE void rf_ana26_unpack(uint8_t* clk_bbpll_en, uint8_t* clk_bbpll_rstn, uint8_t* bbpll_en, uint8_t* bbpll_core64m_en, uint8_t* bbpll_rc16m_sel, uint8_t* bbpll_bufmsel, uint8_t* bbpll_res, uint8_t* bbpll_loopdiv)
{
    uint32_t localVal = RF_ANA26_REG;

    *clk_bbpll_en = (localVal & 0x00008000) >> 15;
    *clk_bbpll_rstn = (localVal & 0x00004000) >> 14;
    *bbpll_en = (localVal & 0x00002000) >> 13;
    *bbpll_core64m_en = (localVal & 0x00001000) >> 12;
    *bbpll_rc16m_sel = (localVal & 0x00000800) >> 11;
    *bbpll_bufmsel = (localVal & 0x00000600) >> 9;
    *bbpll_res = (localVal & 0x000001C0) >> 6;
    *bbpll_loopdiv = (localVal & 0x0000003F) >> 0;
}

__INLINE uint8_t rf_ana26__clk_bbpll_en__getf(void)
{
    uint32_t localVal = RF_ANA26_REG;
    return ((localVal & 0x00008000) >> 15);
}

__INLINE void rf_ana26__clk_bbpll_en__setf(uint8_t clk_bbpll_en)
{
    ASSERT_ERR(((clk_bbpll_en << 15) & ~0x00008000) == 0);
    RF_ANA26_REG = (RF_ANA26_REG & ~0x00008000) | (clk_bbpll_en << 15);
}

__INLINE uint8_t rf_ana26__clk_bbpll_rstn__getf(void)
{
    uint32_t localVal = RF_ANA26_REG;
    return ((localVal & 0x00004000) >> 14);
}

__INLINE void rf_ana26__clk_bbpll_rstn__setf(uint8_t clk_bbpll_rstn)
{
    ASSERT_ERR(((clk_bbpll_rstn << 14) & ~0x00004000) == 0);
    RF_ANA26_REG = (RF_ANA26_REG & ~0x00004000) | (clk_bbpll_rstn << 14);
}

__INLINE uint8_t rf_ana26__bbpll_en__getf(void)
{
    uint32_t localVal = RF_ANA26_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE void rf_ana26__bbpll_en__setf(uint8_t bbpll_en)
{
    ASSERT_ERR(((bbpll_en << 13) & ~0x00002000) == 0);
    RF_ANA26_REG = (RF_ANA26_REG & ~0x00002000) | (bbpll_en << 13);
}

__INLINE uint8_t rf_ana26__bbpll_core_64m_en__getf(void)
{
    uint32_t localVal = RF_ANA26_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void rf_ana26__bbpll_core_64m_en__setf(uint8_t bbpll_core64m_en)
{
    ASSERT_ERR(((bbpll_core64m_en << 12) & ~0x00001000) == 0);
    RF_ANA26_REG = (RF_ANA26_REG & ~0x00001000) | (bbpll_core64m_en << 12);
}

__INLINE uint8_t rf_ana26__bbpll_rc_16m_sel__getf(void)
{
    uint32_t localVal = RF_ANA26_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE void rf_ana26__bbpll_rc_16m_sel__setf(uint8_t bbpll_rc16m_sel)
{
    ASSERT_ERR(((bbpll_rc16m_sel << 11) & ~0x00000800) == 0);
    RF_ANA26_REG = (RF_ANA26_REG & ~0x00000800) | (bbpll_rc16m_sel << 11);
}

__INLINE uint8_t rf_ana26__bbpll_bufmsel__getf(void)
{
    uint32_t localVal = RF_ANA26_REG;
    return ((localVal & 0x00000600) >> 9);
}

__INLINE void rf_ana26__bbpll_bufmsel__setf(uint8_t bbpll_bufmsel)
{
    ASSERT_ERR(((bbpll_bufmsel << 9) & ~0x00000600) == 0);
    RF_ANA26_REG = (RF_ANA26_REG & ~0x00000600) | (bbpll_bufmsel << 9);
}

__INLINE uint8_t rf_ana26__bbpll_res__getf(void)
{
    uint32_t localVal = RF_ANA26_REG;
    return ((localVal & 0x000001C0) >> 6);
}

__INLINE void rf_ana26__bbpll_res__setf(uint8_t bbpll_res)
{
    ASSERT_ERR(((bbpll_res << 6) & ~0x000001C0) == 0);
    RF_ANA26_REG = (RF_ANA26_REG & ~0x000001C0) | (bbpll_res << 6);
}

__INLINE uint8_t rf_ana26__bbpll_loopdiv__getf(void)
{
    uint32_t localVal = RF_ANA26_REG;
    return ((localVal & 0x0000003F) >> 0);
}

__INLINE void rf_ana26__bbpll_loopdiv__setf(uint8_t bbpll_loopdiv)
{
    ASSERT_ERR(((bbpll_loopdiv << 0) & ~0x0000003F) == 0);
    RF_ANA26_REG = (RF_ANA26_REG & ~0x0000003F) | (bbpll_loopdiv << 0);
}

/**
 * @brief RF_ANA27 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:13        bbpll_dvddres   0x4
 *  12:10            bbpll_icp   0x3
 *     07         bbpll16m_sel   0
 *     01     bbpll_core96m_en   0
 *     00      spi_sx_afc_rstn   0
 * </pre>
 */
#define RF_ANA27_REG    (*(volatile uint32_t *)(0x5302106C))
#define RF_ANA27_ADDR   0x5302106C
#define RF_ANA27_OFFSET 0x0000006C

__INLINE uint16_t rf_ana27_get(void)
{
    return RF_ANA27_REG;
}

__INLINE void rf_ana27_set(uint16_t value)
{
    RF_ANA27_REG = value;
}

// field definitions
#define BBPLL_DVDDRES_MASK       0x0000E000
#define BBPLL_DVDDRES_LSB        13
#define BBPLL_DVDDRES_WIDTH      0x00000003
#define BBPLL_ICP_MASK           0x00001C00
#define BBPLL_ICP_LSB            10
#define BBPLL_ICP_WIDTH          0x00000003
#define BBPLL_16M_SEL_BIT        0x00000080
#define BBPLL_16M_SEL_POS        7
#define BBPLL_CORE_96M_EN_BIT    0x00000002
#define BBPLL_CORE_96M_EN_POS    1
#define SPI_SX_AFC_RSTN_BIT      0x00000001
#define SPI_SX_AFC_RSTN_POS      0

#define BBPLL_DVDDRES_RST        0x4
#define BBPLL_ICP_RST            0x3
#define BBPLL_16M_SEL_RST        0x0
#define BBPLL_CORE_96M_EN_RST    0x0
#define SPI_SX_AFC_RSTN_RST      0x0

__INLINE void rf_ana27_pack(uint8_t bbpll_dvddres, uint8_t bbpll_icp, uint8_t bbpll16m_sel, uint8_t bbpll_core96m_en, uint8_t spi_sx_afc_rstn)
{
    ASSERT_ERR(((bbpll_dvddres << 13) & ~0x0000E000) == 0);
    ASSERT_ERR(((bbpll_icp << 10) & ~0x00001C00) == 0);
    ASSERT_ERR(((bbpll16m_sel << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((bbpll_core96m_en << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((spi_sx_afc_rstn << 0) & ~0x00000001) == 0);
    RF_ANA27_REG =  (bbpll_dvddres << 13) | (bbpll_icp << 10) | (bbpll16m_sel << 7) | (bbpll_core96m_en << 1) | (spi_sx_afc_rstn << 0);
}

__INLINE void rf_ana27_unpack(uint8_t* bbpll_dvddres, uint8_t* bbpll_icp, uint8_t* bbpll16m_sel, uint8_t* bbpll_core96m_en, uint8_t* spi_sx_afc_rstn)
{
    uint32_t localVal = RF_ANA27_REG;

    *bbpll_dvddres = (localVal & 0x0000E000) >> 13;
    *bbpll_icp = (localVal & 0x00001C00) >> 10;
    *bbpll16m_sel = (localVal & 0x00000080) >> 7;
    *bbpll_core96m_en = (localVal & 0x00000002) >> 1;
    *spi_sx_afc_rstn = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t rf_ana27__bbpll_dvddres__getf(void)
{
    uint32_t localVal = RF_ANA27_REG;
    return ((localVal & 0x0000E000) >> 13);
}

__INLINE void rf_ana27__bbpll_dvddres__setf(uint8_t bbpll_dvddres)
{
    ASSERT_ERR(((bbpll_dvddres << 13) & ~0x0000E000) == 0);
    RF_ANA27_REG = (RF_ANA27_REG & ~0x0000E000) | (bbpll_dvddres << 13);
}

__INLINE uint8_t rf_ana27__bbpll_icp__getf(void)
{
    uint32_t localVal = RF_ANA27_REG;
    return ((localVal & 0x00001C00) >> 10);
}

__INLINE void rf_ana27__bbpll_icp__setf(uint8_t bbpll_icp)
{
    ASSERT_ERR(((bbpll_icp << 10) & ~0x00001C00) == 0);
    RF_ANA27_REG = (RF_ANA27_REG & ~0x00001C00) | (bbpll_icp << 10);
}

__INLINE uint8_t rf_ana27__bbpll_16m_sel__getf(void)
{
    uint32_t localVal = RF_ANA27_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void rf_ana27__bbpll_16m_sel__setf(uint8_t bbpll16m_sel)
{
    ASSERT_ERR(((bbpll16m_sel << 7) & ~0x00000080) == 0);
    RF_ANA27_REG = (RF_ANA27_REG & ~0x00000080) | (bbpll16m_sel << 7);
}

__INLINE uint8_t rf_ana27__bbpll_core_96m_en__getf(void)
{
    uint32_t localVal = RF_ANA27_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void rf_ana27__bbpll_core_96m_en__setf(uint8_t bbpll_core96m_en)
{
    ASSERT_ERR(((bbpll_core96m_en << 1) & ~0x00000002) == 0);
    RF_ANA27_REG = (RF_ANA27_REG & ~0x00000002) | (bbpll_core96m_en << 1);
}

__INLINE uint8_t rf_ana27__spi_sx_afc_rstn__getf(void)
{
    uint32_t localVal = RF_ANA27_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void rf_ana27__spi_sx_afc_rstn__setf(uint8_t spi_sx_afc_rstn)
{
    ASSERT_ERR(((spi_sx_afc_rstn << 0) & ~0x00000001) == 0);
    RF_ANA27_REG = (RF_ANA27_REG & ~0x00000001) | (spi_sx_afc_rstn << 0);
}

/**
 * @brief BT_RF_PM_REG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     15     bt_en_pm_fc_soft   0
 *     14             bt_en_pm   0
 *  13:06         ch_cnt_delay   0x80
 *     05   da_ism_rstn_soften   0
 *     04   da_ism_dac_rstn_soft   0
 *     03   da_ism_sx_dsm_resetn_soft   0
 *     02   da_ism_sx_afc_resetn_soft   0
 * </pre>
 */
#define BT_RF_PM_REG_REG    (*(volatile uint32_t *)(0x530210B0))
#define BT_RF_PM_REG_ADDR   0x530210B0
#define BT_RF_PM_REG_OFFSET 0x000000B0

__INLINE uint16_t bt_rf_pm_reg_get(void)
{
    return BT_RF_PM_REG_REG;
}

__INLINE void bt_rf_pm_reg_set(uint16_t value)
{
    BT_RF_PM_REG_REG = value;
}

// field definitions
#define BT_EN_PM_FC_SOFT_BIT             0x00008000
#define BT_EN_PM_FC_SOFT_POS             15
#define BT_EN_PM_BIT                     0x00004000
#define BT_EN_PM_POS                     14
#define CH_CNT_DELAY_MASK                0x00003FC0
#define CH_CNT_DELAY_LSB                 6
#define CH_CNT_DELAY_WIDTH               0x00000008
#define DA_ISM_RSTN_SOFTEN_BIT           0x00000020
#define DA_ISM_RSTN_SOFTEN_POS           5
#define DA_ISM_DAC_RSTN_SOFT_BIT         0x00000010
#define DA_ISM_DAC_RSTN_SOFT_POS         4
#define DA_ISM_SX_DSM_RESETN_SOFT_BIT    0x00000008
#define DA_ISM_SX_DSM_RESETN_SOFT_POS    3
#define DA_ISM_SX_AFC_RESETN_SOFT_BIT    0x00000004
#define DA_ISM_SX_AFC_RESETN_SOFT_POS    2

#define BT_EN_PM_FC_SOFT_RST             0x0
#define BT_EN_PM_RST                     0x0
#define CH_CNT_DELAY_RST                 0x80
#define DA_ISM_RSTN_SOFTEN_RST           0x0
#define DA_ISM_DAC_RSTN_SOFT_RST         0x0
#define DA_ISM_SX_DSM_RESETN_SOFT_RST    0x0
#define DA_ISM_SX_AFC_RESETN_SOFT_RST    0x0

__INLINE void bt_rf_pm_reg_pack(uint8_t bt_en_pm_fc_soft, uint8_t bt_en_pm, uint8_t ch_cnt_delay, uint8_t da_ism_rstn_soften, uint8_t da_ism_dac_rstn_soft, uint8_t da_ism_sx_dsm_resetn_soft, uint8_t da_ism_sx_afc_resetn_soft)
{
    ASSERT_ERR(((bt_en_pm_fc_soft << 15) & ~0x00008000) == 0);
    ASSERT_ERR(((bt_en_pm << 14) & ~0x00004000) == 0);
    ASSERT_ERR(((ch_cnt_delay << 6) & ~0x00003FC0) == 0);
    ASSERT_ERR(((da_ism_rstn_soften << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((da_ism_dac_rstn_soft << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((da_ism_sx_dsm_resetn_soft << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((da_ism_sx_afc_resetn_soft << 2) & ~0x00000004) == 0);
    BT_RF_PM_REG_REG =  (bt_en_pm_fc_soft << 15) | (bt_en_pm << 14) | (ch_cnt_delay << 6) | (da_ism_rstn_soften << 5) | (da_ism_dac_rstn_soft << 4) | (da_ism_sx_dsm_resetn_soft << 3) | (da_ism_sx_afc_resetn_soft << 2);
}

__INLINE void bt_rf_pm_reg_unpack(uint8_t* bt_en_pm_fc_soft, uint8_t* bt_en_pm, uint8_t* ch_cnt_delay, uint8_t* da_ism_rstn_soften, uint8_t* da_ism_dac_rstn_soft, uint8_t* da_ism_sx_dsm_resetn_soft, uint8_t* da_ism_sx_afc_resetn_soft)
{
    uint32_t localVal = BT_RF_PM_REG_REG;

    *bt_en_pm_fc_soft = (localVal & 0x00008000) >> 15;
    *bt_en_pm = (localVal & 0x00004000) >> 14;
    *ch_cnt_delay = (localVal & 0x00003FC0) >> 6;
    *da_ism_rstn_soften = (localVal & 0x00000020) >> 5;
    *da_ism_dac_rstn_soft = (localVal & 0x00000010) >> 4;
    *da_ism_sx_dsm_resetn_soft = (localVal & 0x00000008) >> 3;
    *da_ism_sx_afc_resetn_soft = (localVal & 0x00000004) >> 2;
}

__INLINE uint8_t bt_rf_pm_reg__bt_en_pm_fc_soft__getf(void)
{
    uint32_t localVal = BT_RF_PM_REG_REG;
    return ((localVal & 0x00008000) >> 15);
}

__INLINE void bt_rf_pm_reg__bt_en_pm_fc_soft__setf(uint8_t bt_en_pm_fc_soft)
{
    ASSERT_ERR(((bt_en_pm_fc_soft << 15) & ~0x00008000) == 0);
    BT_RF_PM_REG_REG = (BT_RF_PM_REG_REG & ~0x00008000) | (bt_en_pm_fc_soft << 15);
}

__INLINE uint8_t bt_rf_pm_reg__bt_en_pm__getf(void)
{
    uint32_t localVal = BT_RF_PM_REG_REG;
    return ((localVal & 0x00004000) >> 14);
}

__INLINE void bt_rf_pm_reg__bt_en_pm__setf(uint8_t bt_en_pm)
{
    ASSERT_ERR(((bt_en_pm << 14) & ~0x00004000) == 0);
    BT_RF_PM_REG_REG = (BT_RF_PM_REG_REG & ~0x00004000) | (bt_en_pm << 14);
}

__INLINE uint8_t bt_rf_pm_reg__ch_cnt_delay__getf(void)
{
    uint32_t localVal = BT_RF_PM_REG_REG;
    return ((localVal & 0x00003FC0) >> 6);
}

__INLINE void bt_rf_pm_reg__ch_cnt_delay__setf(uint8_t ch_cnt_delay)
{
    ASSERT_ERR(((ch_cnt_delay << 6) & ~0x00003FC0) == 0);
    BT_RF_PM_REG_REG = (BT_RF_PM_REG_REG & ~0x00003FC0) | (ch_cnt_delay << 6);
}

__INLINE uint8_t bt_rf_pm_reg__da_ism_rstn_soften__getf(void)
{
    uint32_t localVal = BT_RF_PM_REG_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void bt_rf_pm_reg__da_ism_rstn_soften__setf(uint8_t da_ism_rstn_soften)
{
    ASSERT_ERR(((da_ism_rstn_soften << 5) & ~0x00000020) == 0);
    BT_RF_PM_REG_REG = (BT_RF_PM_REG_REG & ~0x00000020) | (da_ism_rstn_soften << 5);
}

__INLINE uint8_t bt_rf_pm_reg__da_ism_dac_rstn_soft__getf(void)
{
    uint32_t localVal = BT_RF_PM_REG_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void bt_rf_pm_reg__da_ism_dac_rstn_soft__setf(uint8_t da_ism_dac_rstn_soft)
{
    ASSERT_ERR(((da_ism_dac_rstn_soft << 4) & ~0x00000010) == 0);
    BT_RF_PM_REG_REG = (BT_RF_PM_REG_REG & ~0x00000010) | (da_ism_dac_rstn_soft << 4);
}

__INLINE uint8_t bt_rf_pm_reg__da_ism_sx_dsm_resetn_soft__getf(void)
{
    uint32_t localVal = BT_RF_PM_REG_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void bt_rf_pm_reg__da_ism_sx_dsm_resetn_soft__setf(uint8_t da_ism_sx_dsm_resetn_soft)
{
    ASSERT_ERR(((da_ism_sx_dsm_resetn_soft << 3) & ~0x00000008) == 0);
    BT_RF_PM_REG_REG = (BT_RF_PM_REG_REG & ~0x00000008) | (da_ism_sx_dsm_resetn_soft << 3);
}

__INLINE uint8_t bt_rf_pm_reg__da_ism_sx_afc_resetn_soft__getf(void)
{
    uint32_t localVal = BT_RF_PM_REG_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void bt_rf_pm_reg__da_ism_sx_afc_resetn_soft__setf(uint8_t da_ism_sx_afc_resetn_soft)
{
    ASSERT_ERR(((da_ism_sx_afc_resetn_soft << 2) & ~0x00000004) == 0);
    BT_RF_PM_REG_REG = (BT_RF_PM_REG_REG & ~0x00000004) | (da_ism_sx_afc_resetn_soft << 2);
}


#endif // _xl_REG_RF_H_

