#ifndef _xl_REG_CPRAO_H_
#define _xl_REG_CPRAO_H_

#include <stdint.h>

#define xl_REG_CPRAO_BASE_ADDR 0x40002400

#define xl_REG_CPRAO_DECODING_MASK 0x000001FF

/**
 * @brief CPRAO_AON_SLP_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00            OSCEN_CTL   0
 * </pre>
 */
#define CPRAO_AON_SLP_CTL_REG    (*(volatile uint32_t *)(0x40002404))
#define CPRAO_AON_SLP_CTL_ADDR   0x40002404
#define CPRAO_AON_SLP_CTL_OFFSET 0x00000004

__INLINE uint32_t cprao_aon_slp_ctl_get(void)
{
    return CPRAO_AON_SLP_CTL_REG;
}

__INLINE void cprao_aon_slp_ctl_set(uint32_t value)
{
    CPRAO_AON_SLP_CTL_REG = value;
}

// field definitions
#define OSCEN_CTL_BIT    0x00000001
#define OSCEN_CTL_POS    0

#define OSCEN_CTL_RST    0x0

__INLINE uint8_t cprao_aon_slp_ctl__oscen_ctl__getf(void)
{
    uint32_t localVal = CPRAO_AON_SLP_CTL_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void cprao_aon_slp_ctl__oscen_ctl__setf(uint8_t oscen_ctl)
{
    ASSERT_ERR(((oscen_ctl << 0) & ~0x00000001) == 0);
    CPRAO_AON_SLP_CTL_REG = oscen_ctl << 0;
}

/**
 * @brief CPRAO_SLPCTL_INT_MASK register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00             INT_MASK   0x0
 * </pre>
 */
#define CPRAO_SLPCTL_INT_MASK_REG    (*(volatile uint32_t *)(0x40002408))
#define CPRAO_SLPCTL_INT_MASK_ADDR   0x40002408
#define CPRAO_SLPCTL_INT_MASK_OFFSET 0x00000008

__INLINE uint32_t cprao_slpctl_int_mask_get(void)
{
    return CPRAO_SLPCTL_INT_MASK_REG;
}

__INLINE void cprao_slpctl_int_mask_set(uint32_t value)
{
    CPRAO_SLPCTL_INT_MASK_REG = value;
}

// field definitions
#define INT_MASK_MASK   0xFFFFFFFF
#define INT_MASK_LSB    0
#define INT_MASK_WIDTH  0x00000020

#define INT_MASK_RST    0x0

__INLINE uint32_t cprao_slpctl_int_mask__int_mask__getf(void)
{
    uint32_t localVal = CPRAO_SLPCTL_INT_MASK_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void cprao_slpctl_int_mask__int_mask__setf(uint32_t int_mask)
{
    ASSERT_ERR(((int_mask << 0) & ~0xFFFFFFFF) == 0);
    CPRAO_SLPCTL_INT_MASK_REG = int_mask << 0;
}

/**
 * @brief CPRAO_AON_SLP_PD_MASK register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     08   SYS_SLP_PMU_PD_MASK   0
 *     07      SYS_SLP_PD_MASK   0
 *     00      RAM_SLP_PD_MASK   0
 * </pre>
 */
#define CPRAO_AON_SLP_PD_MASK_REG    (*(volatile uint32_t *)(0x4000240C))
#define CPRAO_AON_SLP_PD_MASK_ADDR   0x4000240C
#define CPRAO_AON_SLP_PD_MASK_OFFSET 0x0000000C

__INLINE uint32_t cprao_aon_slp_pd_mask_get(void)
{
    return CPRAO_AON_SLP_PD_MASK_REG;
}

__INLINE void cprao_aon_slp_pd_mask_set(uint32_t value)
{
    CPRAO_AON_SLP_PD_MASK_REG = value;
}

// field definitions
#define SYS_SLP_PMU_PD_MASK_BIT    0x00000100
#define SYS_SLP_PMU_PD_MASK_POS    8
#define SYS_SLP_PD_MASK_BIT        0x00000080
#define SYS_SLP_PD_MASK_POS        7
#define RAM_SLP_PD_MASK_BIT        0x00000001
#define RAM_SLP_PD_MASK_POS        0

#define SYS_SLP_PMU_PD_MASK_RST    0x0
#define SYS_SLP_PD_MASK_RST        0x0
#define RAM_SLP_PD_MASK_RST        0x0

__INLINE void cprao_aon_slp_pd_mask_pack(uint8_t sys_slp_pmu_pd_mask, uint8_t sys_slp_pd_mask, uint8_t ram_slp_pd_mask)
{
    ASSERT_ERR(((sys_slp_pmu_pd_mask << 8) & ~0x00000100) == 0);
    ASSERT_ERR(((sys_slp_pd_mask << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((ram_slp_pd_mask << 0) & ~0x00000001) == 0);
    CPRAO_AON_SLP_PD_MASK_REG =  (sys_slp_pmu_pd_mask << 8) | (sys_slp_pd_mask << 7) | (ram_slp_pd_mask << 0);
}

__INLINE void cprao_aon_slp_pd_mask_unpack(uint8_t* sys_slp_pmu_pd_mask, uint8_t* sys_slp_pd_mask, uint8_t* ram_slp_pd_mask)
{
    uint32_t localVal = CPRAO_AON_SLP_PD_MASK_REG;

    *sys_slp_pmu_pd_mask = (localVal & 0x00000100) >> 8;
    *sys_slp_pd_mask = (localVal & 0x00000080) >> 7;
    *ram_slp_pd_mask = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cprao_aon_slp_pd_mask__sys_slp_pmu_pd_mask__getf(void)
{
    uint32_t localVal = CPRAO_AON_SLP_PD_MASK_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE void cprao_aon_slp_pd_mask__sys_slp_pmu_pd_mask__setf(uint8_t sys_slp_pmu_pd_mask)
{
    ASSERT_ERR(((sys_slp_pmu_pd_mask << 8) & ~0x00000100) == 0);
    CPRAO_AON_SLP_PD_MASK_REG = (CPRAO_AON_SLP_PD_MASK_REG & ~0x00000100) | (sys_slp_pmu_pd_mask << 8);
}

__INLINE uint8_t cprao_aon_slp_pd_mask__sys_slp_pd_mask__getf(void)
{
    uint32_t localVal = CPRAO_AON_SLP_PD_MASK_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void cprao_aon_slp_pd_mask__sys_slp_pd_mask__setf(uint8_t sys_slp_pd_mask)
{
    ASSERT_ERR(((sys_slp_pd_mask << 7) & ~0x00000080) == 0);
    CPRAO_AON_SLP_PD_MASK_REG = (CPRAO_AON_SLP_PD_MASK_REG & ~0x00000080) | (sys_slp_pd_mask << 7);
}

__INLINE uint8_t cprao_aon_slp_pd_mask__ram_slp_pd_mask__getf(void)
{
    uint32_t localVal = CPRAO_AON_SLP_PD_MASK_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cprao_aon_slp_pd_mask__ram_slp_pd_mask__setf(uint8_t ram_slp_pd_mask)
{
    ASSERT_ERR(((ram_slp_pd_mask << 0) & ~0x00000001) == 0);
    CPRAO_AON_SLP_PD_MASK_REG = (CPRAO_AON_SLP_PD_MASK_REG & ~0x00000001) | (ram_slp_pd_mask << 0);
}

/**
 * @brief CPRAO_AON_MCLK_DIV_CLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     12      MCLK_DIV_CLK_EN   0
 *  10:00     MCLK_DIV_CLK_DIV   0x0
 * </pre>
 */
#define CPRAO_AON_MCLK_DIV_CLK_CTL_REG    (*(volatile uint32_t *)(0x40002410))
#define CPRAO_AON_MCLK_DIV_CLK_CTL_ADDR   0x40002410
#define CPRAO_AON_MCLK_DIV_CLK_CTL_OFFSET 0x00000010

__INLINE uint32_t cprao_aon_mclk_div_clk_ctl_get(void)
{
    return CPRAO_AON_MCLK_DIV_CLK_CTL_REG;
}

__INLINE void cprao_aon_mclk_div_clk_ctl_set(uint32_t value)
{
    CPRAO_AON_MCLK_DIV_CLK_CTL_REG = value;
}

// field definitions
#define MCLK_DIV_CLK_EN_BIT     0x00001000
#define MCLK_DIV_CLK_EN_POS     12
#define MCLK_DIV_CLK_DIV_MASK   0x000007FF
#define MCLK_DIV_CLK_DIV_LSB    0
#define MCLK_DIV_CLK_DIV_WIDTH  0x0000000B

#define MCLK_DIV_CLK_EN_RST     0x0
#define MCLK_DIV_CLK_DIV_RST    0x0

__INLINE void cprao_aon_mclk_div_clk_ctl_pack(uint8_t mclk_div_clk_en, uint16_t mclk_div_clk_div)
{
    ASSERT_ERR(((mclk_div_clk_en << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((mclk_div_clk_div << 0) & ~0x000007FF) == 0);
    CPRAO_AON_MCLK_DIV_CLK_CTL_REG =  (mclk_div_clk_en << 12) | (mclk_div_clk_div << 0);
}

__INLINE void cprao_aon_mclk_div_clk_ctl_unpack(uint8_t* mclk_div_clk_en, uint16_t* mclk_div_clk_div)
{
    uint32_t localVal = CPRAO_AON_MCLK_DIV_CLK_CTL_REG;

    *mclk_div_clk_en = (localVal & 0x00001000) >> 12;
    *mclk_div_clk_div = (localVal & 0x000007FF) >> 0;
}

__INLINE uint8_t cprao_aon_mclk_div_clk_ctl__mclk_div_clk_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_MCLK_DIV_CLK_CTL_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void cprao_aon_mclk_div_clk_ctl__mclk_div_clk_en__setf(uint8_t mclk_div_clk_en)
{
    ASSERT_ERR(((mclk_div_clk_en << 12) & ~0x00001000) == 0);
    CPRAO_AON_MCLK_DIV_CLK_CTL_REG = (CPRAO_AON_MCLK_DIV_CLK_CTL_REG & ~0x00001000) | (mclk_div_clk_en << 12);
}

__INLINE uint16_t cprao_aon_mclk_div_clk_ctl__mclk_div_clk_div__getf(void)
{
    uint32_t localVal = CPRAO_AON_MCLK_DIV_CLK_CTL_REG;
    return ((localVal & 0x000007FF) >> 0);
}

__INLINE void cprao_aon_mclk_div_clk_ctl__mclk_div_clk_div__setf(uint16_t mclk_div_clk_div)
{
    ASSERT_ERR(((mclk_div_clk_div << 0) & ~0x000007FF) == 0);
    CPRAO_AON_MCLK_DIV_CLK_CTL_REG = (CPRAO_AON_MCLK_DIV_CLK_CTL_REG & ~0x000007FF) | (mclk_div_clk_div << 0);
}

/**
 * @brief CPRAO_AON_RFPMU_SPI_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00        RFPMU_SPI_SEL   0
 * </pre>
 */
#define CPRAO_AON_RFPMU_SPI_CTL_REG    (*(volatile uint32_t *)(0x40002414))
#define CPRAO_AON_RFPMU_SPI_CTL_ADDR   0x40002414
#define CPRAO_AON_RFPMU_SPI_CTL_OFFSET 0x00000014

__INLINE uint32_t cprao_aon_rfpmu_spi_ctl_get(void)
{
    return CPRAO_AON_RFPMU_SPI_CTL_REG;
}

__INLINE void cprao_aon_rfpmu_spi_ctl_set(uint32_t value)
{
    CPRAO_AON_RFPMU_SPI_CTL_REG = value;
}

// field definitions
#define RFPMU_SPI_SEL_BIT    0x00000001
#define RFPMU_SPI_SEL_POS    0

#define RFPMU_SPI_SEL_RST    0x0

__INLINE uint8_t cprao_aon_rfpmu_spi_ctl__rfpmu_spi_sel__getf(void)
{
    uint32_t localVal = CPRAO_AON_RFPMU_SPI_CTL_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void cprao_aon_rfpmu_spi_ctl__rfpmu_spi_sel__setf(uint8_t rfpmu_spi_sel)
{
    ASSERT_ERR(((rfpmu_spi_sel << 0) & ~0x00000001) == 0);
    CPRAO_AON_RFPMU_SPI_CTL_REG = rfpmu_spi_sel << 0;
}

/**
 * @brief CPRAO_AON_SYS_TIME register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  11:00     MCLK_STABLE_TIME   0x0
 * </pre>
 */
#define CPRAO_AON_SYS_TIME_REG    (*(volatile uint32_t *)(0x4000241C))
#define CPRAO_AON_SYS_TIME_ADDR   0x4000241C
#define CPRAO_AON_SYS_TIME_OFFSET 0x0000001C

__INLINE uint32_t cprao_aon_sys_time_get(void)
{
    return CPRAO_AON_SYS_TIME_REG;
}

__INLINE void cprao_aon_sys_time_set(uint32_t value)
{
    CPRAO_AON_SYS_TIME_REG = value;
}

// field definitions
#define MCLK_STABLE_TIME_MASK   0x00000FFF
#define MCLK_STABLE_TIME_LSB    0
#define MCLK_STABLE_TIME_WIDTH  0x0000000C

#define MCLK_STABLE_TIME_RST    0x0

__INLINE uint16_t cprao_aon_sys_time__mclk_stable_time__getf(void)
{
    uint32_t localVal = CPRAO_AON_SYS_TIME_REG;
    ASSERT_ERR((localVal & ~0x00000FFF) == 0);
    return (localVal >> 0);
}

__INLINE void cprao_aon_sys_time__mclk_stable_time__setf(uint16_t mclk_stable_time)
{
    ASSERT_ERR(((mclk_stable_time << 0) & ~0x00000FFF) == 0);
    CPRAO_AON_SYS_TIME_REG = mclk_stable_time << 0;
}

/**
 * @brief CPRAO_AON_BBLDO_ADJ register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:04    CORELOD_ADJ_SLEEP   0x0
 *  03:00     CORELOD_ADJ_WORK   0x0
 * </pre>
 */
#define CPRAO_AON_BBLDO_ADJ_REG    (*(volatile uint32_t *)(0x40002420))
#define CPRAO_AON_BBLDO_ADJ_ADDR   0x40002420
#define CPRAO_AON_BBLDO_ADJ_OFFSET 0x00000020

__INLINE uint32_t cprao_aon_bbldo_adj_get(void)
{
    return CPRAO_AON_BBLDO_ADJ_REG;
}

__INLINE void cprao_aon_bbldo_adj_set(uint32_t value)
{
    CPRAO_AON_BBLDO_ADJ_REG = value;
}

// field definitions
#define CORELOD_ADJ_SLEEP_MASK   0x000000F0
#define CORELOD_ADJ_SLEEP_LSB    4
#define CORELOD_ADJ_SLEEP_WIDTH  0x00000004
#define CORELOD_ADJ_WORK_MASK    0x0000000F
#define CORELOD_ADJ_WORK_LSB     0
#define CORELOD_ADJ_WORK_WIDTH   0x00000004

#define CORELOD_ADJ_SLEEP_RST    0x0
#define CORELOD_ADJ_WORK_RST     0x0

__INLINE void cprao_aon_bbldo_adj_pack(uint8_t corelod_adj_sleep, uint8_t corelod_adj_work)
{
    ASSERT_ERR(((corelod_adj_sleep << 4) & ~0x000000F0) == 0);
    ASSERT_ERR(((corelod_adj_work << 0) & ~0x0000000F) == 0);
    CPRAO_AON_BBLDO_ADJ_REG =  (corelod_adj_sleep << 4) | (corelod_adj_work << 0);
}

__INLINE void cprao_aon_bbldo_adj_unpack(uint8_t* corelod_adj_sleep, uint8_t* corelod_adj_work)
{
    uint32_t localVal = CPRAO_AON_BBLDO_ADJ_REG;

    *corelod_adj_sleep = (localVal & 0x000000F0) >> 4;
    *corelod_adj_work = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cprao_aon_bbldo_adj__corelod_adj_sleep__getf(void)
{
    uint32_t localVal = CPRAO_AON_BBLDO_ADJ_REG;
    return ((localVal & 0x000000F0) >> 4);
}

__INLINE void cprao_aon_bbldo_adj__corelod_adj_sleep__setf(uint8_t corelod_adj_sleep)
{
    ASSERT_ERR(((corelod_adj_sleep << 4) & ~0x000000F0) == 0);
    CPRAO_AON_BBLDO_ADJ_REG = (CPRAO_AON_BBLDO_ADJ_REG & ~0x000000F0) | (corelod_adj_sleep << 4);
}

__INLINE uint8_t cprao_aon_bbldo_adj__corelod_adj_work__getf(void)
{
    uint32_t localVal = CPRAO_AON_BBLDO_ADJ_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cprao_aon_bbldo_adj__corelod_adj_work__setf(uint8_t corelod_adj_work)
{
    ASSERT_ERR(((corelod_adj_work << 0) & ~0x0000000F) == 0);
    CPRAO_AON_BBLDO_ADJ_REG = (CPRAO_AON_BBLDO_ADJ_REG & ~0x0000000F) | (corelod_adj_work << 0);
}

/**
 * @brief CPRAO_AON_VDD_RETMEM register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     03     VDD_RETMEM_HP_EN   0
 *  02:01        VDD_RETMEM_EN   0x0
 *     00     VDD_RETMEM_DELAY   0
 * </pre>
 */
#define CPRAO_AON_VDD_RETMEM_REG    (*(volatile uint32_t *)(0x40002424))
#define CPRAO_AON_VDD_RETMEM_ADDR   0x40002424
#define CPRAO_AON_VDD_RETMEM_OFFSET 0x00000024

__INLINE uint32_t cprao_aon_vdd_retmem_get(void)
{
    return CPRAO_AON_VDD_RETMEM_REG;
}

__INLINE void cprao_aon_vdd_retmem_set(uint32_t value)
{
    CPRAO_AON_VDD_RETMEM_REG = value;
}

// field definitions
#define VDD_RETMEM_HP_EN_BIT    0x00000008
#define VDD_RETMEM_HP_EN_POS    3
#define VDD_RETMEM_EN_MASK      0x00000006
#define VDD_RETMEM_EN_LSB       1
#define VDD_RETMEM_EN_WIDTH     0x00000002
#define VDD_RETMEM_DELAY_BIT    0x00000001
#define VDD_RETMEM_DELAY_POS    0

#define VDD_RETMEM_HP_EN_RST    0x0
#define VDD_RETMEM_EN_RST       0x0
#define VDD_RETMEM_DELAY_RST    0x0

__INLINE void cprao_aon_vdd_retmem_pack(uint8_t vdd_retmem_hp_en, uint8_t vdd_retmem_en, uint8_t vdd_retmem_delay)
{
    ASSERT_ERR(((vdd_retmem_hp_en << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((vdd_retmem_en << 1) & ~0x00000006) == 0);
    ASSERT_ERR(((vdd_retmem_delay << 0) & ~0x00000001) == 0);
    CPRAO_AON_VDD_RETMEM_REG =  (vdd_retmem_hp_en << 3) | (vdd_retmem_en << 1) | (vdd_retmem_delay << 0);
}

__INLINE void cprao_aon_vdd_retmem_unpack(uint8_t* vdd_retmem_hp_en, uint8_t* vdd_retmem_en, uint8_t* vdd_retmem_delay)
{
    uint32_t localVal = CPRAO_AON_VDD_RETMEM_REG;

    *vdd_retmem_hp_en = (localVal & 0x00000008) >> 3;
    *vdd_retmem_en = (localVal & 0x00000006) >> 1;
    *vdd_retmem_delay = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cprao_aon_vdd_retmem__vdd_retmem_hp_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_VDD_RETMEM_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cprao_aon_vdd_retmem__vdd_retmem_hp_en__setf(uint8_t vdd_retmem_hp_en)
{
    ASSERT_ERR(((vdd_retmem_hp_en << 3) & ~0x00000008) == 0);
    CPRAO_AON_VDD_RETMEM_REG = (CPRAO_AON_VDD_RETMEM_REG & ~0x00000008) | (vdd_retmem_hp_en << 3);
}

__INLINE uint8_t cprao_aon_vdd_retmem__vdd_retmem_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_VDD_RETMEM_REG;
    return ((localVal & 0x00000006) >> 1);
}

__INLINE void cprao_aon_vdd_retmem__vdd_retmem_en__setf(uint8_t vdd_retmem_en)
{
    ASSERT_ERR(((vdd_retmem_en << 1) & ~0x00000006) == 0);
    CPRAO_AON_VDD_RETMEM_REG = (CPRAO_AON_VDD_RETMEM_REG & ~0x00000006) | (vdd_retmem_en << 1);
}

__INLINE uint8_t cprao_aon_vdd_retmem__vdd_retmem_delay__getf(void)
{
    uint32_t localVal = CPRAO_AON_VDD_RETMEM_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cprao_aon_vdd_retmem__vdd_retmem_delay__setf(uint8_t vdd_retmem_delay)
{
    ASSERT_ERR(((vdd_retmem_delay << 0) & ~0x00000001) == 0);
    CPRAO_AON_VDD_RETMEM_REG = (CPRAO_AON_VDD_RETMEM_REG & ~0x00000001) | (vdd_retmem_delay << 0);
}

/**
 * @brief CPRAO_AON_LPO_TRIM register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  09:08              LPO_CTM   0x0
 *  06:00              LPO_RTM   0x0
 * </pre>
 */
#define CPRAO_AON_LPO_TRIM_REG    (*(volatile uint32_t *)(0x40002428))
#define CPRAO_AON_LPO_TRIM_ADDR   0x40002428
#define CPRAO_AON_LPO_TRIM_OFFSET 0x00000028

__INLINE uint32_t cprao_aon_lpo_trim_get(void)
{
    return CPRAO_AON_LPO_TRIM_REG;
}

__INLINE void cprao_aon_lpo_trim_set(uint32_t value)
{
    CPRAO_AON_LPO_TRIM_REG = value;
}

// field definitions
#define LPO_CTM_MASK   0x00000300
#define LPO_CTM_LSB    8
#define LPO_CTM_WIDTH  0x00000002
#define LPO_RTM_MASK   0x0000007F
#define LPO_RTM_LSB    0
#define LPO_RTM_WIDTH  0x00000007

#define LPO_CTM_RST    0x0
#define LPO_RTM_RST    0x0

__INLINE void cprao_aon_lpo_trim_pack(uint8_t lpo_ctm, uint8_t lpo_rtm)
{
    ASSERT_ERR(((lpo_ctm << 8) & ~0x00000300) == 0);
    ASSERT_ERR(((lpo_rtm << 0) & ~0x0000007F) == 0);
    CPRAO_AON_LPO_TRIM_REG =  (lpo_ctm << 8) | (lpo_rtm << 0);
}

__INLINE void cprao_aon_lpo_trim_unpack(uint8_t* lpo_ctm, uint8_t* lpo_rtm)
{
    uint32_t localVal = CPRAO_AON_LPO_TRIM_REG;

    *lpo_ctm = (localVal & 0x00000300) >> 8;
    *lpo_rtm = (localVal & 0x0000007F) >> 0;
}

__INLINE uint8_t cprao_aon_lpo_trim__lpo_ctm__getf(void)
{
    uint32_t localVal = CPRAO_AON_LPO_TRIM_REG;
    return ((localVal & 0x00000300) >> 8);
}

__INLINE void cprao_aon_lpo_trim__lpo_ctm__setf(uint8_t lpo_ctm)
{
    ASSERT_ERR(((lpo_ctm << 8) & ~0x00000300) == 0);
    CPRAO_AON_LPO_TRIM_REG = (CPRAO_AON_LPO_TRIM_REG & ~0x00000300) | (lpo_ctm << 8);
}

__INLINE uint8_t cprao_aon_lpo_trim__lpo_rtm__getf(void)
{
    uint32_t localVal = CPRAO_AON_LPO_TRIM_REG;
    return ((localVal & 0x0000007F) >> 0);
}

__INLINE void cprao_aon_lpo_trim__lpo_rtm__setf(uint8_t lpo_rtm)
{
    ASSERT_ERR(((lpo_rtm << 0) & ~0x0000007F) == 0);
    CPRAO_AON_LPO_TRIM_REG = (CPRAO_AON_LPO_TRIM_REG & ~0x0000007F) | (lpo_rtm << 0);
}

/**
 * @brief CPRAO_AON_XTL32K_VAL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04            XTL32K_EN   0
 *  03:00             XTL32K_V   0x0
 * </pre>
 */
#define CPRAO_AON_XTL32K_VAL_REG    (*(volatile uint32_t *)(0x4000242C))
#define CPRAO_AON_XTL32K_VAL_ADDR   0x4000242C
#define CPRAO_AON_XTL32K_VAL_OFFSET 0x0000002C

__INLINE uint32_t cprao_aon_xtl32k_val_get(void)
{
    return CPRAO_AON_XTL32K_VAL_REG;
}

__INLINE void cprao_aon_xtl32k_val_set(uint32_t value)
{
    CPRAO_AON_XTL32K_VAL_REG = value;
}

// field definitions
#define XTL32K_EN_BIT    0x00000010
#define XTL32K_EN_POS    4
#define XTL32K_V_MASK    0x0000000F
#define XTL32K_V_LSB     0
#define XTL32K_V_WIDTH   0x00000004

#define XTL32K_EN_RST    0x0
#define XTL32K_V_RST     0x0

__INLINE void cprao_aon_xtl32k_val_pack(uint8_t xtl32k_en, uint8_t xtl32k_v)
{
    ASSERT_ERR(((xtl32k_en << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((xtl32k_v << 0) & ~0x0000000F) == 0);
    CPRAO_AON_XTL32K_VAL_REG =  (xtl32k_en << 4) | (xtl32k_v << 0);
}

__INLINE void cprao_aon_xtl32k_val_unpack(uint8_t* xtl32k_en, uint8_t* xtl32k_v)
{
    uint32_t localVal = CPRAO_AON_XTL32K_VAL_REG;

    *xtl32k_en = (localVal & 0x00000010) >> 4;
    *xtl32k_v = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cprao_aon_xtl32k_val__xtl32k_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_XTL32K_VAL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cprao_aon_xtl32k_val__xtl32k_en__setf(uint8_t xtl32k_en)
{
    ASSERT_ERR(((xtl32k_en << 4) & ~0x00000010) == 0);
    CPRAO_AON_XTL32K_VAL_REG = (CPRAO_AON_XTL32K_VAL_REG & ~0x00000010) | (xtl32k_en << 4);
}

__INLINE uint8_t cprao_aon_xtl32k_val__xtl32k_v__getf(void)
{
    uint32_t localVal = CPRAO_AON_XTL32K_VAL_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cprao_aon_xtl32k_val__xtl32k_v__setf(uint8_t xtl32k_v)
{
    ASSERT_ERR(((xtl32k_v << 0) & ~0x0000000F) == 0);
    CPRAO_AON_XTL32K_VAL_REG = (CPRAO_AON_XTL32K_VAL_REG & ~0x0000000F) | (xtl32k_v << 0);
}

/**
 * @brief CPRAO_AON_RF_AONREG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04             DA_BG_EN   0
 *     03             OSCEN_AO   0
 *     02            DA_LDO_EN   0
 *     01           DA_LDO_SEL   0
 *     00           DA_DCXO_IC   0
 * </pre>
 */
#define CPRAO_AON_RF_AONREG_REG    (*(volatile uint32_t *)(0x40002430))
#define CPRAO_AON_RF_AONREG_ADDR   0x40002430
#define CPRAO_AON_RF_AONREG_OFFSET 0x00000030

__INLINE uint32_t cprao_aon_rf_aonreg_get(void)
{
    return CPRAO_AON_RF_AONREG_REG;
}

__INLINE void cprao_aon_rf_aonreg_set(uint32_t value)
{
    CPRAO_AON_RF_AONREG_REG = value;
}

// field definitions
#define DA_BG_EN_BIT      0x00000010
#define DA_BG_EN_POS      4
#define OSCEN_AO_BIT      0x00000008
#define OSCEN_AO_POS      3
#define DA_LDO_EN_BIT     0x00000004
#define DA_LDO_EN_POS     2
#define DA_LDO_SEL_BIT    0x00000002
#define DA_LDO_SEL_POS    1
#define DA_DCXO_IC_BIT    0x00000001
#define DA_DCXO_IC_POS    0

#define DA_BG_EN_RST      0x0
#define OSCEN_AO_RST      0x0
#define DA_LDO_EN_RST     0x0
#define DA_LDO_SEL_RST    0x0
#define DA_DCXO_IC_RST    0x0

__INLINE void cprao_aon_rf_aonreg_pack(uint8_t da_bg_en, uint8_t oscen_ao, uint8_t da_ldo_en, uint8_t da_ldo_sel, uint8_t da_dcxo_ic)
{
    ASSERT_ERR(((da_bg_en << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((oscen_ao << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((da_ldo_en << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((da_ldo_sel << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((da_dcxo_ic << 0) & ~0x00000001) == 0);
    CPRAO_AON_RF_AONREG_REG =  (da_bg_en << 4) | (oscen_ao << 3) | (da_ldo_en << 2) | (da_ldo_sel << 1) | (da_dcxo_ic << 0);
}

__INLINE void cprao_aon_rf_aonreg_unpack(uint8_t* da_bg_en, uint8_t* oscen_ao, uint8_t* da_ldo_en, uint8_t* da_ldo_sel, uint8_t* da_dcxo_ic)
{
    uint32_t localVal = CPRAO_AON_RF_AONREG_REG;

    *da_bg_en = (localVal & 0x00000010) >> 4;
    *oscen_ao = (localVal & 0x00000008) >> 3;
    *da_ldo_en = (localVal & 0x00000004) >> 2;
    *da_ldo_sel = (localVal & 0x00000002) >> 1;
    *da_dcxo_ic = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cprao_aon_rf_aonreg__da_bg_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_RF_AONREG_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cprao_aon_rf_aonreg__da_bg_en__setf(uint8_t da_bg_en)
{
    ASSERT_ERR(((da_bg_en << 4) & ~0x00000010) == 0);
    CPRAO_AON_RF_AONREG_REG = (CPRAO_AON_RF_AONREG_REG & ~0x00000010) | (da_bg_en << 4);
}

__INLINE uint8_t cprao_aon_rf_aonreg__oscen_ao__getf(void)
{
    uint32_t localVal = CPRAO_AON_RF_AONREG_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cprao_aon_rf_aonreg__oscen_ao__setf(uint8_t oscen_ao)
{
    ASSERT_ERR(((oscen_ao << 3) & ~0x00000008) == 0);
    CPRAO_AON_RF_AONREG_REG = (CPRAO_AON_RF_AONREG_REG & ~0x00000008) | (oscen_ao << 3);
}

__INLINE uint8_t cprao_aon_rf_aonreg__da_ldo_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_RF_AONREG_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cprao_aon_rf_aonreg__da_ldo_en__setf(uint8_t da_ldo_en)
{
    ASSERT_ERR(((da_ldo_en << 2) & ~0x00000004) == 0);
    CPRAO_AON_RF_AONREG_REG = (CPRAO_AON_RF_AONREG_REG & ~0x00000004) | (da_ldo_en << 2);
}

__INLINE uint8_t cprao_aon_rf_aonreg__da_ldo_sel__getf(void)
{
    uint32_t localVal = CPRAO_AON_RF_AONREG_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cprao_aon_rf_aonreg__da_ldo_sel__setf(uint8_t da_ldo_sel)
{
    ASSERT_ERR(((da_ldo_sel << 1) & ~0x00000002) == 0);
    CPRAO_AON_RF_AONREG_REG = (CPRAO_AON_RF_AONREG_REG & ~0x00000002) | (da_ldo_sel << 1);
}

__INLINE uint8_t cprao_aon_rf_aonreg__da_dcxo_ic__getf(void)
{
    uint32_t localVal = CPRAO_AON_RF_AONREG_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cprao_aon_rf_aonreg__da_dcxo_ic__setf(uint8_t da_dcxo_ic)
{
    ASSERT_ERR(((da_dcxo_ic << 0) & ~0x00000001) == 0);
    CPRAO_AON_RF_AONREG_REG = (CPRAO_AON_RF_AONREG_REG & ~0x00000001) | (da_dcxo_ic << 0);
}

/**
 * @brief CPRAO_AON_PECTRL1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00              pectrl1   0x0
 * </pre>
 */
#define CPRAO_AON_PECTRL1_REG    (*(volatile uint32_t *)(0x40002434))
#define CPRAO_AON_PECTRL1_ADDR   0x40002434
#define CPRAO_AON_PECTRL1_OFFSET 0x00000034

__INLINE uint32_t cprao_aon_pectrl1_get(void)
{
    return CPRAO_AON_PECTRL1_REG;
}

__INLINE void cprao_aon_pectrl1_set(uint32_t value)
{
    CPRAO_AON_PECTRL1_REG = value;
}

// field definitions
#define PECTRL_1_MASK   0xFFFFFFFF
#define PECTRL_1_LSB    0
#define PECTRL_1_WIDTH  0x00000020

#define PECTRL_1_RST    0x0

__INLINE uint32_t cprao_aon_pectrl1__pectrl_1__getf(void)
{
    uint32_t localVal = CPRAO_AON_PECTRL1_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void cprao_aon_pectrl1__pectrl_1__setf(uint32_t pectrl1)
{
    ASSERT_ERR(((pectrl1 << 0) & ~0xFFFFFFFF) == 0);
    CPRAO_AON_PECTRL1_REG = pectrl1 << 0;
}

/**
 * @brief CPRAO_AON_PECTRL2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00              pectrl2   0x0
 * </pre>
 */
#define CPRAO_AON_PECTRL2_REG    (*(volatile uint32_t *)(0x40002438))
#define CPRAO_AON_PECTRL2_ADDR   0x40002438
#define CPRAO_AON_PECTRL2_OFFSET 0x00000038

__INLINE uint32_t cprao_aon_pectrl2_get(void)
{
    return CPRAO_AON_PECTRL2_REG;
}

__INLINE void cprao_aon_pectrl2_set(uint32_t value)
{
    CPRAO_AON_PECTRL2_REG = value;
}

// field definitions
#define PECTRL_2_MASK   0xFFFFFFFF
#define PECTRL_2_LSB    0
#define PECTRL_2_WIDTH  0x00000020

#define PECTRL_2_RST    0x0

__INLINE uint32_t cprao_aon_pectrl2__pectrl_2__getf(void)
{
    uint32_t localVal = CPRAO_AON_PECTRL2_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void cprao_aon_pectrl2__pectrl_2__setf(uint32_t pectrl2)
{
    ASSERT_ERR(((pectrl2 << 0) & ~0xFFFFFFFF) == 0);
    CPRAO_AON_PECTRL2_REG = pectrl2 << 0;
}

/**
 * @brief CPRAO_AON_PUCTRL1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  03:00              puctrl1   0x0
 * </pre>
 */
#define CPRAO_AON_PUCTRL1_REG    (*(volatile uint32_t *)(0x4000243C))
#define CPRAO_AON_PUCTRL1_ADDR   0x4000243C
#define CPRAO_AON_PUCTRL1_OFFSET 0x0000003C

__INLINE uint32_t cprao_aon_puctrl1_get(void)
{
    return CPRAO_AON_PUCTRL1_REG;
}

__INLINE void cprao_aon_puctrl1_set(uint32_t value)
{
    CPRAO_AON_PUCTRL1_REG = value;
}

// field definitions
#define PUCTRL_1_MASK   0x0000000F
#define PUCTRL_1_LSB    0
#define PUCTRL_1_WIDTH  0x00000004

#define PUCTRL_1_RST    0x0

__INLINE uint8_t cprao_aon_puctrl1__puctrl_1__getf(void)
{
    uint32_t localVal = CPRAO_AON_PUCTRL1_REG;
    ASSERT_ERR((localVal & ~0x0000000F) == 0);
    return (localVal >> 0);
}

__INLINE void cprao_aon_puctrl1__puctrl_1__setf(uint8_t puctrl1)
{
    ASSERT_ERR(((puctrl1 << 0) & ~0x0000000F) == 0);
    CPRAO_AON_PUCTRL1_REG = puctrl1 << 0;
}

/**
 * @brief CPRAO_AON_VDD_SWITCH_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04            VDDROM_EN   0
 *     03           VDDRAM0_EN   0
 *     02           VDDRAM1_EN   0
 *     01          VDDLTRAM_EN   0
 *     00            VDDMDM_EN   0
 * </pre>
 */
#define CPRAO_AON_VDD_SWITCH_EN_REG    (*(volatile uint32_t *)(0x40002440))
#define CPRAO_AON_VDD_SWITCH_EN_ADDR   0x40002440
#define CPRAO_AON_VDD_SWITCH_EN_OFFSET 0x00000040

__INLINE uint32_t cprao_aon_vdd_switch_en_get(void)
{
    return CPRAO_AON_VDD_SWITCH_EN_REG;
}

__INLINE void cprao_aon_vdd_switch_en_set(uint32_t value)
{
    CPRAO_AON_VDD_SWITCH_EN_REG = value;
}

// field definitions
#define VDDROM_EN_BIT      0x00000010
#define VDDROM_EN_POS      4
#define VDDRAM0_EN_BIT     0x00000008
#define VDDRAM0_EN_POS     3
#define VDDRAM1_EN_BIT     0x00000004
#define VDDRAM1_EN_POS     2
#define VDDLTRAM_EN_BIT    0x00000002
#define VDDLTRAM_EN_POS    1
#define VDDMDM_EN_BIT      0x00000001
#define VDDMDM_EN_POS      0

#define VDDROM_EN_RST      0x0
#define VDDRAM0_EN_RST     0x0
#define VDDRAM1_EN_RST     0x0
#define VDDLTRAM_EN_RST    0x0
#define VDDMDM_EN_RST      0x0

__INLINE void cprao_aon_vdd_switch_en_pack(uint8_t vddrom_en, uint8_t vddram0_en, uint8_t vddram1_en, uint8_t vddltram_en, uint8_t vddmdm_en)
{
    ASSERT_ERR(((vddrom_en << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((vddram0_en << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((vddram1_en << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((vddltram_en << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((vddmdm_en << 0) & ~0x00000001) == 0);
    CPRAO_AON_VDD_SWITCH_EN_REG =  (vddrom_en << 4) | (vddram0_en << 3) | (vddram1_en << 2) | (vddltram_en << 1) | (vddmdm_en << 0);
}

__INLINE void cprao_aon_vdd_switch_en_unpack(uint8_t* vddrom_en, uint8_t* vddram0_en, uint8_t* vddram1_en, uint8_t* vddltram_en, uint8_t* vddmdm_en)
{
    uint32_t localVal = CPRAO_AON_VDD_SWITCH_EN_REG;

    *vddrom_en = (localVal & 0x00000010) >> 4;
    *vddram0_en = (localVal & 0x00000008) >> 3;
    *vddram1_en = (localVal & 0x00000004) >> 2;
    *vddltram_en = (localVal & 0x00000002) >> 1;
    *vddmdm_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cprao_aon_vdd_switch_en__vddrom_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_VDD_SWITCH_EN_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cprao_aon_vdd_switch_en__vddrom_en__setf(uint8_t vddrom_en)
{
    ASSERT_ERR(((vddrom_en << 4) & ~0x00000010) == 0);
    CPRAO_AON_VDD_SWITCH_EN_REG = (CPRAO_AON_VDD_SWITCH_EN_REG & ~0x00000010) | (vddrom_en << 4);
}

__INLINE uint8_t cprao_aon_vdd_switch_en__vddram0_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_VDD_SWITCH_EN_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cprao_aon_vdd_switch_en__vddram0_en__setf(uint8_t vddram0_en)
{
    ASSERT_ERR(((vddram0_en << 3) & ~0x00000008) == 0);
    CPRAO_AON_VDD_SWITCH_EN_REG = (CPRAO_AON_VDD_SWITCH_EN_REG & ~0x00000008) | (vddram0_en << 3);
}

__INLINE uint8_t cprao_aon_vdd_switch_en__vddram1_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_VDD_SWITCH_EN_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cprao_aon_vdd_switch_en__vddram1_en__setf(uint8_t vddram1_en)
{
    ASSERT_ERR(((vddram1_en << 2) & ~0x00000004) == 0);
    CPRAO_AON_VDD_SWITCH_EN_REG = (CPRAO_AON_VDD_SWITCH_EN_REG & ~0x00000004) | (vddram1_en << 2);
}

__INLINE uint8_t cprao_aon_vdd_switch_en__vddltram_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_VDD_SWITCH_EN_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cprao_aon_vdd_switch_en__vddltram_en__setf(uint8_t vddltram_en)
{
    ASSERT_ERR(((vddltram_en << 1) & ~0x00000002) == 0);
    CPRAO_AON_VDD_SWITCH_EN_REG = (CPRAO_AON_VDD_SWITCH_EN_REG & ~0x00000002) | (vddltram_en << 1);
}

__INLINE uint8_t cprao_aon_vdd_switch_en__vddmdm_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_VDD_SWITCH_EN_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cprao_aon_vdd_switch_en__vddmdm_en__setf(uint8_t vddmdm_en)
{
    ASSERT_ERR(((vddmdm_en << 0) & ~0x00000001) == 0);
    CPRAO_AON_VDD_SWITCH_EN_REG = (CPRAO_AON_VDD_SWITCH_EN_REG & ~0x00000001) | (vddmdm_en << 0);
}

/**
 * @brief CPRAO_AON_VDD_ISO_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04            VDDROM_EN   0
 *     03           VDDRAM0_EN   0
 *     02           VDDRAM1_EN   0
 *     01          VDDLTRAM_EN   0
 *     00            VDDMDM_EN   0
 * </pre>
 */
#define CPRAO_AON_VDD_ISO_EN_REG    (*(volatile uint32_t *)(0x40002444))
#define CPRAO_AON_VDD_ISO_EN_ADDR   0x40002444
#define CPRAO_AON_VDD_ISO_EN_OFFSET 0x00000044

__INLINE uint32_t cprao_aon_vdd_iso_en_get(void)
{
    return CPRAO_AON_VDD_ISO_EN_REG;
}

__INLINE void cprao_aon_vdd_iso_en_set(uint32_t value)
{
    CPRAO_AON_VDD_ISO_EN_REG = value;
}

// field definitions
#define VDDROM_EN_BIT      0x00000010
#define VDDROM_EN_POS      4
#define VDDRAM0_EN_BIT     0x00000008
#define VDDRAM0_EN_POS     3
#define VDDRAM1_EN_BIT     0x00000004
#define VDDRAM1_EN_POS     2
#define VDDLTRAM_EN_BIT    0x00000002
#define VDDLTRAM_EN_POS    1
#define VDDMDM_EN_BIT      0x00000001
#define VDDMDM_EN_POS      0

#define VDDROM_EN_RST      0x0
#define VDDRAM0_EN_RST     0x0
#define VDDRAM1_EN_RST     0x0
#define VDDLTRAM_EN_RST    0x0
#define VDDMDM_EN_RST      0x0

__INLINE void cprao_aon_vdd_iso_en_pack(uint8_t vddrom_en, uint8_t vddram0_en, uint8_t vddram1_en, uint8_t vddltram_en, uint8_t vddmdm_en)
{
    ASSERT_ERR(((vddrom_en << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((vddram0_en << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((vddram1_en << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((vddltram_en << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((vddmdm_en << 0) & ~0x00000001) == 0);
    CPRAO_AON_VDD_ISO_EN_REG =  (vddrom_en << 4) | (vddram0_en << 3) | (vddram1_en << 2) | (vddltram_en << 1) | (vddmdm_en << 0);
}

__INLINE void cprao_aon_vdd_iso_en_unpack(uint8_t* vddrom_en, uint8_t* vddram0_en, uint8_t* vddram1_en, uint8_t* vddltram_en, uint8_t* vddmdm_en)
{
    uint32_t localVal = CPRAO_AON_VDD_ISO_EN_REG;

    *vddrom_en = (localVal & 0x00000010) >> 4;
    *vddram0_en = (localVal & 0x00000008) >> 3;
    *vddram1_en = (localVal & 0x00000004) >> 2;
    *vddltram_en = (localVal & 0x00000002) >> 1;
    *vddmdm_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cprao_aon_vdd_iso_en__vddrom_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_VDD_ISO_EN_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cprao_aon_vdd_iso_en__vddrom_en__setf(uint8_t vddrom_en)
{
    ASSERT_ERR(((vddrom_en << 4) & ~0x00000010) == 0);
    CPRAO_AON_VDD_ISO_EN_REG = (CPRAO_AON_VDD_ISO_EN_REG & ~0x00000010) | (vddrom_en << 4);
}

__INLINE uint8_t cprao_aon_vdd_iso_en__vddram0_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_VDD_ISO_EN_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cprao_aon_vdd_iso_en__vddram0_en__setf(uint8_t vddram0_en)
{
    ASSERT_ERR(((vddram0_en << 3) & ~0x00000008) == 0);
    CPRAO_AON_VDD_ISO_EN_REG = (CPRAO_AON_VDD_ISO_EN_REG & ~0x00000008) | (vddram0_en << 3);
}

__INLINE uint8_t cprao_aon_vdd_iso_en__vddram1_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_VDD_ISO_EN_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cprao_aon_vdd_iso_en__vddram1_en__setf(uint8_t vddram1_en)
{
    ASSERT_ERR(((vddram1_en << 2) & ~0x00000004) == 0);
    CPRAO_AON_VDD_ISO_EN_REG = (CPRAO_AON_VDD_ISO_EN_REG & ~0x00000004) | (vddram1_en << 2);
}

__INLINE uint8_t cprao_aon_vdd_iso_en__vddltram_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_VDD_ISO_EN_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cprao_aon_vdd_iso_en__vddltram_en__setf(uint8_t vddltram_en)
{
    ASSERT_ERR(((vddltram_en << 1) & ~0x00000002) == 0);
    CPRAO_AON_VDD_ISO_EN_REG = (CPRAO_AON_VDD_ISO_EN_REG & ~0x00000002) | (vddltram_en << 1);
}

__INLINE uint8_t cprao_aon_vdd_iso_en__vddmdm_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_VDD_ISO_EN_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cprao_aon_vdd_iso_en__vddmdm_en__setf(uint8_t vddmdm_en)
{
    ASSERT_ERR(((vddmdm_en << 0) & ~0x00000001) == 0);
    CPRAO_AON_VDD_ISO_EN_REG = (CPRAO_AON_VDD_ISO_EN_REG & ~0x00000001) | (vddmdm_en << 0);
}

/**
 * @brief CPRAO_AON_LPOLDO_ADJ register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  02:00        BB_LPOLDO_ADJ   0x0
 * </pre>
 */
#define CPRAO_AON_LPOLDO_ADJ_REG    (*(volatile uint32_t *)(0x40002448))
#define CPRAO_AON_LPOLDO_ADJ_ADDR   0x40002448
#define CPRAO_AON_LPOLDO_ADJ_OFFSET 0x00000048

__INLINE uint32_t cprao_aon_lpoldo_adj_get(void)
{
    return CPRAO_AON_LPOLDO_ADJ_REG;
}

__INLINE void cprao_aon_lpoldo_adj_set(uint32_t value)
{
    CPRAO_AON_LPOLDO_ADJ_REG = value;
}

// field definitions
#define BB_LPOLDO_ADJ_MASK   0x00000007
#define BB_LPOLDO_ADJ_LSB    0
#define BB_LPOLDO_ADJ_WIDTH  0x00000003

#define BB_LPOLDO_ADJ_RST    0x0

__INLINE uint8_t cprao_aon_lpoldo_adj__bb_lpoldo_adj__getf(void)
{
    uint32_t localVal = CPRAO_AON_LPOLDO_ADJ_REG;
    ASSERT_ERR((localVal & ~0x00000007) == 0);
    return (localVal >> 0);
}

__INLINE void cprao_aon_lpoldo_adj__bb_lpoldo_adj__setf(uint8_t bb_lpoldo_adj)
{
    ASSERT_ERR(((bb_lpoldo_adj << 0) & ~0x00000007) == 0);
    CPRAO_AON_LPOLDO_ADJ_REG = bb_lpoldo_adj << 0;
}

/**
 * @brief CPRAO_AON_RETMEMLDO_ADJ register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  02:00     BB_RETMEMLDO_ADJ   0x0
 * </pre>
 */
#define CPRAO_AON_RETMEMLDO_ADJ_REG    (*(volatile uint32_t *)(0x4000244C))
#define CPRAO_AON_RETMEMLDO_ADJ_ADDR   0x4000244C
#define CPRAO_AON_RETMEMLDO_ADJ_OFFSET 0x0000004C

__INLINE uint32_t cprao_aon_retmemldo_adj_get(void)
{
    return CPRAO_AON_RETMEMLDO_ADJ_REG;
}

__INLINE void cprao_aon_retmemldo_adj_set(uint32_t value)
{
    CPRAO_AON_RETMEMLDO_ADJ_REG = value;
}

// field definitions
#define BB_RETMEMLDO_ADJ_MASK   0x00000007
#define BB_RETMEMLDO_ADJ_LSB    0
#define BB_RETMEMLDO_ADJ_WIDTH  0x00000003

#define BB_RETMEMLDO_ADJ_RST    0x0

__INLINE uint8_t cprao_aon_retmemldo_adj__bb_retmemldo_adj__getf(void)
{
    uint32_t localVal = CPRAO_AON_RETMEMLDO_ADJ_REG;
    ASSERT_ERR((localVal & ~0x00000007) == 0);
    return (localVal >> 0);
}

__INLINE void cprao_aon_retmemldo_adj__bb_retmemldo_adj__setf(uint8_t bb_retmemldo_adj)
{
    ASSERT_ERR(((bb_retmemldo_adj << 0) & ~0x00000007) == 0);
    CPRAO_AON_RETMEMLDO_ADJ_REG = bb_retmemldo_adj << 0;
}

/**
 * @brief CPRAO_AON_CORELDO_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00      BB_CORERFLDO_EN   0
 * </pre>
 */
#define CPRAO_AON_CORELDO_EN_REG    (*(volatile uint32_t *)(0x40002450))
#define CPRAO_AON_CORELDO_EN_ADDR   0x40002450
#define CPRAO_AON_CORELDO_EN_OFFSET 0x00000050

__INLINE uint32_t cprao_aon_coreldo_en_get(void)
{
    return CPRAO_AON_CORELDO_EN_REG;
}

__INLINE void cprao_aon_coreldo_en_set(uint32_t value)
{
    CPRAO_AON_CORELDO_EN_REG = value;
}

// field definitions
#define BB_CORERFLDO_EN_BIT    0x00000001
#define BB_CORERFLDO_EN_POS    0

#define BB_CORERFLDO_EN_RST    0x0

__INLINE uint8_t cprao_aon_coreldo_en__bb_corerfldo_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_CORELDO_EN_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void cprao_aon_coreldo_en__bb_corerfldo_en__setf(uint8_t bb_corerfldo_en)
{
    ASSERT_ERR(((bb_corerfldo_en << 0) & ~0x00000001) == 0);
    CPRAO_AON_CORELDO_EN_REG = bb_corerfldo_en << 0;
}

/**
 * @brief CPRAO_AON_DCDC_CTR_REG0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     06          DCDC_EN_SEL   0
 *     05      DCDC_BG_EN_SOFT   0
 *     04         DCDC_EN_SOFT   0
 *     03        DCDC_VOUTDOWM   0
 *     02         DCDC_CL_CTRL   0
 *  01:00         DCDC_PDRSLOW   0x0
 * </pre>
 */
#define CPRAO_AON_DCDC_CTR_REG0_REG    (*(volatile uint32_t *)(0x40002454))
#define CPRAO_AON_DCDC_CTR_REG0_ADDR   0x40002454
#define CPRAO_AON_DCDC_CTR_REG0_OFFSET 0x00000054

__INLINE uint32_t cprao_aon_dcdc_ctr_reg0_get(void)
{
    return CPRAO_AON_DCDC_CTR_REG0_REG;
}

__INLINE void cprao_aon_dcdc_ctr_reg0_set(uint32_t value)
{
    CPRAO_AON_DCDC_CTR_REG0_REG = value;
}

// field definitions
#define DCDC_EN_SEL_BIT        0x00000040
#define DCDC_EN_SEL_POS        6
#define DCDC_BG_EN_SOFT_BIT    0x00000020
#define DCDC_BG_EN_SOFT_POS    5
#define DCDC_EN_SOFT_BIT       0x00000010
#define DCDC_EN_SOFT_POS       4
#define DCDC_VOUTDOWM_BIT      0x00000008
#define DCDC_VOUTDOWM_POS      3
#define DCDC_CL_CTRL_BIT       0x00000004
#define DCDC_CL_CTRL_POS       2
#define DCDC_PDRSLOW_MASK      0x00000003
#define DCDC_PDRSLOW_LSB       0
#define DCDC_PDRSLOW_WIDTH     0x00000002

#define DCDC_EN_SEL_RST        0x0
#define DCDC_BG_EN_SOFT_RST    0x0
#define DCDC_EN_SOFT_RST       0x0
#define DCDC_VOUTDOWM_RST      0x0
#define DCDC_CL_CTRL_RST       0x0
#define DCDC_PDRSLOW_RST       0x0

__INLINE void cprao_aon_dcdc_ctr_reg0_pack(uint8_t dcdc_en_sel, uint8_t dcdc_bg_en_soft, uint8_t dcdc_en_soft, uint8_t dcdc_voutdowm, uint8_t dcdc_cl_ctrl, uint8_t dcdc_pdrslow)
{
    ASSERT_ERR(((dcdc_en_sel << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((dcdc_bg_en_soft << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((dcdc_en_soft << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((dcdc_voutdowm << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((dcdc_cl_ctrl << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((dcdc_pdrslow << 0) & ~0x00000003) == 0);
    CPRAO_AON_DCDC_CTR_REG0_REG =  (dcdc_en_sel << 6) | (dcdc_bg_en_soft << 5) | (dcdc_en_soft << 4) | (dcdc_voutdowm << 3) | (dcdc_cl_ctrl << 2) | (dcdc_pdrslow << 0);
}

__INLINE void cprao_aon_dcdc_ctr_reg0_unpack(uint8_t* dcdc_en_sel, uint8_t* dcdc_bg_en_soft, uint8_t* dcdc_en_soft, uint8_t* dcdc_voutdowm, uint8_t* dcdc_cl_ctrl, uint8_t* dcdc_pdrslow)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG0_REG;

    *dcdc_en_sel = (localVal & 0x00000040) >> 6;
    *dcdc_bg_en_soft = (localVal & 0x00000020) >> 5;
    *dcdc_en_soft = (localVal & 0x00000010) >> 4;
    *dcdc_voutdowm = (localVal & 0x00000008) >> 3;
    *dcdc_cl_ctrl = (localVal & 0x00000004) >> 2;
    *dcdc_pdrslow = (localVal & 0x00000003) >> 0;
}

__INLINE uint8_t cprao_aon_dcdc_ctr_reg0__dcdc_en_sel__getf(void)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG0_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void cprao_aon_dcdc_ctr_reg0__dcdc_en_sel__setf(uint8_t dcdc_en_sel)
{
    ASSERT_ERR(((dcdc_en_sel << 6) & ~0x00000040) == 0);
    CPRAO_AON_DCDC_CTR_REG0_REG = (CPRAO_AON_DCDC_CTR_REG0_REG & ~0x00000040) | (dcdc_en_sel << 6);
}

__INLINE uint8_t cprao_aon_dcdc_ctr_reg0__dcdc_bg_en_soft__getf(void)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG0_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void cprao_aon_dcdc_ctr_reg0__dcdc_bg_en_soft__setf(uint8_t dcdc_bg_en_soft)
{
    ASSERT_ERR(((dcdc_bg_en_soft << 5) & ~0x00000020) == 0);
    CPRAO_AON_DCDC_CTR_REG0_REG = (CPRAO_AON_DCDC_CTR_REG0_REG & ~0x00000020) | (dcdc_bg_en_soft << 5);
}

__INLINE uint8_t cprao_aon_dcdc_ctr_reg0__dcdc_en_soft__getf(void)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG0_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cprao_aon_dcdc_ctr_reg0__dcdc_en_soft__setf(uint8_t dcdc_en_soft)
{
    ASSERT_ERR(((dcdc_en_soft << 4) & ~0x00000010) == 0);
    CPRAO_AON_DCDC_CTR_REG0_REG = (CPRAO_AON_DCDC_CTR_REG0_REG & ~0x00000010) | (dcdc_en_soft << 4);
}

__INLINE uint8_t cprao_aon_dcdc_ctr_reg0__dcdc_voutdowm__getf(void)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG0_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cprao_aon_dcdc_ctr_reg0__dcdc_voutdowm__setf(uint8_t dcdc_voutdowm)
{
    ASSERT_ERR(((dcdc_voutdowm << 3) & ~0x00000008) == 0);
    CPRAO_AON_DCDC_CTR_REG0_REG = (CPRAO_AON_DCDC_CTR_REG0_REG & ~0x00000008) | (dcdc_voutdowm << 3);
}

__INLINE uint8_t cprao_aon_dcdc_ctr_reg0__dcdc_cl_ctrl__getf(void)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG0_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cprao_aon_dcdc_ctr_reg0__dcdc_cl_ctrl__setf(uint8_t dcdc_cl_ctrl)
{
    ASSERT_ERR(((dcdc_cl_ctrl << 2) & ~0x00000004) == 0);
    CPRAO_AON_DCDC_CTR_REG0_REG = (CPRAO_AON_DCDC_CTR_REG0_REG & ~0x00000004) | (dcdc_cl_ctrl << 2);
}

__INLINE uint8_t cprao_aon_dcdc_ctr_reg0__dcdc_pdrslow__getf(void)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG0_REG;
    return ((localVal & 0x00000003) >> 0);
}

__INLINE void cprao_aon_dcdc_ctr_reg0__dcdc_pdrslow__setf(uint8_t dcdc_pdrslow)
{
    ASSERT_ERR(((dcdc_pdrslow << 0) & ~0x00000003) == 0);
    CPRAO_AON_DCDC_CTR_REG0_REG = (CPRAO_AON_DCDC_CTR_REG0_REG & ~0x00000003) | (dcdc_pdrslow << 0);
}

/**
 * @brief CPRAO_AON_DCDC_CTR_REG1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  30:28            DCDC_CTRL   0x0
 *     27             DCDC_DCM   0
 *  26:22        DCDC_VREF_CAL   0x0
 *  21:17             DCDC_CAL   0x0
 *  16:11           DCDC_STBOP   0x0
 *     10        DCDC_DEADTIME   0
 *     09          DCDC_ZCD_EN   0
 *  08:04         DCDC_FREQCAL   0x0
 *     03          DCDC_DISPFM   0
 *  02:01              DCDC_CF   0x0
 *     00           DCDC_LP_EN   0
 * </pre>
 */
#define CPRAO_AON_DCDC_CTR_REG1_REG    (*(volatile uint32_t *)(0x40002458))
#define CPRAO_AON_DCDC_CTR_REG1_ADDR   0x40002458
#define CPRAO_AON_DCDC_CTR_REG1_OFFSET 0x00000058

__INLINE uint32_t cprao_aon_dcdc_ctr_reg1_get(void)
{
    return CPRAO_AON_DCDC_CTR_REG1_REG;
}

__INLINE void cprao_aon_dcdc_ctr_reg1_set(uint32_t value)
{
    CPRAO_AON_DCDC_CTR_REG1_REG = value;
}

// field definitions
#define DCDC_CTRL_MASK       0x70000000
#define DCDC_CTRL_LSB        28
#define DCDC_CTRL_WIDTH      0x00000003
#define DCDC_DCM_BIT         0x08000000
#define DCDC_DCM_POS         27
#define DCDC_VREF_CAL_MASK   0x07C00000
#define DCDC_VREF_CAL_LSB    22
#define DCDC_VREF_CAL_WIDTH  0x00000005
#define DCDC_CAL_MASK        0x003E0000
#define DCDC_CAL_LSB         17
#define DCDC_CAL_WIDTH       0x00000005
#define DCDC_STBOP_MASK      0x0001F800
#define DCDC_STBOP_LSB       11
#define DCDC_STBOP_WIDTH     0x00000006
#define DCDC_DEADTIME_BIT    0x00000400
#define DCDC_DEADTIME_POS    10
#define DCDC_ZCD_EN_BIT      0x00000200
#define DCDC_ZCD_EN_POS      9
#define DCDC_FREQCAL_MASK    0x000001F0
#define DCDC_FREQCAL_LSB     4
#define DCDC_FREQCAL_WIDTH   0x00000005
#define DCDC_DISPFM_BIT      0x00000008
#define DCDC_DISPFM_POS      3
#define DCDC_CF_MASK         0x00000006
#define DCDC_CF_LSB          1
#define DCDC_CF_WIDTH        0x00000002
#define DCDC_LP_EN_BIT       0x00000001
#define DCDC_LP_EN_POS       0

#define DCDC_CTRL_RST        0x0
#define DCDC_DCM_RST         0x0
#define DCDC_VREF_CAL_RST    0x0
#define DCDC_CAL_RST         0x0
#define DCDC_STBOP_RST       0x0
#define DCDC_DEADTIME_RST    0x0
#define DCDC_ZCD_EN_RST      0x0
#define DCDC_FREQCAL_RST     0x0
#define DCDC_DISPFM_RST      0x0
#define DCDC_CF_RST          0x0
#define DCDC_LP_EN_RST       0x0

__INLINE void cprao_aon_dcdc_ctr_reg1_pack(uint8_t dcdc_ctrl, uint8_t dcdc_dcm, uint8_t dcdc_vref_cal, uint8_t dcdc_cal, uint8_t dcdc_stbop, uint8_t dcdc_deadtime, uint8_t dcdc_zcd_en, uint8_t dcdc_freqcal, uint8_t dcdc_dispfm, uint8_t dcdc_cf, uint8_t dcdc_lp_en)
{
    ASSERT_ERR(((dcdc_ctrl << 28) & ~0x70000000) == 0);
    ASSERT_ERR(((dcdc_dcm << 27) & ~0x08000000) == 0);
    ASSERT_ERR(((dcdc_vref_cal << 22) & ~0x07C00000) == 0);
    ASSERT_ERR(((dcdc_cal << 17) & ~0x003E0000) == 0);
    ASSERT_ERR(((dcdc_stbop << 11) & ~0x0001F800) == 0);
    ASSERT_ERR(((dcdc_deadtime << 10) & ~0x00000400) == 0);
    ASSERT_ERR(((dcdc_zcd_en << 9) & ~0x00000200) == 0);
    ASSERT_ERR(((dcdc_freqcal << 4) & ~0x000001F0) == 0);
    ASSERT_ERR(((dcdc_dispfm << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((dcdc_cf << 1) & ~0x00000006) == 0);
    ASSERT_ERR(((dcdc_lp_en << 0) & ~0x00000001) == 0);
    CPRAO_AON_DCDC_CTR_REG1_REG =  (dcdc_ctrl << 28) | (dcdc_dcm << 27) | (dcdc_vref_cal << 22) | (dcdc_cal << 17) | (dcdc_stbop << 11) | (dcdc_deadtime << 10) | (dcdc_zcd_en << 9) | (dcdc_freqcal << 4) | (dcdc_dispfm << 3) | (dcdc_cf << 1) | (dcdc_lp_en << 0);
}

__INLINE void cprao_aon_dcdc_ctr_reg1_unpack(uint8_t* dcdc_ctrl, uint8_t* dcdc_dcm, uint8_t* dcdc_vref_cal, uint8_t* dcdc_cal, uint8_t* dcdc_stbop, uint8_t* dcdc_deadtime, uint8_t* dcdc_zcd_en, uint8_t* dcdc_freqcal, uint8_t* dcdc_dispfm, uint8_t* dcdc_cf, uint8_t* dcdc_lp_en)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG1_REG;

    *dcdc_ctrl = (localVal & 0x70000000) >> 28;
    *dcdc_dcm = (localVal & 0x08000000) >> 27;
    *dcdc_vref_cal = (localVal & 0x07C00000) >> 22;
    *dcdc_cal = (localVal & 0x003E0000) >> 17;
    *dcdc_stbop = (localVal & 0x0001F800) >> 11;
    *dcdc_deadtime = (localVal & 0x00000400) >> 10;
    *dcdc_zcd_en = (localVal & 0x00000200) >> 9;
    *dcdc_freqcal = (localVal & 0x000001F0) >> 4;
    *dcdc_dispfm = (localVal & 0x00000008) >> 3;
    *dcdc_cf = (localVal & 0x00000006) >> 1;
    *dcdc_lp_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cprao_aon_dcdc_ctr_reg1__dcdc_ctrl__getf(void)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG1_REG;
    return ((localVal & 0x70000000) >> 28);
}

__INLINE void cprao_aon_dcdc_ctr_reg1__dcdc_ctrl__setf(uint8_t dcdc_ctrl)
{
    ASSERT_ERR(((dcdc_ctrl << 28) & ~0x70000000) == 0);
    CPRAO_AON_DCDC_CTR_REG1_REG = (CPRAO_AON_DCDC_CTR_REG1_REG & ~0x70000000) | (dcdc_ctrl << 28);
}

__INLINE uint8_t cprao_aon_dcdc_ctr_reg1__dcdc_dcm__getf(void)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG1_REG;
    return ((localVal & 0x08000000) >> 27);
}

__INLINE void cprao_aon_dcdc_ctr_reg1__dcdc_dcm__setf(uint8_t dcdc_dcm)
{
    ASSERT_ERR(((dcdc_dcm << 27) & ~0x08000000) == 0);
    CPRAO_AON_DCDC_CTR_REG1_REG = (CPRAO_AON_DCDC_CTR_REG1_REG & ~0x08000000) | (dcdc_dcm << 27);
}

__INLINE uint8_t cprao_aon_dcdc_ctr_reg1__dcdc_vref_cal__getf(void)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG1_REG;
    return ((localVal & 0x07C00000) >> 22);
}

__INLINE void cprao_aon_dcdc_ctr_reg1__dcdc_vref_cal__setf(uint8_t dcdc_vref_cal)
{
    ASSERT_ERR(((dcdc_vref_cal << 22) & ~0x07C00000) == 0);
    CPRAO_AON_DCDC_CTR_REG1_REG = (CPRAO_AON_DCDC_CTR_REG1_REG & ~0x07C00000) | (dcdc_vref_cal << 22);
}

__INLINE uint8_t cprao_aon_dcdc_ctr_reg1__dcdc_cal__getf(void)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG1_REG;
    return ((localVal & 0x003E0000) >> 17);
}

__INLINE void cprao_aon_dcdc_ctr_reg1__dcdc_cal__setf(uint8_t dcdc_cal)
{
    ASSERT_ERR(((dcdc_cal << 17) & ~0x003E0000) == 0);
    CPRAO_AON_DCDC_CTR_REG1_REG = (CPRAO_AON_DCDC_CTR_REG1_REG & ~0x003E0000) | (dcdc_cal << 17);
}

__INLINE uint8_t cprao_aon_dcdc_ctr_reg1__dcdc_stbop__getf(void)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG1_REG;
    return ((localVal & 0x0001F800) >> 11);
}

__INLINE void cprao_aon_dcdc_ctr_reg1__dcdc_stbop__setf(uint8_t dcdc_stbop)
{
    ASSERT_ERR(((dcdc_stbop << 11) & ~0x0001F800) == 0);
    CPRAO_AON_DCDC_CTR_REG1_REG = (CPRAO_AON_DCDC_CTR_REG1_REG & ~0x0001F800) | (dcdc_stbop << 11);
}

__INLINE uint8_t cprao_aon_dcdc_ctr_reg1__dcdc_deadtime__getf(void)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG1_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE void cprao_aon_dcdc_ctr_reg1__dcdc_deadtime__setf(uint8_t dcdc_deadtime)
{
    ASSERT_ERR(((dcdc_deadtime << 10) & ~0x00000400) == 0);
    CPRAO_AON_DCDC_CTR_REG1_REG = (CPRAO_AON_DCDC_CTR_REG1_REG & ~0x00000400) | (dcdc_deadtime << 10);
}

__INLINE uint8_t cprao_aon_dcdc_ctr_reg1__dcdc_zcd_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG1_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE void cprao_aon_dcdc_ctr_reg1__dcdc_zcd_en__setf(uint8_t dcdc_zcd_en)
{
    ASSERT_ERR(((dcdc_zcd_en << 9) & ~0x00000200) == 0);
    CPRAO_AON_DCDC_CTR_REG1_REG = (CPRAO_AON_DCDC_CTR_REG1_REG & ~0x00000200) | (dcdc_zcd_en << 9);
}

__INLINE uint8_t cprao_aon_dcdc_ctr_reg1__dcdc_freqcal__getf(void)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG1_REG;
    return ((localVal & 0x000001F0) >> 4);
}

__INLINE void cprao_aon_dcdc_ctr_reg1__dcdc_freqcal__setf(uint8_t dcdc_freqcal)
{
    ASSERT_ERR(((dcdc_freqcal << 4) & ~0x000001F0) == 0);
    CPRAO_AON_DCDC_CTR_REG1_REG = (CPRAO_AON_DCDC_CTR_REG1_REG & ~0x000001F0) | (dcdc_freqcal << 4);
}

__INLINE uint8_t cprao_aon_dcdc_ctr_reg1__dcdc_dispfm__getf(void)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG1_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cprao_aon_dcdc_ctr_reg1__dcdc_dispfm__setf(uint8_t dcdc_dispfm)
{
    ASSERT_ERR(((dcdc_dispfm << 3) & ~0x00000008) == 0);
    CPRAO_AON_DCDC_CTR_REG1_REG = (CPRAO_AON_DCDC_CTR_REG1_REG & ~0x00000008) | (dcdc_dispfm << 3);
}

__INLINE uint8_t cprao_aon_dcdc_ctr_reg1__dcdc_cf__getf(void)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG1_REG;
    return ((localVal & 0x00000006) >> 1);
}

__INLINE void cprao_aon_dcdc_ctr_reg1__dcdc_cf__setf(uint8_t dcdc_cf)
{
    ASSERT_ERR(((dcdc_cf << 1) & ~0x00000006) == 0);
    CPRAO_AON_DCDC_CTR_REG1_REG = (CPRAO_AON_DCDC_CTR_REG1_REG & ~0x00000006) | (dcdc_cf << 1);
}

__INLINE uint8_t cprao_aon_dcdc_ctr_reg1__dcdc_lp_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_DCDC_CTR_REG1_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cprao_aon_dcdc_ctr_reg1__dcdc_lp_en__setf(uint8_t dcdc_lp_en)
{
    ASSERT_ERR(((dcdc_lp_en << 0) & ~0x00000001) == 0);
    CPRAO_AON_DCDC_CTR_REG1_REG = (CPRAO_AON_DCDC_CTR_REG1_REG & ~0x00000001) | (dcdc_lp_en << 0);
}

/**
 * @brief CPRAO_AON_CLKEN_GRCTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     05      bt32k_clk_ao_en   0
 *     04        TIMER_AO_RSTN   0
 *     03    TIMER1_AO_PCLK_EN   0
 *     02    TIMER0_AO_PCLK_EN   0
 *     01           RTC_CLK_EN   0
 *     00     TIMER_AO_PCLK_EN   0
 * </pre>
 */
#define CPRAO_AON_CLKEN_GRCTL_REG    (*(volatile uint32_t *)(0x4000247C))
#define CPRAO_AON_CLKEN_GRCTL_ADDR   0x4000247C
#define CPRAO_AON_CLKEN_GRCTL_OFFSET 0x0000007C

__INLINE uint32_t cprao_aon_clken_grctl_get(void)
{
    return CPRAO_AON_CLKEN_GRCTL_REG;
}

__INLINE void cprao_aon_clken_grctl_set(uint32_t value)
{
    CPRAO_AON_CLKEN_GRCTL_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define BT_32K_CLK_AO_EN_BIT     0x00000020
#define BT_32K_CLK_AO_EN_POS     5
#define TIMER_AO_RSTN_BIT        0x00000010
#define TIMER_AO_RSTN_POS        4
#define TIMER1_AO_PCLK_EN_BIT    0x00000008
#define TIMER1_AO_PCLK_EN_POS    3
#define TIMER0_AO_PCLK_EN_BIT    0x00000004
#define TIMER0_AO_PCLK_EN_POS    2
#define RTC_CLK_EN_BIT           0x00000002
#define RTC_CLK_EN_POS           1
#define TIMER_AO_PCLK_EN_BIT     0x00000001
#define TIMER_AO_PCLK_EN_POS     0

#define BT_32K_CLK_AO_EN_RST     0x0
#define TIMER_AO_RSTN_RST        0x0
#define TIMER1_AO_PCLK_EN_RST    0x0
#define TIMER0_AO_PCLK_EN_RST    0x0
#define RTC_CLK_EN_RST           0x0
#define TIMER_AO_PCLK_EN_RST     0x0

__INLINE void cprao_aon_clken_grctl_pack(uint8_t bt32k_clk_ao_en, uint8_t timer_ao_rstn, uint8_t timer1_ao_pclk_en, uint8_t timer0_ao_pclk_en, uint8_t rtc_clk_en, uint8_t timer_ao_pclk_en)
{
    ASSERT_ERR(((bt32k_clk_ao_en << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((timer_ao_rstn << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((timer1_ao_pclk_en << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((timer0_ao_pclk_en << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((rtc_clk_en << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((timer_ao_pclk_en << 0) & ~0x00000001) == 0);
    CPRAO_AON_CLKEN_GRCTL_REG =  ((bt32k_clk_ao_en << 5) | (0x20 << 16)) | ((timer_ao_rstn << 4) | (0x10 << 16)) | ((timer1_ao_pclk_en << 3) | (0x8 << 16)) | ((timer0_ao_pclk_en << 2) | (0x4 << 16)) | ((rtc_clk_en << 1) | (0x2 << 16)) | ((timer_ao_pclk_en << 0) | (0x1 << 16));
}

__INLINE void cprao_aon_clken_grctl_unpack(uint8_t* bt32k_clk_ao_en, uint8_t* timer_ao_rstn, uint8_t* timer1_ao_pclk_en, uint8_t* timer0_ao_pclk_en, uint8_t* rtc_clk_en, uint8_t* timer_ao_pclk_en)
{
    uint32_t localVal = CPRAO_AON_CLKEN_GRCTL_REG;

    *bt32k_clk_ao_en = (localVal & 0x00000020) >> 5;
    *timer_ao_rstn = (localVal & 0x00000010) >> 4;
    *timer1_ao_pclk_en = (localVal & 0x00000008) >> 3;
    *timer0_ao_pclk_en = (localVal & 0x00000004) >> 2;
    *rtc_clk_en = (localVal & 0x00000002) >> 1;
    *timer_ao_pclk_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cprao_aon_clken_grctl__bt_32k_clk_ao_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_CLKEN_GRCTL_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void cprao_aon_clken_grctl__bt_32k_clk_ao_en__setf(uint8_t bt32k_clk_ao_en)
{
    ASSERT_ERR(((bt32k_clk_ao_en << 5) & ~0x00000020) == 0);
    CPRAO_AON_CLKEN_GRCTL_REG = (CPRAO_AON_CLKEN_GRCTL_REG & ~0x00000020) | ((bt32k_clk_ao_en << 5) | (0x20 << 16));
}

__INLINE uint8_t cprao_aon_clken_grctl__timer_ao_rstn__getf(void)
{
    uint32_t localVal = CPRAO_AON_CLKEN_GRCTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cprao_aon_clken_grctl__timer_ao_rstn__setf(uint8_t timer_ao_rstn)
{
    ASSERT_ERR(((timer_ao_rstn << 4) & ~0x00000010) == 0);
    CPRAO_AON_CLKEN_GRCTL_REG = (CPRAO_AON_CLKEN_GRCTL_REG & ~0x00000010) | ((timer_ao_rstn << 4) | (0x10 << 16));
}

__INLINE uint8_t cprao_aon_clken_grctl__timer1_ao_pclk_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_CLKEN_GRCTL_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cprao_aon_clken_grctl__timer1_ao_pclk_en__setf(uint8_t timer1_ao_pclk_en)
{
    ASSERT_ERR(((timer1_ao_pclk_en << 3) & ~0x00000008) == 0);
    CPRAO_AON_CLKEN_GRCTL_REG = (CPRAO_AON_CLKEN_GRCTL_REG & ~0x00000008) | ((timer1_ao_pclk_en << 3) | (0x8 << 16));
}

__INLINE uint8_t cprao_aon_clken_grctl__timer0_ao_pclk_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_CLKEN_GRCTL_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cprao_aon_clken_grctl__timer0_ao_pclk_en__setf(uint8_t timer0_ao_pclk_en)
{
    ASSERT_ERR(((timer0_ao_pclk_en << 2) & ~0x00000004) == 0);
    CPRAO_AON_CLKEN_GRCTL_REG = (CPRAO_AON_CLKEN_GRCTL_REG & ~0x00000004) | ((timer0_ao_pclk_en << 2) | (0x4 << 16));
}

__INLINE uint8_t cprao_aon_clken_grctl__rtc_clk_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_CLKEN_GRCTL_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cprao_aon_clken_grctl__rtc_clk_en__setf(uint8_t rtc_clk_en)
{
    ASSERT_ERR(((rtc_clk_en << 1) & ~0x00000002) == 0);
    CPRAO_AON_CLKEN_GRCTL_REG = (CPRAO_AON_CLKEN_GRCTL_REG & ~0x00000002) | ((rtc_clk_en << 1) | (0x2 << 16));
}

__INLINE uint8_t cprao_aon_clken_grctl__timer_ao_pclk_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_CLKEN_GRCTL_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cprao_aon_clken_grctl__timer_ao_pclk_en__setf(uint8_t timer_ao_pclk_en)
{
    ASSERT_ERR(((timer_ao_pclk_en << 0) & ~0x00000001) == 0);
    CPRAO_AON_CLKEN_GRCTL_REG = (CPRAO_AON_CLKEN_GRCTL_REG & ~0x00000001) | ((timer_ao_pclk_en << 0) | (0x1 << 16));
}

/**
 * @brief CPRAO_AON_CTL_CLK32K register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  09:08           OSC32K_SEL   0x0
 *  04:02            OSC32K_DS   0x0
 *     01       OSC32K_RESTART   0
 *     00   CLK32K_GLITCH_BYPASS   0
 * </pre>
 */
#define CPRAO_AON_CTL_CLK32K_REG    (*(volatile uint32_t *)(0x4000254C))
#define CPRAO_AON_CTL_CLK32K_ADDR   0x4000254C
#define CPRAO_AON_CTL_CLK32K_OFFSET 0x0000014C

__INLINE uint32_t cprao_aon_ctl_clk32k_get(void)
{
    return CPRAO_AON_CTL_CLK32K_REG;
}

__INLINE void cprao_aon_ctl_clk32k_set(uint32_t value)
{
    CPRAO_AON_CTL_CLK32K_REG = value;
}

// field definitions
#define OSC32K_SEL_MASK             0x00000300
#define OSC32K_SEL_LSB              8
#define OSC32K_SEL_WIDTH            0x00000002
#define OSC32K_DS_MASK              0x0000001C
#define OSC32K_DS_LSB               2
#define OSC32K_DS_WIDTH             0x00000003
#define OSC32K_RESTART_BIT          0x00000002
#define OSC32K_RESTART_POS          1
#define CLK32K_GLITCH_BYPASS_BIT    0x00000001
#define CLK32K_GLITCH_BYPASS_POS    0

#define OSC32K_SEL_RST              0x0
#define OSC32K_DS_RST               0x0
#define OSC32K_RESTART_RST          0x0
#define CLK32K_GLITCH_BYPASS_RST    0x0

__INLINE void cprao_aon_ctl_clk32k_pack(uint8_t osc32k_sel, uint8_t osc32k_ds, uint8_t osc32k_restart, uint8_t clk32k_glitch_bypass)
{
    ASSERT_ERR(((osc32k_sel << 8) & ~0x00000300) == 0);
    ASSERT_ERR(((osc32k_ds << 2) & ~0x0000001C) == 0);
    ASSERT_ERR(((osc32k_restart << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((clk32k_glitch_bypass << 0) & ~0x00000001) == 0);
    CPRAO_AON_CTL_CLK32K_REG =  (osc32k_sel << 8) | (osc32k_ds << 2) | (osc32k_restart << 1) | (clk32k_glitch_bypass << 0);
}

__INLINE void cprao_aon_ctl_clk32k_unpack(uint8_t* osc32k_sel, uint8_t* osc32k_ds, uint8_t* osc32k_restart, uint8_t* clk32k_glitch_bypass)
{
    uint32_t localVal = CPRAO_AON_CTL_CLK32K_REG;

    *osc32k_sel = (localVal & 0x00000300) >> 8;
    *osc32k_ds = (localVal & 0x0000001C) >> 2;
    *osc32k_restart = (localVal & 0x00000002) >> 1;
    *clk32k_glitch_bypass = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cprao_aon_ctl_clk32k__osc32k_sel__getf(void)
{
    uint32_t localVal = CPRAO_AON_CTL_CLK32K_REG;
    return ((localVal & 0x00000300) >> 8);
}

__INLINE void cprao_aon_ctl_clk32k__osc32k_sel__setf(uint8_t osc32k_sel)
{
    ASSERT_ERR(((osc32k_sel << 8) & ~0x00000300) == 0);
    CPRAO_AON_CTL_CLK32K_REG = (CPRAO_AON_CTL_CLK32K_REG & ~0x00000300) | (osc32k_sel << 8);
}

__INLINE uint8_t cprao_aon_ctl_clk32k__osc32k_ds__getf(void)
{
    uint32_t localVal = CPRAO_AON_CTL_CLK32K_REG;
    return ((localVal & 0x0000001C) >> 2);
}

__INLINE void cprao_aon_ctl_clk32k__osc32k_ds__setf(uint8_t osc32k_ds)
{
    ASSERT_ERR(((osc32k_ds << 2) & ~0x0000001C) == 0);
    CPRAO_AON_CTL_CLK32K_REG = (CPRAO_AON_CTL_CLK32K_REG & ~0x0000001C) | (osc32k_ds << 2);
}

__INLINE uint8_t cprao_aon_ctl_clk32k__osc32k_restart__getf(void)
{
    uint32_t localVal = CPRAO_AON_CTL_CLK32K_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cprao_aon_ctl_clk32k__osc32k_restart__setf(uint8_t osc32k_restart)
{
    ASSERT_ERR(((osc32k_restart << 1) & ~0x00000002) == 0);
    CPRAO_AON_CTL_CLK32K_REG = (CPRAO_AON_CTL_CLK32K_REG & ~0x00000002) | (osc32k_restart << 1);
}

__INLINE uint8_t cprao_aon_ctl_clk32k__clk32k_glitch_bypass__getf(void)
{
    uint32_t localVal = CPRAO_AON_CTL_CLK32K_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cprao_aon_ctl_clk32k__clk32k_glitch_bypass__setf(uint8_t clk32k_glitch_bypass)
{
    ASSERT_ERR(((clk32k_glitch_bypass << 0) & ~0x00000001) == 0);
    CPRAO_AON_CTL_CLK32K_REG = (CPRAO_AON_CTL_CLK32K_REG & ~0x00000001) | (clk32k_glitch_bypass << 0);
}

/**
 * @brief CPRAO_AON_REG0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00              AO_REG0   0x0
 * </pre>
 */
#define CPRAO_AON_REG0_REG    (*(volatile uint32_t *)(0x40002554))
#define CPRAO_AON_REG0_ADDR   0x40002554
#define CPRAO_AON_REG0_OFFSET 0x00000154

__INLINE uint32_t cprao_aon_reg0_get(void)
{
    return CPRAO_AON_REG0_REG;
}

__INLINE void cprao_aon_reg0_set(uint32_t value)
{
    CPRAO_AON_REG0_REG = value;
}

// field definitions
#define AO_REG0_MASK   0xFFFFFFFF
#define AO_REG0_LSB    0
#define AO_REG0_WIDTH  0x00000020

#define AO_REG0_RST    0x0

__INLINE uint32_t cprao_aon_reg0__ao_reg0__getf(void)
{
    uint32_t localVal = CPRAO_AON_REG0_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void cprao_aon_reg0__ao_reg0__setf(uint32_t ao_reg0)
{
    ASSERT_ERR(((ao_reg0 << 0) & ~0xFFFFFFFF) == 0);
    CPRAO_AON_REG0_REG = ao_reg0 << 0;
}

/**
 * @brief CPRAO_AON_REG1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:28         DA_BG_RF_RCT   0x0
 *     27       RETMEM1_ISO_EN   0
 *     26       RETMEM0_ISO_EN   0
 *     25   BB_CORELDO_DCDC_SW_MUX   0
 *     24   BB_CORELDO_DCDC_SW_SOFTSEL   0
 *     23   BB_CORELDO_DCDC_SW_SOFT   0
 *     22      RAM_RETATION_EN   0
 *     19   timer_ao_sleep_clksw   0
 * </pre>
 */
#define CPRAO_AON_REG1_REG    (*(volatile uint32_t *)(0x40002558))
#define CPRAO_AON_REG1_ADDR   0x40002558
#define CPRAO_AON_REG1_OFFSET 0x00000158

__INLINE uint32_t cprao_aon_reg1_get(void)
{
    return CPRAO_AON_REG1_REG;
}

__INLINE void cprao_aon_reg1_set(uint32_t value)
{
    CPRAO_AON_REG1_REG = value;
}

// field definitions
#define DA_BG_RF_RCT_MASK                 0xF0000000
#define DA_BG_RF_RCT_LSB                  28
#define DA_BG_RF_RCT_WIDTH                0x00000004
#define RETMEM1_ISO_EN_BIT                0x08000000
#define RETMEM1_ISO_EN_POS                27
#define RETMEM0_ISO_EN_BIT                0x04000000
#define RETMEM0_ISO_EN_POS                26
#define BB_CORELDO_DCDC_SW_MUX_BIT        0x02000000
#define BB_CORELDO_DCDC_SW_MUX_POS        25
#define BB_CORELDO_DCDC_SW_SOFTSEL_BIT    0x01000000
#define BB_CORELDO_DCDC_SW_SOFTSEL_POS    24
#define BB_CORELDO_DCDC_SW_SOFT_BIT       0x00800000
#define BB_CORELDO_DCDC_SW_SOFT_POS       23
#define RAM_RETATION_EN_BIT               0x00400000
#define RAM_RETATION_EN_POS               22
#define TIMER_AO_SLEEP_CLKSW_BIT          0x00080000
#define TIMER_AO_SLEEP_CLKSW_POS          19

#define DA_BG_RF_RCT_RST                  0x0
#define RETMEM1_ISO_EN_RST                0x0
#define RETMEM0_ISO_EN_RST                0x0
#define BB_CORELDO_DCDC_SW_MUX_RST        0x0
#define BB_CORELDO_DCDC_SW_SOFTSEL_RST    0x0
#define BB_CORELDO_DCDC_SW_SOFT_RST       0x0
#define RAM_RETATION_EN_RST               0x0
#define TIMER_AO_SLEEP_CLKSW_RST          0x0

__INLINE void cprao_aon_reg1_pack(uint8_t da_bg_rf_rct, uint8_t retmem1_iso_en, uint8_t retmem0_iso_en, uint8_t bb_coreldo_dcdc_sw_mux, uint8_t bb_coreldo_dcdc_sw_softsel, uint8_t bb_coreldo_dcdc_sw_soft, uint8_t ram_retation_en, uint8_t timer_ao_sleep_clksw)
{
    ASSERT_ERR(((da_bg_rf_rct << 28) & ~0xF0000000) == 0);
    ASSERT_ERR(((retmem1_iso_en << 27) & ~0x08000000) == 0);
    ASSERT_ERR(((retmem0_iso_en << 26) & ~0x04000000) == 0);
    ASSERT_ERR(((bb_coreldo_dcdc_sw_mux << 25) & ~0x02000000) == 0);
    ASSERT_ERR(((bb_coreldo_dcdc_sw_softsel << 24) & ~0x01000000) == 0);
    ASSERT_ERR(((bb_coreldo_dcdc_sw_soft << 23) & ~0x00800000) == 0);
    ASSERT_ERR(((ram_retation_en << 22) & ~0x00400000) == 0);
    ASSERT_ERR(((timer_ao_sleep_clksw << 19) & ~0x00080000) == 0);
    CPRAO_AON_REG1_REG =  (da_bg_rf_rct << 28) | (retmem1_iso_en << 27) | (retmem0_iso_en << 26) | (bb_coreldo_dcdc_sw_mux << 25) | (bb_coreldo_dcdc_sw_softsel << 24) | (bb_coreldo_dcdc_sw_soft << 23) | (ram_retation_en << 22) | (timer_ao_sleep_clksw << 19);
}

__INLINE void cprao_aon_reg1_unpack(uint8_t* da_bg_rf_rct, uint8_t* retmem1_iso_en, uint8_t* retmem0_iso_en, uint8_t* bb_coreldo_dcdc_sw_mux, uint8_t* bb_coreldo_dcdc_sw_softsel, uint8_t* bb_coreldo_dcdc_sw_soft, uint8_t* ram_retation_en, uint8_t* timer_ao_sleep_clksw)
{
    uint32_t localVal = CPRAO_AON_REG1_REG;

    *da_bg_rf_rct = (localVal & 0xF0000000) >> 28;
    *retmem1_iso_en = (localVal & 0x08000000) >> 27;
    *retmem0_iso_en = (localVal & 0x04000000) >> 26;
    *bb_coreldo_dcdc_sw_mux = (localVal & 0x02000000) >> 25;
    *bb_coreldo_dcdc_sw_softsel = (localVal & 0x01000000) >> 24;
    *bb_coreldo_dcdc_sw_soft = (localVal & 0x00800000) >> 23;
    *ram_retation_en = (localVal & 0x00400000) >> 22;
    *timer_ao_sleep_clksw = (localVal & 0x00080000) >> 19;
}

__INLINE uint8_t cprao_aon_reg1__da_bg_rf_rct__getf(void)
{
    uint32_t localVal = CPRAO_AON_REG1_REG;
    return ((localVal & 0xF0000000) >> 28);
}

__INLINE void cprao_aon_reg1__da_bg_rf_rct__setf(uint8_t da_bg_rf_rct)
{
    ASSERT_ERR(((da_bg_rf_rct << 28) & ~0xF0000000) == 0);
    CPRAO_AON_REG1_REG = (CPRAO_AON_REG1_REG & ~0xF0000000) | (da_bg_rf_rct << 28);
}

__INLINE uint8_t cprao_aon_reg1__retmem1_iso_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_REG1_REG;
    return ((localVal & 0x08000000) >> 27);
}

__INLINE void cprao_aon_reg1__retmem1_iso_en__setf(uint8_t retmem1_iso_en)
{
    ASSERT_ERR(((retmem1_iso_en << 27) & ~0x08000000) == 0);
    CPRAO_AON_REG1_REG = (CPRAO_AON_REG1_REG & ~0x08000000) | (retmem1_iso_en << 27);
}

__INLINE uint8_t cprao_aon_reg1__retmem0_iso_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_REG1_REG;
    return ((localVal & 0x04000000) >> 26);
}

__INLINE void cprao_aon_reg1__retmem0_iso_en__setf(uint8_t retmem0_iso_en)
{
    ASSERT_ERR(((retmem0_iso_en << 26) & ~0x04000000) == 0);
    CPRAO_AON_REG1_REG = (CPRAO_AON_REG1_REG & ~0x04000000) | (retmem0_iso_en << 26);
}

__INLINE uint8_t cprao_aon_reg1__bb_coreldo_dcdc_sw_mux__getf(void)
{
    uint32_t localVal = CPRAO_AON_REG1_REG;
    return ((localVal & 0x02000000) >> 25);
}

__INLINE void cprao_aon_reg1__bb_coreldo_dcdc_sw_mux__setf(uint8_t bb_coreldo_dcdc_sw_mux)
{
    ASSERT_ERR(((bb_coreldo_dcdc_sw_mux << 25) & ~0x02000000) == 0);
    CPRAO_AON_REG1_REG = (CPRAO_AON_REG1_REG & ~0x02000000) | (bb_coreldo_dcdc_sw_mux << 25);
}

__INLINE uint8_t cprao_aon_reg1__bb_coreldo_dcdc_sw_softsel__getf(void)
{
    uint32_t localVal = CPRAO_AON_REG1_REG;
    return ((localVal & 0x01000000) >> 24);
}

__INLINE void cprao_aon_reg1__bb_coreldo_dcdc_sw_softsel__setf(uint8_t bb_coreldo_dcdc_sw_softsel)
{
    ASSERT_ERR(((bb_coreldo_dcdc_sw_softsel << 24) & ~0x01000000) == 0);
    CPRAO_AON_REG1_REG = (CPRAO_AON_REG1_REG & ~0x01000000) | (bb_coreldo_dcdc_sw_softsel << 24);
}

__INLINE uint8_t cprao_aon_reg1__bb_coreldo_dcdc_sw_soft__getf(void)
{
    uint32_t localVal = CPRAO_AON_REG1_REG;
    return ((localVal & 0x00800000) >> 23);
}

__INLINE void cprao_aon_reg1__bb_coreldo_dcdc_sw_soft__setf(uint8_t bb_coreldo_dcdc_sw_soft)
{
    ASSERT_ERR(((bb_coreldo_dcdc_sw_soft << 23) & ~0x00800000) == 0);
    CPRAO_AON_REG1_REG = (CPRAO_AON_REG1_REG & ~0x00800000) | (bb_coreldo_dcdc_sw_soft << 23);
}

__INLINE uint8_t cprao_aon_reg1__ram_retation_en__getf(void)
{
    uint32_t localVal = CPRAO_AON_REG1_REG;
    return ((localVal & 0x00400000) >> 22);
}

__INLINE void cprao_aon_reg1__ram_retation_en__setf(uint8_t ram_retation_en)
{
    ASSERT_ERR(((ram_retation_en << 22) & ~0x00400000) == 0);
    CPRAO_AON_REG1_REG = (CPRAO_AON_REG1_REG & ~0x00400000) | (ram_retation_en << 22);
}

__INLINE uint8_t cprao_aon_reg1__timer_ao_sleep_clksw__getf(void)
{
    uint32_t localVal = CPRAO_AON_REG1_REG;
    return ((localVal & 0x00080000) >> 19);
}

__INLINE void cprao_aon_reg1__timer_ao_sleep_clksw__setf(uint8_t timer_ao_sleep_clksw)
{
    ASSERT_ERR(((timer_ao_sleep_clksw << 19) & ~0x00080000) == 0);
    CPRAO_AON_REG1_REG = (CPRAO_AON_REG1_REG & ~0x00080000) | (timer_ao_sleep_clksw << 19);
}

/**
 * @brief CPRAO_AON_CTRL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00          RTC_RSTN_AO   0
 * </pre>
 */
#define CPRAO_AON_CTRL_REG    (*(volatile uint32_t *)(0x4000255C))
#define CPRAO_AON_CTRL_ADDR   0x4000255C
#define CPRAO_AON_CTRL_OFFSET 0x0000015C

__INLINE uint32_t cprao_aon_ctrl_get(void)
{
    return CPRAO_AON_CTRL_REG;
}

__INLINE void cprao_aon_ctrl_set(uint32_t value)
{
    CPRAO_AON_CTRL_REG = value;
}

// field definitions
#define RTC_RSTN_AO_BIT    0x00000001
#define RTC_RSTN_AO_POS    0

#define RTC_RSTN_AO_RST    0x0

__INLINE uint8_t cprao_aon_ctrl__rtc_rstn_ao__getf(void)
{
    uint32_t localVal = CPRAO_AON_CTRL_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void cprao_aon_ctrl__rtc_rstn_ao__setf(uint8_t rtc_rstn_ao)
{
    ASSERT_ERR(((rtc_rstn_ao << 0) & ~0x00000001) == 0);
    CPRAO_AON_CTRL_REG = rtc_rstn_ao << 0;
}

/**
 * @brief CPRAO_AON_REG2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00              AO_REG2   0x0
 * </pre>
 */
#define CPRAO_AON_REG2_REG    (*(volatile uint32_t *)(0x40002560))
#define CPRAO_AON_REG2_ADDR   0x40002560
#define CPRAO_AON_REG2_OFFSET 0x00000160

__INLINE uint32_t cprao_aon_reg2_get(void)
{
    return CPRAO_AON_REG2_REG;
}

__INLINE void cprao_aon_reg2_set(uint32_t value)
{
    CPRAO_AON_REG2_REG = value;
}

// field definitions
#define AO_REG2_MASK   0xFFFFFFFF
#define AO_REG2_LSB    0
#define AO_REG2_WIDTH  0x00000020

#define AO_REG2_RST    0x0

__INLINE uint32_t cprao_aon_reg2__ao_reg2__getf(void)
{
    uint32_t localVal = CPRAO_AON_REG2_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void cprao_aon_reg2__ao_reg2__setf(uint32_t ao_reg2)
{
    ASSERT_ERR(((ao_reg2 << 0) & ~0xFFFFFFFF) == 0);
    CPRAO_AON_REG2_REG = ao_reg2 << 0;
}

/**
 * @brief CPRAO_AON_REG3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00              AO_REG3   0x0
 * </pre>
 */
#define CPRAO_AON_REG3_REG    (*(volatile uint32_t *)(0x4000256C))
#define CPRAO_AON_REG3_ADDR   0x4000256C
#define CPRAO_AON_REG3_OFFSET 0x0000016C

__INLINE uint32_t cprao_aon_reg3_get(void)
{
    return CPRAO_AON_REG3_REG;
}

__INLINE void cprao_aon_reg3_set(uint32_t value)
{
    CPRAO_AON_REG3_REG = value;
}

// field definitions
#define AO_REG3_MASK   0xFFFFFFFF
#define AO_REG3_LSB    0
#define AO_REG3_WIDTH  0x00000020

#define AO_REG3_RST    0x0

__INLINE uint32_t cprao_aon_reg3__ao_reg3__getf(void)
{
    uint32_t localVal = CPRAO_AON_REG3_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void cprao_aon_reg3__ao_reg3__setf(uint32_t ao_reg3)
{
    ASSERT_ERR(((ao_reg3 << 0) & ~0xFFFFFFFF) == 0);
    CPRAO_AON_REG3_REG = ao_reg3 << 0;
}

/**
 * @brief CPRAO_AON_BOR_CTR_REG0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     07         bor_out_sync   0
 *     06              bor_out   0
 *     05        bor_rstn_mask   0
 *     04        bor_intr_mask   0
 *     03               en_bor   0
 *  02:00             bor_ctrl   0x0
 * </pre>
 */
#define CPRAO_AON_BOR_CTR_REG0_REG    (*(volatile uint32_t *)(0x40002570))
#define CPRAO_AON_BOR_CTR_REG0_ADDR   0x40002570
#define CPRAO_AON_BOR_CTR_REG0_OFFSET 0x00000170

__INLINE uint32_t cprao_aon_bor_ctr_reg0_get(void)
{
    return CPRAO_AON_BOR_CTR_REG0_REG;
}

__INLINE void cprao_aon_bor_ctr_reg0_set(uint32_t value)
{
    CPRAO_AON_BOR_CTR_REG0_REG = value;
}

// field definitions
#define BOR_OUT_SYNC_BIT     0x00000080
#define BOR_OUT_SYNC_POS     7
#define BOR_OUT_BIT          0x00000040
#define BOR_OUT_POS          6
#define BOR_RSTN_MASK_BIT    0x00000020
#define BOR_RSTN_MASK_POS    5
#define BOR_INTR_MASK_BIT    0x00000010
#define BOR_INTR_MASK_POS    4
#define EN_BOR_BIT           0x00000008
#define EN_BOR_POS           3
#define BOR_CTRL_MASK        0x00000007
#define BOR_CTRL_LSB         0
#define BOR_CTRL_WIDTH       0x00000003

#define BOR_OUT_SYNC_RST     0x0
#define BOR_OUT_RST          0x0
#define BOR_RSTN_MASK_RST    0x0
#define BOR_INTR_MASK_RST    0x0
#define EN_BOR_RST           0x0
#define BOR_CTRL_RST         0x0

__INLINE void cprao_aon_bor_ctr_reg0_pack(uint8_t bor_rstn_mask, uint8_t bor_intr_mask, uint8_t en_bor, uint8_t bor_ctrl)
{
    ASSERT_ERR(((bor_rstn_mask << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((bor_intr_mask << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((en_bor << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((bor_ctrl << 0) & ~0x00000007) == 0);
    CPRAO_AON_BOR_CTR_REG0_REG =  (bor_rstn_mask << 5) | (bor_intr_mask << 4) | (en_bor << 3) | (bor_ctrl << 0);
}

__INLINE void cprao_aon_bor_ctr_reg0_unpack(uint8_t* bor_out_sync, uint8_t* bor_out, uint8_t* bor_rstn_mask, uint8_t* bor_intr_mask, uint8_t* en_bor, uint8_t* bor_ctrl)
{
    uint32_t localVal = CPRAO_AON_BOR_CTR_REG0_REG;

    *bor_out_sync = (localVal & 0x00000080) >> 7;
    *bor_out = (localVal & 0x00000040) >> 6;
    *bor_rstn_mask = (localVal & 0x00000020) >> 5;
    *bor_intr_mask = (localVal & 0x00000010) >> 4;
    *en_bor = (localVal & 0x00000008) >> 3;
    *bor_ctrl = (localVal & 0x00000007) >> 0;
}

__INLINE uint8_t cprao_aon_bor_ctr_reg0__bor_out_sync__getf(void)
{
    uint32_t localVal = CPRAO_AON_BOR_CTR_REG0_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE uint8_t cprao_aon_bor_ctr_reg0__bor_out__getf(void)
{
    uint32_t localVal = CPRAO_AON_BOR_CTR_REG0_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE uint8_t cprao_aon_bor_ctr_reg0__bor_rstn_mask__getf(void)
{
    uint32_t localVal = CPRAO_AON_BOR_CTR_REG0_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void cprao_aon_bor_ctr_reg0__bor_rstn_mask__setf(uint8_t bor_rstn_mask)
{
    ASSERT_ERR(((bor_rstn_mask << 5) & ~0x00000020) == 0);
    CPRAO_AON_BOR_CTR_REG0_REG = (CPRAO_AON_BOR_CTR_REG0_REG & ~0x00000020) | (bor_rstn_mask << 5);
}

__INLINE uint8_t cprao_aon_bor_ctr_reg0__bor_intr_mask__getf(void)
{
    uint32_t localVal = CPRAO_AON_BOR_CTR_REG0_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cprao_aon_bor_ctr_reg0__bor_intr_mask__setf(uint8_t bor_intr_mask)
{
    ASSERT_ERR(((bor_intr_mask << 4) & ~0x00000010) == 0);
    CPRAO_AON_BOR_CTR_REG0_REG = (CPRAO_AON_BOR_CTR_REG0_REG & ~0x00000010) | (bor_intr_mask << 4);
}

__INLINE uint8_t cprao_aon_bor_ctr_reg0__en_bor__getf(void)
{
    uint32_t localVal = CPRAO_AON_BOR_CTR_REG0_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cprao_aon_bor_ctr_reg0__en_bor__setf(uint8_t en_bor)
{
    ASSERT_ERR(((en_bor << 3) & ~0x00000008) == 0);
    CPRAO_AON_BOR_CTR_REG0_REG = (CPRAO_AON_BOR_CTR_REG0_REG & ~0x00000008) | (en_bor << 3);
}

__INLINE uint8_t cprao_aon_bor_ctr_reg0__bor_ctrl__getf(void)
{
    uint32_t localVal = CPRAO_AON_BOR_CTR_REG0_REG;
    return ((localVal & 0x00000007) >> 0);
}

__INLINE void cprao_aon_bor_ctr_reg0__bor_ctrl__setf(uint8_t bor_ctrl)
{
    ASSERT_ERR(((bor_ctrl << 0) & ~0x00000007) == 0);
    CPRAO_AON_BOR_CTR_REG0_REG = (CPRAO_AON_BOR_CTR_REG0_REG & ~0x00000007) | (bor_ctrl << 0);
}

/**
 * @brief CPRAO_AON_REG4 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     02   bb_coreldo_normal_sw_mux   0
 *     01        bb_lpoldo_ibc   0
 *     00    bb_corevddldo_ibc   0
 * </pre>
 */
#define CPRAO_AON_REG4_REG    (*(volatile uint32_t *)(0x40002574))
#define CPRAO_AON_REG4_ADDR   0x40002574
#define CPRAO_AON_REG4_OFFSET 0x00000174

__INLINE uint32_t cprao_aon_reg4_get(void)
{
    return CPRAO_AON_REG4_REG;
}

__INLINE void cprao_aon_reg4_set(uint32_t value)
{
    CPRAO_AON_REG4_REG = value;
}

// field definitions
#define BB_CORELDO_NORMAL_SW_MUX_BIT    0x00000004
#define BB_CORELDO_NORMAL_SW_MUX_POS    2
#define BB_LPOLDO_IBC_BIT               0x00000002
#define BB_LPOLDO_IBC_POS               1
#define BB_COREVDDLDO_IBC_BIT           0x00000001
#define BB_COREVDDLDO_IBC_POS           0

#define BB_CORELDO_NORMAL_SW_MUX_RST    0x0
#define BB_LPOLDO_IBC_RST               0x0
#define BB_COREVDDLDO_IBC_RST           0x0

__INLINE void cprao_aon_reg4_pack(uint8_t bb_coreldo_normal_sw_mux, uint8_t bb_lpoldo_ibc, uint8_t bb_corevddldo_ibc)
{
    ASSERT_ERR(((bb_coreldo_normal_sw_mux << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((bb_lpoldo_ibc << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((bb_corevddldo_ibc << 0) & ~0x00000001) == 0);
    CPRAO_AON_REG4_REG =  (bb_coreldo_normal_sw_mux << 2) | (bb_lpoldo_ibc << 1) | (bb_corevddldo_ibc << 0);
}

__INLINE void cprao_aon_reg4_unpack(uint8_t* bb_coreldo_normal_sw_mux, uint8_t* bb_lpoldo_ibc, uint8_t* bb_corevddldo_ibc)
{
    uint32_t localVal = CPRAO_AON_REG4_REG;

    *bb_coreldo_normal_sw_mux = (localVal & 0x00000004) >> 2;
    *bb_lpoldo_ibc = (localVal & 0x00000002) >> 1;
    *bb_corevddldo_ibc = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cprao_aon_reg4__bb_coreldo_normal_sw_mux__getf(void)
{
    uint32_t localVal = CPRAO_AON_REG4_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cprao_aon_reg4__bb_coreldo_normal_sw_mux__setf(uint8_t bb_coreldo_normal_sw_mux)
{
    ASSERT_ERR(((bb_coreldo_normal_sw_mux << 2) & ~0x00000004) == 0);
    CPRAO_AON_REG4_REG = (CPRAO_AON_REG4_REG & ~0x00000004) | (bb_coreldo_normal_sw_mux << 2);
}

__INLINE uint8_t cprao_aon_reg4__bb_lpoldo_ibc__getf(void)
{
    uint32_t localVal = CPRAO_AON_REG4_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cprao_aon_reg4__bb_lpoldo_ibc__setf(uint8_t bb_lpoldo_ibc)
{
    ASSERT_ERR(((bb_lpoldo_ibc << 1) & ~0x00000002) == 0);
    CPRAO_AON_REG4_REG = (CPRAO_AON_REG4_REG & ~0x00000002) | (bb_lpoldo_ibc << 1);
}

__INLINE uint8_t cprao_aon_reg4__bb_corevddldo_ibc__getf(void)
{
    uint32_t localVal = CPRAO_AON_REG4_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cprao_aon_reg4__bb_corevddldo_ibc__setf(uint8_t bb_corevddldo_ibc)
{
    ASSERT_ERR(((bb_corevddldo_ibc << 0) & ~0x00000001) == 0);
    CPRAO_AON_REG4_REG = (CPRAO_AON_REG4_REG & ~0x00000001) | (bb_corevddldo_ibc << 0);
}


#endif // _xl_REG_CPRAO_H_

