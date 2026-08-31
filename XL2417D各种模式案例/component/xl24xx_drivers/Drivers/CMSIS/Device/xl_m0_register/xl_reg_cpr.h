#ifndef _xl_REG_CPR_H_
#define _xl_REG_CPR_H_

#include <stdint.h>
#include "xl_reg_offset.h"

#define xl_REG_CPR_BASE_ADDR 0x40000000

#define xl_REG_CPR_DECODING_MASK 0x000003FF

#define CPR_REG_SIZE 0x04

/**
 * @brief CPR_SLP_SRC_MASK register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     08             SLP_MASK   0
 *  07:00         SLP_SRC_MASK   0x0
 * </pre>
 */
#define CPR_SLP_SRC_MASK_REG    (*(volatile uint32_t *)(0x40000000))
#define CPR_SLP_SRC_MASK_ADDR   0x40000000
#define CPR_SLP_SRC_MASK_OFFSET 0x00000000

__INLINE uint32_t cpr_slp_src_mask_get(void)
{
    return CPR_SLP_SRC_MASK_REG;
}

__INLINE void cpr_slp_src_mask_set(uint32_t value)
{
    CPR_SLP_SRC_MASK_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define SLP_MASK_BIT        0x00000100
#define SLP_MASK_POS        8
#define SLP_SRC_MASK_MASK   0x000000FF
#define SLP_SRC_MASK_LSB    0
#define SLP_SRC_MASK_WIDTH  0x00000008

#define SLP_MASK_RST        0x0
#define SLP_SRC_MASK_RST    0x0

__INLINE void cpr_slp_src_mask_pack(uint8_t slp_mask, uint8_t slp_src_mask)
{
    ASSERT_ERR(((slp_mask << 8) & ~0x00000100) == 0);
    ASSERT_ERR(((slp_src_mask << 0) & ~0x000000FF) == 0);
    CPR_SLP_SRC_MASK_REG =  ((slp_mask << 8) | ((uint32_t)0x100 << 16)) | ((slp_src_mask << 0) | ((uint32_t)0xFF << 16));
}

__INLINE void cpr_slp_src_mask_unpack(uint8_t* slp_mask, uint8_t* slp_src_mask)
{
    uint32_t localVal = CPR_SLP_SRC_MASK_REG;

    *slp_mask = (localVal & 0x00000100) >> 8;
    *slp_src_mask = (localVal & 0x000000FF) >> 0;
}

__INLINE uint8_t cpr_slp_src_mask__slp_mask__getf(void)
{
    uint32_t localVal = CPR_SLP_SRC_MASK_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE void cpr_slp_src_mask__slp_mask__setf(uint8_t slp_mask)
{
    ASSERT_ERR(((slp_mask << 8) & ~0x00000100) == 0);
    CPR_SLP_SRC_MASK_REG = (CPR_SLP_SRC_MASK_REG & ~0x00000100) | ((slp_mask << 8) | ((uint32_t)0x100 << 16));
}

__INLINE uint8_t cpr_slp_src_mask__slp_src_mask__getf(void)
{
    uint32_t localVal = CPR_SLP_SRC_MASK_REG;
    return ((localVal & 0x000000FF) >> 0);
}

__INLINE void cpr_slp_src_mask__slp_src_mask__setf(uint8_t slp_src_mask)
{
    ASSERT_ERR(((slp_src_mask << 0) & ~0x000000FF) == 0);
    CPR_SLP_SRC_MASK_REG = (CPR_SLP_SRC_MASK_REG & ~0x000000FF) | ((slp_src_mask << 0) | ((uint32_t)0xFF << 16));
}

/**
 * @brief CPR_SLP_CNT_LIMIT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  14:12   SYS_INTR_MASK_CYCLE   0x0
 *  11:00       SLP_CONFIG_NUM   0x0
 * </pre>
 */
#define CPR_SLP_CNT_LIMIT_REG    (*(volatile uint32_t *)(0x40000010))
#define CPR_SLP_CNT_LIMIT_ADDR   0x40000010
#define CPR_SLP_CNT_LIMIT_OFFSET 0x00000010

__INLINE uint32_t cpr_slp_cnt_limit_get(void)
{
    return CPR_SLP_CNT_LIMIT_REG;
}

__INLINE void cpr_slp_cnt_limit_set(uint32_t value)
{
    CPR_SLP_CNT_LIMIT_REG = value;
}

// field definitions
#define SYS_INTR_MASK_CYCLE_MASK   0x00007000
#define SYS_INTR_MASK_CYCLE_LSB    12
#define SYS_INTR_MASK_CYCLE_WIDTH  0x00000003
#define SLP_CONFIG_NUM_MASK        0x00000FFF
#define SLP_CONFIG_NUM_LSB         0
#define SLP_CONFIG_NUM_WIDTH       0x0000000C

#define SYS_INTR_MASK_CYCLE_RST    0x0
#define SLP_CONFIG_NUM_RST         0x0

__INLINE void cpr_slp_cnt_limit_pack(uint8_t sys_intr_mask_cycle, uint16_t slp_config_num)
{
    ASSERT_ERR(((sys_intr_mask_cycle << 12) & ~0x00007000) == 0);
    ASSERT_ERR(((slp_config_num << 0) & ~0x00000FFF) == 0);
    CPR_SLP_CNT_LIMIT_REG =  (sys_intr_mask_cycle << 12) | (slp_config_num << 0);
}

__INLINE void cpr_slp_cnt_limit_unpack(uint8_t* sys_intr_mask_cycle, uint16_t* slp_config_num)
{
    uint32_t localVal = CPR_SLP_CNT_LIMIT_REG;

    *sys_intr_mask_cycle = (localVal & 0x00007000) >> 12;
    *slp_config_num = (localVal & 0x00000FFF) >> 0;
}

__INLINE uint8_t cpr_slp_cnt_limit__sys_intr_mask_cycle__getf(void)
{
    uint32_t localVal = CPR_SLP_CNT_LIMIT_REG;
    return ((localVal & 0x00007000) >> 12);
}

__INLINE void cpr_slp_cnt_limit__sys_intr_mask_cycle__setf(uint8_t sys_intr_mask_cycle)
{
    ASSERT_ERR(((sys_intr_mask_cycle << 12) & ~0x00007000) == 0);
    CPR_SLP_CNT_LIMIT_REG = (CPR_SLP_CNT_LIMIT_REG & ~0x00007000) | (sys_intr_mask_cycle << 12);
}

__INLINE uint16_t cpr_slp_cnt_limit__slp_config_num__getf(void)
{
    uint32_t localVal = CPR_SLP_CNT_LIMIT_REG;
    return ((localVal & 0x00000FFF) >> 0);
}

__INLINE void cpr_slp_cnt_limit__slp_config_num__setf(uint16_t slp_config_num)
{
    ASSERT_ERR(((slp_config_num << 0) & ~0x00000FFF) == 0);
    CPR_SLP_CNT_LIMIT_REG = (CPR_SLP_CNT_LIMIT_REG & ~0x00000FFF) | (slp_config_num << 0);
}

/**
 * @brief CPR_SLP_ST register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     01         SLP_ST_FINAL   0
 *     00               SLP_ST   0
 * </pre>
 */
#define CPR_SLP_ST_REG    (*(volatile uint32_t *)(0x40000014))
#define CPR_SLP_ST_ADDR   0x40000014
#define CPR_SLP_ST_OFFSET 0x00000014

__INLINE uint32_t cpr_slp_st_get(void)
{
    return CPR_SLP_ST_REG;
}

__INLINE void cpr_slp_st_set(uint32_t value)
{
    CPR_SLP_ST_REG = value;
}

// field definitions
#define SLP_ST_FINAL_BIT    0x00000002
#define SLP_ST_FINAL_POS    1
#define SLP_ST_BIT          0x00000001
#define SLP_ST_POS          0

#define SLP_ST_FINAL_RST    0x0
#define SLP_ST_RST          0x0

__INLINE void cpr_slp_st_pack(uint8_t slp_st_final, uint8_t slp_st)
{
    ASSERT_ERR(((slp_st_final << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((slp_st << 0) & ~0x00000001) == 0);
    CPR_SLP_ST_REG =  (slp_st_final << 1) | (slp_st << 0);
}

__INLINE void cpr_slp_st_unpack(uint8_t* slp_st_final, uint8_t* slp_st)
{
    uint32_t localVal = CPR_SLP_ST_REG;

    *slp_st_final = (localVal & 0x00000002) >> 1;
    *slp_st = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cpr_slp_st__slp_st_final__getf(void)
{
    uint32_t localVal = CPR_SLP_ST_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cpr_slp_st__slp_st_final__setf(uint8_t slp_st_final)
{
    ASSERT_ERR(((slp_st_final << 1) & ~0x00000002) == 0);
    CPR_SLP_ST_REG = (CPR_SLP_ST_REG & ~0x00000002) | (slp_st_final << 1);
}

__INLINE uint8_t cpr_slp_st__slp_st__getf(void)
{
    uint32_t localVal = CPR_SLP_ST_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_slp_st__slp_st__setf(uint8_t slp_st)
{
    ASSERT_ERR(((slp_st << 0) & ~0x00000001) == 0);
    CPR_SLP_ST_REG = (CPR_SLP_ST_REG & ~0x00000001) | (slp_st << 0);
}

/**
 * @brief CPR_SLP_FSM_STATE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  02:00               SYS_CS   0x0
 * </pre>
 */
#define CPR_SLP_FSM_STATE_REG    (*(volatile uint32_t *)(0x40000018))
#define CPR_SLP_FSM_STATE_ADDR   0x40000018
#define CPR_SLP_FSM_STATE_OFFSET 0x00000018

__INLINE uint32_t cpr_slp_fsm_state_get(void)
{
    return CPR_SLP_FSM_STATE_REG;
}

__INLINE void cpr_slp_fsm_state_set(uint32_t value)
{
    CPR_SLP_FSM_STATE_REG = value;
}

// field definitions
#define SYS_CS_MASK   0x00000007
#define SYS_CS_LSB    0
#define SYS_CS_WIDTH  0x00000003

#define SYS_CS_RST    0x0

__INLINE uint8_t cpr_slp_fsm_state__sys_cs__getf(void)
{
    uint32_t localVal = CPR_SLP_FSM_STATE_REG;
    ASSERT_ERR((localVal & ~0x00000007) == 0);
    return (localVal >> 0);
}

/**
 * @brief CPR_M0_FCLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  11:08          M0_FCLK_DIV   0x0
 *     04    M0_FCLK_DIRECT_SW   0
 *  03:00        M0_FCLK_DIV_P   0x0
 * </pre>
 */
#define CPR_M0_FCLK_CTL_REG    (*(volatile uint32_t *)(0x40000020))
#define CPR_M0_FCLK_CTL_ADDR   0x40000020
#define CPR_M0_FCLK_CTL_OFFSET 0x00000020

__INLINE uint32_t cpr_m0_fclk_ctl_get(void)
{
    return CPR_M0_FCLK_CTL_REG;
}

__INLINE void cpr_m0_fclk_ctl_set(uint32_t value)
{
    CPR_M0_FCLK_CTL_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define M0_FCLK_DIV_MASK         0x00000F00
#define M0_FCLK_DIV_LSB          8
#define M0_FCLK_DIV_WIDTH        0x00000004
#define M0_FCLK_DIRECT_SW_BIT    0x00000010
#define M0_FCLK_DIRECT_SW_POS    4
#define M0_FCLK_DIV_P_MASK       0x0000000F
#define M0_FCLK_DIV_P_LSB        0
#define M0_FCLK_DIV_P_WIDTH      0x00000004

#define M0_FCLK_DIV_RST          0x0
#define M0_FCLK_DIRECT_SW_RST    0x0
#define M0_FCLK_DIV_P_RST        0x0

__INLINE void cpr_m0_fclk_ctl_pack(uint8_t m0_fclk_direct_sw, uint8_t m0_fclk_div_p)
{
    ASSERT_ERR(((m0_fclk_direct_sw << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((m0_fclk_div_p << 0) & ~0x0000000F) == 0);
    CPR_M0_FCLK_CTL_REG =  ((m0_fclk_direct_sw << 4) | ((uint32_t)0x10 << 16)) | ((m0_fclk_div_p << 0) | ((uint32_t)0xF << 16));
}

__INLINE void cpr_m0_fclk_ctl_unpack(uint8_t* m0_fclk_div, uint8_t* m0_fclk_direct_sw, uint8_t* m0_fclk_div_p)
{
    uint32_t localVal = CPR_M0_FCLK_CTL_REG;

    *m0_fclk_div = (localVal & 0x00000F00) >> 8;
    *m0_fclk_direct_sw = (localVal & 0x00000010) >> 4;
    *m0_fclk_div_p = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cpr_m0_fclk_ctl__m0_fclk_div__getf(void)
{
    uint32_t localVal = CPR_M0_FCLK_CTL_REG;
    return ((localVal & 0x00000F00) >> 8);
}

__INLINE uint8_t cpr_m0_fclk_ctl__m0_fclk_direct_sw__getf(void)
{
    uint32_t localVal = CPR_M0_FCLK_CTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_m0_fclk_ctl__m0_fclk_direct_sw__setf(uint8_t m0_fclk_direct_sw)
{
    ASSERT_ERR(((m0_fclk_direct_sw << 4) & ~0x00000010) == 0);
    CPR_M0_FCLK_CTL_REG = (CPR_M0_FCLK_CTL_REG & ~0x00000010) | ((m0_fclk_direct_sw << 4) | ((uint32_t)0x10 << 16));
}

__INLINE uint8_t cpr_m0_fclk_ctl__m0_fclk_div_p__getf(void)
{
    uint32_t localVal = CPR_M0_FCLK_CTL_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cpr_m0_fclk_ctl__m0_fclk_div_p__setf(uint8_t m0_fclk_div_p)
{
    ASSERT_ERR(((m0_fclk_div_p << 0) & ~0x0000000F) == 0);
    CPR_M0_FCLK_CTL_REG = (CPR_M0_FCLK_CTL_REG & ~0x0000000F) | ((m0_fclk_div_p << 0) | ((uint32_t)0xF << 16));
}

/**
 * @brief CPR_CTL_PCLK_GRCTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04      CTL_PCLK_GR_UPD   0
 *  03:00          CTL_PCLK_GR   0x0
 * </pre>
 */
#define CPR_CTL_PCLK_GRCTL_REG    (*(volatile uint32_t *)(0x40000024))
#define CPR_CTL_PCLK_GRCTL_ADDR   0x40000024
#define CPR_CTL_PCLK_GRCTL_OFFSET 0x00000024

__INLINE uint32_t cpr_ctl_pclk_grctl_get(void)
{
    return CPR_CTL_PCLK_GRCTL_REG;
}

__INLINE void cpr_ctl_pclk_grctl_set(uint32_t value)
{
    CPR_CTL_PCLK_GRCTL_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define CTL_PCLK_GR_UPD_BIT    0x00000010
#define CTL_PCLK_GR_UPD_POS    4
#define CTL_PCLK_GR_MASK       0x0000000F
#define CTL_PCLK_GR_LSB        0
#define CTL_PCLK_GR_WIDTH      0x00000004

#define CTL_PCLK_GR_UPD_RST    0x0
#define CTL_PCLK_GR_RST        0x0

__INLINE void cpr_ctl_pclk_grctl_pack(uint8_t ctl_pclk_gr_upd, uint8_t ctl_pclk_gr)
{
    ASSERT_ERR(((ctl_pclk_gr_upd << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((ctl_pclk_gr << 0) & ~0x0000000F) == 0);
    CPR_CTL_PCLK_GRCTL_REG =  ((ctl_pclk_gr_upd << 4) | ((uint32_t)0x10 << 16)) | ((ctl_pclk_gr << 0) | ((uint32_t)0xF << 16));
}

__INLINE void cpr_ctl_pclk_grctl_unpack(uint8_t* ctl_pclk_gr_upd, uint8_t* ctl_pclk_gr)
{
    uint32_t localVal = CPR_CTL_PCLK_GRCTL_REG;

    *ctl_pclk_gr_upd = (localVal & 0x00000010) >> 4;
    *ctl_pclk_gr = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cpr_ctl_pclk_grctl__ctl_pclk_gr_upd__getf(void)
{
    uint32_t localVal = CPR_CTL_PCLK_GRCTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_ctl_pclk_grctl__ctl_pclk_gr_upd__setf(uint8_t ctl_pclk_gr_upd)
{
    ASSERT_ERR(((ctl_pclk_gr_upd << 4) & ~0x00000010) == 0);
    CPR_CTL_PCLK_GRCTL_REG = (CPR_CTL_PCLK_GRCTL_REG & ~0x00000010) | ((ctl_pclk_gr_upd << 4) | ((uint32_t)0x10 << 16));
}

__INLINE uint8_t cpr_ctl_pclk_grctl__ctl_pclk_gr__getf(void)
{
    uint32_t localVal = CPR_CTL_PCLK_GRCTL_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cpr_ctl_pclk_grctl__ctl_pclk_gr__setf(uint8_t ctl_pclk_gr)
{
    ASSERT_ERR(((ctl_pclk_gr << 0) & ~0x0000000F) == 0);
    CPR_CTL_PCLK_GRCTL_REG = (CPR_CTL_PCLK_GRCTL_REG & ~0x0000000F) | ((ctl_pclk_gr << 0) | ((uint32_t)0xF << 16));
}

/**
 * @brief CPR_SIM_CLK_GRCTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04       SIM_CLK_GR_UPD   0
 *  03:00           SIM_CLK_GR   0x0
 * </pre>
 */
#define CPR_SIM_CLK_GRCTL_REG    (*(volatile uint32_t *)(0x40000028))
#define CPR_SIM_CLK_GRCTL_ADDR   0x40000028
#define CPR_SIM_CLK_GRCTL_OFFSET 0x00000028

__INLINE uint32_t cpr_sim_clk_grctl_get(void)
{
    return CPR_SIM_CLK_GRCTL_REG;
}

__INLINE void cpr_sim_clk_grctl_set(uint32_t value)
{
    CPR_SIM_CLK_GRCTL_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define SIM_CLK_GR_UPD_BIT    0x00000010
#define SIM_CLK_GR_UPD_POS    4
#define SIM_CLK_GR_MASK       0x0000000F
#define SIM_CLK_GR_LSB        0
#define SIM_CLK_GR_WIDTH      0x00000004

#define SIM_CLK_GR_UPD_RST    0x0
#define SIM_CLK_GR_RST        0x0

__INLINE void cpr_sim_clk_grctl_pack(uint8_t sim_clk_gr_upd, uint8_t sim_clk_gr)
{
    ASSERT_ERR(((sim_clk_gr_upd << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((sim_clk_gr << 0) & ~0x0000000F) == 0);
    CPR_SIM_CLK_GRCTL_REG =  ((sim_clk_gr_upd << 4) | ((uint32_t)0x10 << 16)) | ((sim_clk_gr << 0) | ((uint32_t)0xF << 16));
}

__INLINE void cpr_sim_clk_grctl_unpack(uint8_t* sim_clk_gr_upd, uint8_t* sim_clk_gr)
{
    uint32_t localVal = CPR_SIM_CLK_GRCTL_REG;

    *sim_clk_gr_upd = (localVal & 0x00000010) >> 4;
    *sim_clk_gr = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cpr_sim_clk_grctl__sim_clk_gr_upd__getf(void)
{
    uint32_t localVal = CPR_SIM_CLK_GRCTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_sim_clk_grctl__sim_clk_gr_upd__setf(uint8_t sim_clk_gr_upd)
{
    ASSERT_ERR(((sim_clk_gr_upd << 4) & ~0x00000010) == 0);
    CPR_SIM_CLK_GRCTL_REG = (CPR_SIM_CLK_GRCTL_REG & ~0x00000010) | ((sim_clk_gr_upd << 4) | ((uint32_t)0x10 << 16));
}

__INLINE uint8_t cpr_sim_clk_grctl__sim_clk_gr__getf(void)
{
    uint32_t localVal = CPR_SIM_CLK_GRCTL_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cpr_sim_clk_grctl__sim_clk_gr__setf(uint8_t sim_clk_gr)
{
    ASSERT_ERR(((sim_clk_gr << 0) & ~0x0000000F) == 0);
    CPR_SIM_CLK_GRCTL_REG = (CPR_SIM_CLK_GRCTL_REG & ~0x0000000F) | ((sim_clk_gr << 0) | ((uint32_t)0xF << 16));
}

/**
 * @brief CPR_SIM_CLK_CTLL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:16          SIM_CLK_MUL   0x0
 *  15:00          SIM_CLK_DIV   0x0
 * </pre>
 */
#define CPR_SIM_CLK_CTLL_REG    (*(volatile uint32_t *)(0x4000002C))
#define CPR_SIM_CLK_CTLL_ADDR   0x4000002C
#define CPR_SIM_CLK_CTLL_OFFSET 0x0000002C

__INLINE uint32_t cpr_sim_clk_ctll_get(void)
{
    return CPR_SIM_CLK_CTLL_REG;
}

__INLINE void cpr_sim_clk_ctll_set(uint32_t value)
{
    CPR_SIM_CLK_CTLL_REG = value;
}

// field definitions
#define SIM_CLK_MUL_MASK   0xFFFF0000
#define SIM_CLK_MUL_LSB    16
#define SIM_CLK_MUL_WIDTH  0x00000010
#define SIM_CLK_DIV_MASK   0x0000FFFF
#define SIM_CLK_DIV_LSB    0
#define SIM_CLK_DIV_WIDTH  0x00000010

#define SIM_CLK_MUL_RST    0x0
#define SIM_CLK_DIV_RST    0x0

__INLINE void cpr_sim_clk_ctll_pack(uint16_t sim_clk_mul, uint16_t sim_clk_div)
{
    ASSERT_ERR(((sim_clk_mul << 16) & ~0xFFFF0000) == 0);
    ASSERT_ERR(((sim_clk_div << 0) & ~0x0000FFFF) == 0);
    CPR_SIM_CLK_CTLL_REG =  (sim_clk_mul << 16) | (sim_clk_div << 0);
}

__INLINE void cpr_sim_clk_ctll_unpack(uint16_t* sim_clk_mul, uint16_t* sim_clk_div)
{
    uint32_t localVal = CPR_SIM_CLK_CTLL_REG;

    *sim_clk_mul = (localVal & 0xFFFF0000) >> 16;
    *sim_clk_div = (localVal & 0x0000FFFF) >> 0;
}

__INLINE uint16_t cpr_sim_clk_ctll__sim_clk_mul__getf(void)
{
    uint32_t localVal = CPR_SIM_CLK_CTLL_REG;
    return ((localVal & 0xFFFF0000) >> 16);
}

__INLINE void cpr_sim_clk_ctll__sim_clk_mul__setf(uint16_t sim_clk_mul)
{
    ASSERT_ERR(((sim_clk_mul << 16) & ~0xFFFF0000) == 0);
    CPR_SIM_CLK_CTLL_REG = (CPR_SIM_CLK_CTLL_REG & ~0xFFFF0000) | (sim_clk_mul << 16);
}

__INLINE uint16_t cpr_sim_clk_ctll__sim_clk_div__getf(void)
{
    uint32_t localVal = CPR_SIM_CLK_CTLL_REG;
    return ((localVal & 0x0000FFFF) >> 0);
}

__INLINE void cpr_sim_clk_ctll__sim_clk_div__setf(uint16_t sim_clk_div)
{
    ASSERT_ERR(((sim_clk_div << 0) & ~0x0000FFFF) == 0);
    CPR_SIM_CLK_CTLL_REG = (CPR_SIM_CLK_CTLL_REG & ~0x0000FFFF) | (sim_clk_div << 0);
}

/**
 * @brief CPR_UART0_CLK_GRCTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04     UART0_CLK_GR_UPD   0
 *  03:00         UART0_CLK_GR   0x0
 * </pre>
 */
#define CPR_UART0_CLK_GRCTL_REG    (*(volatile uint32_t *)(0x40000030))
#define CPR_UART0_CLK_GRCTL_ADDR   0x40000030
#define CPR_UART0_CLK_GRCTL_OFFSET 0x00000030

__INLINE uint32_t cpr_uart0_clk_grctl_get(void)
{
    return CPR_UART0_CLK_GRCTL_REG;
}

__INLINE void cpr_uart0_clk_grctl_set(uint32_t value)
{
    CPR_UART0_CLK_GRCTL_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define UART0_CLK_GR_UPD_BIT    0x00000010
#define UART0_CLK_GR_UPD_POS    4
#define UART0_CLK_GR_MASK       0x0000000F
#define UART0_CLK_GR_LSB        0
#define UART0_CLK_GR_WIDTH      0x00000004

#define UART0_CLK_GR_UPD_RST    0x0
#define UART0_CLK_GR_RST        0x0

__INLINE void cpr_uart0_clk_grctl_pack(uint8_t uart0_clk_gr_upd, uint8_t uart0_clk_gr)
{
    ASSERT_ERR(((uart0_clk_gr_upd << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((uart0_clk_gr << 0) & ~0x0000000F) == 0);
    CPR_UART0_CLK_GRCTL_REG =  ((uart0_clk_gr_upd << 4) | ((uint32_t)0x10 << 16)) | ((uart0_clk_gr << 0) | ((uint32_t)0xF << 16));
}

__INLINE void cpr_uart0_clk_grctl_unpack(uint8_t* uart0_clk_gr_upd, uint8_t* uart0_clk_gr)
{
    uint32_t localVal = CPR_UART0_CLK_GRCTL_REG;

    *uart0_clk_gr_upd = (localVal & 0x00000010) >> 4;
    *uart0_clk_gr = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cpr_uart0_clk_grctl__uart0_clk_gr_upd__getf(void)
{
    uint32_t localVal = CPR_UART0_CLK_GRCTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_uart0_clk_grctl__uart0_clk_gr_upd__setf(uint8_t uart0_clk_gr_upd)
{
    ASSERT_ERR(((uart0_clk_gr_upd << 4) & ~0x00000010) == 0);
    CPR_UART0_CLK_GRCTL_REG = (CPR_UART0_CLK_GRCTL_REG & ~0x00000010) | ((uart0_clk_gr_upd << 4) | ((uint32_t)0x10 << 16));
}

__INLINE uint8_t cpr_uart0_clk_grctl__uart0_clk_gr__getf(void)
{
    uint32_t localVal = CPR_UART0_CLK_GRCTL_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cpr_uart0_clk_grctl__uart0_clk_gr__setf(uint8_t uart0_clk_gr)
{
    ASSERT_ERR(((uart0_clk_gr << 0) & ~0x0000000F) == 0);
    CPR_UART0_CLK_GRCTL_REG = (CPR_UART0_CLK_GRCTL_REG & ~0x0000000F) | ((uart0_clk_gr << 0) | ((uint32_t)0xF << 16));
}

/**
 * @brief CPR_UART0_CLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:16        UART0_CLK_MUL   0x0
 *  15:00        UART0_CLK_DIV   0x0
 * </pre>
 */
#define CPR_UART0_CLK_CTL_REG    (*(volatile uint32_t *)(0x40000034))
#define CPR_UART0_CLK_CTL_ADDR   0x40000034
#define CPR_UART0_CLK_CTL_OFFSET 0x00000034

__INLINE uint32_t cpr_uart0_clk_ctl_get(void)
{
    return CPR_UART0_CLK_CTL_REG;
}

__INLINE void cpr_uart0_clk_ctl_set(uint32_t value)
{
    CPR_UART0_CLK_CTL_REG = value;
}

// field definitions
#define UART0_CLK_MUL_MASK   0xFFFF0000
#define UART0_CLK_MUL_LSB    16
#define UART0_CLK_MUL_WIDTH  0x00000010
#define UART0_CLK_DIV_MASK   0x0000FFFF
#define UART0_CLK_DIV_LSB    0
#define UART0_CLK_DIV_WIDTH  0x00000010

#define UART0_CLK_MUL_RST    0x0
#define UART0_CLK_DIV_RST    0x0

__INLINE void cpr_uart0_clk_ctl_pack(uint16_t uart0_clk_mul, uint16_t uart0_clk_div)
{
    ASSERT_ERR(((uart0_clk_mul << 16) & ~0xFFFF0000) == 0);
    ASSERT_ERR(((uart0_clk_div << 0) & ~0x0000FFFF) == 0);
    CPR_UART0_CLK_CTL_REG =  (uart0_clk_mul << 16) | (uart0_clk_div << 0);
}

__INLINE void cpr_uart0_clk_ctl_unpack(uint16_t* uart0_clk_mul, uint16_t* uart0_clk_div)
{
    uint32_t localVal = CPR_UART0_CLK_CTL_REG;

    *uart0_clk_mul = (localVal & 0xFFFF0000) >> 16;
    *uart0_clk_div = (localVal & 0x0000FFFF) >> 0;
}

__INLINE uint16_t cpr_uart0_clk_ctl__uart0_clk_mul__getf(void)
{
    uint32_t localVal = CPR_UART0_CLK_CTL_REG;
    return ((localVal & 0xFFFF0000) >> 16);
}

__INLINE void cpr_uart0_clk_ctl__uart0_clk_mul__setf(uint16_t uart0_clk_mul)
{
    ASSERT_ERR(((uart0_clk_mul << 16) & ~0xFFFF0000) == 0);
    CPR_UART0_CLK_CTL_REG = (CPR_UART0_CLK_CTL_REG & ~0xFFFF0000) | (uart0_clk_mul << 16);
}

__INLINE uint16_t cpr_uart0_clk_ctl__uart0_clk_div__getf(void)
{
    uint32_t localVal = CPR_UART0_CLK_CTL_REG;
    return ((localVal & 0x0000FFFF) >> 0);
}

__INLINE void cpr_uart0_clk_ctl__uart0_clk_div__setf(uint16_t uart0_clk_div)
{
    ASSERT_ERR(((uart0_clk_div << 0) & ~0x0000FFFF) == 0);
    CPR_UART0_CLK_CTL_REG = (CPR_UART0_CLK_CTL_REG & ~0x0000FFFF) | (uart0_clk_div << 0);
}

/**
 * @brief CPR_UART1_CLK_GRCTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04     UART1_CLK_GR_UPD   0
 *  03:00         UART1_CLK_GR   0x0
 * </pre>
 */
#define CPR_UART1_CLK_GRCTL_REG    (*(volatile uint32_t *)(0x40000038))
#define CPR_UART1_CLK_GRCTL_ADDR   0x40000038
#define CPR_UART1_CLK_GRCTL_OFFSET 0x00000038

__INLINE uint32_t cpr_uart1_clk_grctl_get(void)
{
    return CPR_UART1_CLK_GRCTL_REG;
}

__INLINE void cpr_uart1_clk_grctl_set(uint32_t value)
{
    CPR_UART1_CLK_GRCTL_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define UART1_CLK_GR_UPD_BIT    0x00000010
#define UART1_CLK_GR_UPD_POS    4
#define UART1_CLK_GR_MASK       0x0000000F
#define UART1_CLK_GR_LSB        0
#define UART1_CLK_GR_WIDTH      0x00000004

#define UART1_CLK_GR_UPD_RST    0x0
#define UART1_CLK_GR_RST        0x0

__INLINE void cpr_uart1_clk_grctl_pack(uint8_t uart1_clk_gr_upd, uint8_t uart1_clk_gr)
{
    ASSERT_ERR(((uart1_clk_gr_upd << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((uart1_clk_gr << 0) & ~0x0000000F) == 0);
    CPR_UART1_CLK_GRCTL_REG =  ((uart1_clk_gr_upd << 4) | ((uint32_t)0x10 << 16)) | ((uart1_clk_gr << 0) | ((uint32_t)0xF << 16));
}

__INLINE void cpr_uart1_clk_grctl_unpack(uint8_t* uart1_clk_gr_upd, uint8_t* uart1_clk_gr)
{
    uint32_t localVal = CPR_UART1_CLK_GRCTL_REG;

    *uart1_clk_gr_upd = (localVal & 0x00000010) >> 4;
    *uart1_clk_gr = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cpr_uart1_clk_grctl__uart1_clk_gr_upd__getf(void)
{
    uint32_t localVal = CPR_UART1_CLK_GRCTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_uart1_clk_grctl__uart1_clk_gr_upd__setf(uint8_t uart1_clk_gr_upd)
{
    ASSERT_ERR(((uart1_clk_gr_upd << 4) & ~0x00000010) == 0);
    CPR_UART1_CLK_GRCTL_REG = (CPR_UART1_CLK_GRCTL_REG & ~0x00000010) | ((uart1_clk_gr_upd << 4) | ((uint32_t)0x10 << 16));
}

__INLINE uint8_t cpr_uart1_clk_grctl__uart1_clk_gr__getf(void)
{
    uint32_t localVal = CPR_UART1_CLK_GRCTL_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cpr_uart1_clk_grctl__uart1_clk_gr__setf(uint8_t uart1_clk_gr)
{
    ASSERT_ERR(((uart1_clk_gr << 0) & ~0x0000000F) == 0);
    CPR_UART1_CLK_GRCTL_REG = (CPR_UART1_CLK_GRCTL_REG & ~0x0000000F) | ((uart1_clk_gr << 0) | ((uint32_t)0xF << 16));
}

/**
 * @brief CPR_UART1_CLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:16        UART1_CLK_MUL   0x0
 *  15:00        UART1_CLK_DIV   0x0
 * </pre>
 */
#define CPR_UART1_CLK_CTL_REG    (*(volatile uint32_t *)(0x4000003C))
#define CPR_UART1_CLK_CTL_ADDR   0x4000003C
#define CPR_UART1_CLK_CTL_OFFSET 0x0000003C

__INLINE uint32_t cpr_uart1_clk_ctl_get(void)
{
    return CPR_UART1_CLK_CTL_REG;
}

__INLINE void cpr_uart1_clk_ctl_set(uint32_t value)
{
    CPR_UART1_CLK_CTL_REG = value;
}

// field definitions
#define UART1_CLK_MUL_MASK   0xFFFF0000
#define UART1_CLK_MUL_LSB    16
#define UART1_CLK_MUL_WIDTH  0x00000010
#define UART1_CLK_DIV_MASK   0x0000FFFF
#define UART1_CLK_DIV_LSB    0
#define UART1_CLK_DIV_WIDTH  0x00000010

#define UART1_CLK_MUL_RST    0x0
#define UART1_CLK_DIV_RST    0x0

__INLINE void cpr_uart1_clk_ctl_pack(uint16_t uart1_clk_mul, uint16_t uart1_clk_div)
{
    ASSERT_ERR(((uart1_clk_mul << 16) & ~0xFFFF0000) == 0);
    ASSERT_ERR(((uart1_clk_div << 0) & ~0x0000FFFF) == 0);
    CPR_UART1_CLK_CTL_REG =  (uart1_clk_mul << 16) | (uart1_clk_div << 0);
}

__INLINE void cpr_uart1_clk_ctl_unpack(uint16_t* uart1_clk_mul, uint16_t* uart1_clk_div)
{
    uint32_t localVal = CPR_UART1_CLK_CTL_REG;

    *uart1_clk_mul = (localVal & 0xFFFF0000) >> 16;
    *uart1_clk_div = (localVal & 0x0000FFFF) >> 0;
}

__INLINE uint16_t cpr_uart1_clk_ctl__uart1_clk_mul__getf(void)
{
    uint32_t localVal = CPR_UART1_CLK_CTL_REG;
    return ((localVal & 0xFFFF0000) >> 16);
}

__INLINE void cpr_uart1_clk_ctl__uart1_clk_mul__setf(uint16_t uart1_clk_mul)
{
    ASSERT_ERR(((uart1_clk_mul << 16) & ~0xFFFF0000) == 0);
    CPR_UART1_CLK_CTL_REG = (CPR_UART1_CLK_CTL_REG & ~0xFFFF0000) | (uart1_clk_mul << 16);
}

__INLINE uint16_t cpr_uart1_clk_ctl__uart1_clk_div__getf(void)
{
    uint32_t localVal = CPR_UART1_CLK_CTL_REG;
    return ((localVal & 0x0000FFFF) >> 0);
}

__INLINE void cpr_uart1_clk_ctl__uart1_clk_div__setf(uint16_t uart1_clk_div)
{
    ASSERT_ERR(((uart1_clk_div << 0) & ~0x0000FFFF) == 0);
    CPR_UART1_CLK_CTL_REG = (CPR_UART1_CLK_CTL_REG & ~0x0000FFFF) | (uart1_clk_div << 0);
}

/**
 * @brief CPR_BT_CLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04            BT_CLK_EN   0
 *  03:00           BT_CLK_DIV   0x0
 * </pre>
 */
#define CPR_BT_CLK_CTL_REG    (*(volatile uint32_t *)(0x40000040))
#define CPR_BT_CLK_CTL_ADDR   0x40000040
#define CPR_BT_CLK_CTL_OFFSET 0x00000040

__INLINE uint32_t cpr_bt_clk_ctl_get(void)
{
    return CPR_BT_CLK_CTL_REG;
}

__INLINE void cpr_bt_clk_ctl_set(uint32_t value)
{
    CPR_BT_CLK_CTL_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define BT_CLK_EN_BIT     0x00000010
#define BT_CLK_EN_POS     4
#define BT_CLK_DIV_MASK   0x0000000F
#define BT_CLK_DIV_LSB    0
#define BT_CLK_DIV_WIDTH  0x00000004

#define BT_CLK_EN_RST     0x0
#define BT_CLK_DIV_RST    0x0

__INLINE void cpr_bt_clk_ctl_pack(uint8_t bt_clk_en, uint8_t bt_clk_div)
{
    ASSERT_ERR(((bt_clk_en << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((bt_clk_div << 0) & ~0x0000000F) == 0);
    CPR_BT_CLK_CTL_REG =  ((bt_clk_en << 4) | ((uint32_t)0x10 << 16)) | ((bt_clk_div << 0) | ((uint32_t)0xF << 16));
}

__INLINE void cpr_bt_clk_ctl_unpack(uint8_t* bt_clk_en, uint8_t* bt_clk_div)
{
    uint32_t localVal = CPR_BT_CLK_CTL_REG;

    *bt_clk_en = (localVal & 0x00000010) >> 4;
    *bt_clk_div = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cpr_bt_clk_ctl__bt_clk_en__getf(void)
{
    uint32_t localVal = CPR_BT_CLK_CTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_bt_clk_ctl__bt_clk_en__setf(uint8_t bt_clk_en)
{
    ASSERT_ERR(((bt_clk_en << 4) & ~0x00000010) == 0);
    CPR_BT_CLK_CTL_REG = (CPR_BT_CLK_CTL_REG & ~0x00000010) | ((bt_clk_en << 4) | ((uint32_t)0x10 << 16));
}

__INLINE uint8_t cpr_bt_clk_ctl__bt_clk_div__getf(void)
{
    uint32_t localVal = CPR_BT_CLK_CTL_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cpr_bt_clk_ctl__bt_clk_div__setf(uint8_t bt_clk_div)
{
    ASSERT_ERR(((bt_clk_div << 0) & ~0x0000000F) == 0);
    CPR_BT_CLK_CTL_REG = (CPR_BT_CLK_CTL_REG & ~0x0000000F) | ((bt_clk_div << 0) | ((uint32_t)0xF << 16));
}

/**
 * @brief CPR_BT_MODEM_CLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04      BT_MODEM_CLK_EN   0
 *  03:00     BT_MODEM_CLK_DIV   0x0
 * </pre>
 */
#define CPR_BT_MODEM_CLK_CTL_REG    (*(volatile uint32_t *)(0x40000048))
#define CPR_BT_MODEM_CLK_CTL_ADDR   0x40000048
#define CPR_BT_MODEM_CLK_CTL_OFFSET 0x00000048

__INLINE uint32_t cpr_bt_modem_clk_ctl_get(void)
{
    return CPR_BT_MODEM_CLK_CTL_REG;
}

__INLINE void cpr_bt_modem_clk_ctl_set(uint32_t value)
{
    CPR_BT_MODEM_CLK_CTL_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define BT_MODEM_CLK_EN_BIT     0x00000010
#define BT_MODEM_CLK_EN_POS     4
#define BT_MODEM_CLK_DIV_MASK   0x0000000F
#define BT_MODEM_CLK_DIV_LSB    0
#define BT_MODEM_CLK_DIV_WIDTH  0x00000004

#define BT_MODEM_CLK_EN_RST     0x0
#define BT_MODEM_CLK_DIV_RST    0x0

__INLINE void cpr_bt_modem_clk_ctl_pack(uint8_t bt_modem_clk_en, uint8_t bt_modem_clk_div)
{
    ASSERT_ERR(((bt_modem_clk_en << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((bt_modem_clk_div << 0) & ~0x0000000F) == 0);
    CPR_BT_MODEM_CLK_CTL_REG =  ((bt_modem_clk_en << 4) | ((uint32_t)0x10 << 16)) | ((bt_modem_clk_div << 0) | ((uint32_t)0xF << 16));
}

__INLINE void cpr_bt_modem_clk_ctl_unpack(uint8_t* bt_modem_clk_en, uint8_t* bt_modem_clk_div)
{
    uint32_t localVal = CPR_BT_MODEM_CLK_CTL_REG;

    *bt_modem_clk_en = (localVal & 0x00000010) >> 4;
    *bt_modem_clk_div = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cpr_bt_modem_clk_ctl__bt_modem_clk_en__getf(void)
{
    uint32_t localVal = CPR_BT_MODEM_CLK_CTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_bt_modem_clk_ctl__bt_modem_clk_en__setf(uint8_t bt_modem_clk_en)
{
    ASSERT_ERR(((bt_modem_clk_en << 4) & ~0x00000010) == 0);
    CPR_BT_MODEM_CLK_CTL_REG = (CPR_BT_MODEM_CLK_CTL_REG & ~0x00000010) | ((bt_modem_clk_en << 4) | ((uint32_t)0x10 << 16));
}

__INLINE uint8_t cpr_bt_modem_clk_ctl__bt_modem_clk_div__getf(void)
{
    uint32_t localVal = CPR_BT_MODEM_CLK_CTL_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cpr_bt_modem_clk_ctl__bt_modem_clk_div__setf(uint8_t bt_modem_clk_div)
{
    ASSERT_ERR(((bt_modem_clk_div << 0) & ~0x0000000F) == 0);
    CPR_BT_MODEM_CLK_CTL_REG = (CPR_BT_MODEM_CLK_CTL_REG & ~0x0000000F) | ((bt_modem_clk_div << 0) | ((uint32_t)0xF << 16));
}

/**
 * @brief CPR_QDEC_CLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04          QDEC_CLK_EN   0
 *  03:00         QDEC_CLK_DIV   0x0
 * </pre>
 */
#define CPR_QDEC_CLK_CTL_REG    (*(volatile uint32_t *)(0x4000004C))
#define CPR_QDEC_CLK_CTL_ADDR   0x4000004C
#define CPR_QDEC_CLK_CTL_OFFSET 0x0000004C

__INLINE uint32_t cpr_qdec_clk_ctl_get(void)
{
    return CPR_QDEC_CLK_CTL_REG;
}

__INLINE void cpr_qdec_clk_ctl_set(uint32_t value)
{
    CPR_QDEC_CLK_CTL_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define QDEC_CLK_EN_BIT     0x00000010
#define QDEC_CLK_EN_POS     4
#define QDEC_CLK_DIV_MASK   0x0000000F
#define QDEC_CLK_DIV_LSB    0
#define QDEC_CLK_DIV_WIDTH  0x00000004

#define QDEC_CLK_EN_RST     0x0
#define QDEC_CLK_DIV_RST    0x0

__INLINE void cpr_qdec_clk_ctl_pack(uint8_t qdec_clk_en, uint8_t qdec_clk_div)
{
    ASSERT_ERR(((qdec_clk_en << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((qdec_clk_div << 0) & ~0x0000000F) == 0);
    CPR_QDEC_CLK_CTL_REG =  ((qdec_clk_en << 4) | ((uint32_t)0x10 << 16)) | ((qdec_clk_div << 0) | ((uint32_t)0xF << 16));
}

__INLINE void cpr_qdec_clk_ctl_unpack(uint8_t* qdec_clk_en, uint8_t* qdec_clk_div)
{
    uint32_t localVal = CPR_QDEC_CLK_CTL_REG;

    *qdec_clk_en = (localVal & 0x00000010) >> 4;
    *qdec_clk_div = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cpr_qdec_clk_ctl__qdec_clk_en__getf(void)
{
    uint32_t localVal = CPR_QDEC_CLK_CTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_qdec_clk_ctl__qdec_clk_en__setf(uint8_t qdec_clk_en)
{
    ASSERT_ERR(((qdec_clk_en << 4) & ~0x00000010) == 0);
    CPR_QDEC_CLK_CTL_REG = (CPR_QDEC_CLK_CTL_REG & ~0x00000010) | ((qdec_clk_en << 4) | ((uint32_t)0x10 << 16));
}

__INLINE uint8_t cpr_qdec_clk_ctl__qdec_clk_div__getf(void)
{
    uint32_t localVal = CPR_QDEC_CLK_CTL_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cpr_qdec_clk_ctl__qdec_clk_div__setf(uint8_t qdec_clk_div)
{
    ASSERT_ERR(((qdec_clk_div << 0) & ~0x0000000F) == 0);
    CPR_QDEC_CLK_CTL_REG = (CPR_QDEC_CLK_CTL_REG & ~0x0000000F) | ((qdec_clk_div << 0) | ((uint32_t)0xF << 16));
}

/**
 * @brief CPR_SSI0_MCLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     12         SSI2_MCLK_EN   0
 *  11:08        SSI2_MCLK_DIV   0x0
 *     04          SSI_MCLK_EN   0
 *  03:00         SSI_MCLK_DIV   0x0
 * </pre>
 */
#define CPR_SSI0_MCLK_CTL_REG    (*(volatile uint32_t *)(0x40000050))
#define CPR_SSI0_MCLK_CTL_ADDR   0x40000050
#define CPR_SSI0_MCLK_CTL_OFFSET 0x00000050

__INLINE uint32_t cpr_ssi0_mclk_ctl_get(void)
{
    return CPR_SSI0_MCLK_CTL_REG;
}

__INLINE void cpr_ssi0_mclk_ctl_set(uint32_t value)
{
    CPR_SSI0_MCLK_CTL_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define SSI2_MCLK_EN_BIT     0x00001000
#define SSI2_MCLK_EN_POS     12
#define SSI2_MCLK_DIV_MASK   0x00000F00
#define SSI2_MCLK_DIV_LSB    8
#define SSI2_MCLK_DIV_WIDTH  0x00000004
#define SSI_MCLK_EN_BIT      0x00000010
#define SSI_MCLK_EN_POS      4
#define SSI_MCLK_DIV_MASK    0x0000000F
#define SSI_MCLK_DIV_LSB     0
#define SSI_MCLK_DIV_WIDTH   0x00000004

#define SSI2_MCLK_EN_RST     0x0
#define SSI2_MCLK_DIV_RST    0x0
#define SSI_MCLK_EN_RST      0x0
#define SSI_MCLK_DIV_RST     0x0

__INLINE void cpr_ssi0_mclk_ctl_pack(uint8_t ssi2_mclk_en, uint8_t ssi2_mclk_div, uint8_t ssi_mclk_en, uint8_t ssi_mclk_div)
{
    ASSERT_ERR(((ssi2_mclk_en << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((ssi2_mclk_div << 8) & ~0x00000F00) == 0);
    ASSERT_ERR(((ssi_mclk_en << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((ssi_mclk_div << 0) & ~0x0000000F) == 0);
    CPR_SSI0_MCLK_CTL_REG =  ((ssi2_mclk_en << 12) | ((uint32_t)0x1000 << 16)) | ((ssi2_mclk_div << 8) | ((uint32_t)0xF00 << 16)) | ((ssi_mclk_en << 4) | ((uint32_t)0x10 << 16)) | ((ssi_mclk_div << 0) | ((uint32_t)0xF << 16));
}

__INLINE void cpr_ssi0_mclk_ctl_unpack(uint8_t* ssi2_mclk_en, uint8_t* ssi2_mclk_div, uint8_t* ssi_mclk_en, uint8_t* ssi_mclk_div)
{
    uint32_t localVal = CPR_SSI0_MCLK_CTL_REG;

    *ssi2_mclk_en = (localVal & 0x00001000) >> 12;
    *ssi2_mclk_div = (localVal & 0x00000F00) >> 8;
    *ssi_mclk_en = (localVal & 0x00000010) >> 4;
    *ssi_mclk_div = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cpr_ssi0_mclk_ctl__ssi2_mclk_en__getf(void)
{
    uint32_t localVal = CPR_SSI0_MCLK_CTL_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void cpr_ssi0_mclk_ctl__ssi2_mclk_en__setf(uint8_t ssi2_mclk_en)
{
    ASSERT_ERR(((ssi2_mclk_en << 12) & ~0x00001000) == 0);
    CPR_SSI0_MCLK_CTL_REG = (CPR_SSI0_MCLK_CTL_REG & ~0x00001000) | ((ssi2_mclk_en << 12) | ((uint32_t)0x1000 << 16));
}

__INLINE uint8_t cpr_ssi0_mclk_ctl__ssi2_mclk_div__getf(void)
{
    uint32_t localVal = CPR_SSI0_MCLK_CTL_REG;
    return ((localVal & 0x00000F00) >> 8);
}

__INLINE void cpr_ssi0_mclk_ctl__ssi2_mclk_div__setf(uint8_t ssi2_mclk_div)
{
    ASSERT_ERR(((ssi2_mclk_div << 8) & ~0x00000F00) == 0);
    CPR_SSI0_MCLK_CTL_REG = (CPR_SSI0_MCLK_CTL_REG & ~0x00000F00) | ((ssi2_mclk_div << 8) | ((uint32_t)0xF00 << 16));
}

__INLINE uint8_t cpr_ssi0_mclk_ctl__ssi_mclk_en__getf(void)
{
    uint32_t localVal = CPR_SSI0_MCLK_CTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_ssi0_mclk_ctl__ssi_mclk_en__setf(uint8_t ssi_mclk_en)
{
    ASSERT_ERR(((ssi_mclk_en << 4) & ~0x00000010) == 0);
    CPR_SSI0_MCLK_CTL_REG = (CPR_SSI0_MCLK_CTL_REG & ~0x00000010) | ((ssi_mclk_en << 4) | ((uint32_t)0x10 << 16));
}

__INLINE uint8_t cpr_ssi0_mclk_ctl__ssi_mclk_div__getf(void)
{
    uint32_t localVal = CPR_SSI0_MCLK_CTL_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cpr_ssi0_mclk_ctl__ssi_mclk_div__setf(uint8_t ssi_mclk_div)
{
    ASSERT_ERR(((ssi_mclk_div << 0) & ~0x0000000F) == 0);
    CPR_SSI0_MCLK_CTL_REG = (CPR_SSI0_MCLK_CTL_REG & ~0x0000000F) | ((ssi_mclk_div << 0) | ((uint32_t)0xF << 16));
}

/**
 * @brief CPR_SSI1_MCLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     12         SSI2_MCLK_EN   0
 *  11:08        SSI2_MCLK_DIV   0x0
 *     04          SSI_MCLK_EN   0
 *  03:00         SSI_MCLK_DIV   0x0
 * </pre>
 */
#define CPR_SSI1_MCLK_CTL_REG    (*(volatile uint32_t *)(0x40000054))
#define CPR_SSI1_MCLK_CTL_ADDR   0x40000054
#define CPR_SSI1_MCLK_CTL_OFFSET 0x00000054

__INLINE uint32_t cpr_ssi1_mclk_ctl_get(void)
{
    return CPR_SSI1_MCLK_CTL_REG;
}

__INLINE void cpr_ssi1_mclk_ctl_set(uint32_t value)
{
    CPR_SSI1_MCLK_CTL_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define SSI2_MCLK_EN_BIT     0x00001000
#define SSI2_MCLK_EN_POS     12
#define SSI2_MCLK_DIV_MASK   0x00000F00
#define SSI2_MCLK_DIV_LSB    8
#define SSI2_MCLK_DIV_WIDTH  0x00000004
#define SSI_MCLK_EN_BIT      0x00000010
#define SSI_MCLK_EN_POS      4
#define SSI_MCLK_DIV_MASK    0x0000000F
#define SSI_MCLK_DIV_LSB     0
#define SSI_MCLK_DIV_WIDTH   0x00000004

#define SSI2_MCLK_EN_RST     0x0
#define SSI2_MCLK_DIV_RST    0x0
#define SSI_MCLK_EN_RST      0x0
#define SSI_MCLK_DIV_RST     0x0

__INLINE void cpr_ssi1_mclk_ctl_pack(uint8_t ssi2_mclk_en, uint8_t ssi2_mclk_div, uint8_t ssi_mclk_en, uint8_t ssi_mclk_div)
{
    ASSERT_ERR(((ssi2_mclk_en << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((ssi2_mclk_div << 8) & ~0x00000F00) == 0);
    ASSERT_ERR(((ssi_mclk_en << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((ssi_mclk_div << 0) & ~0x0000000F) == 0);
    CPR_SSI1_MCLK_CTL_REG =  ((ssi2_mclk_en << 12) | ((uint32_t)0x1000 << 16)) | ((ssi2_mclk_div << 8) | ((uint32_t)0xF00 << 16)) | ((ssi_mclk_en << 4) | ((uint32_t)0x10 << 16)) | ((ssi_mclk_div << 0) | ((uint32_t)0xF << 16));
}

__INLINE void cpr_ssi1_mclk_ctl_unpack(uint8_t* ssi2_mclk_en, uint8_t* ssi2_mclk_div, uint8_t* ssi_mclk_en, uint8_t* ssi_mclk_div)
{
    uint32_t localVal = CPR_SSI1_MCLK_CTL_REG;

    *ssi2_mclk_en = (localVal & 0x00001000) >> 12;
    *ssi2_mclk_div = (localVal & 0x00000F00) >> 8;
    *ssi_mclk_en = (localVal & 0x00000010) >> 4;
    *ssi_mclk_div = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cpr_ssi1_mclk_ctl__ssi2_mclk_en__getf(void)
{
    uint32_t localVal = CPR_SSI1_MCLK_CTL_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void cpr_ssi1_mclk_ctl__ssi2_mclk_en__setf(uint8_t ssi2_mclk_en)
{
    ASSERT_ERR(((ssi2_mclk_en << 12) & ~0x00001000) == 0);
    CPR_SSI1_MCLK_CTL_REG = (CPR_SSI1_MCLK_CTL_REG & ~0x00001000) | ((ssi2_mclk_en << 12) | ((uint32_t)0x1000 << 16));
}

__INLINE uint8_t cpr_ssi1_mclk_ctl__ssi2_mclk_div__getf(void)
{
    uint32_t localVal = CPR_SSI1_MCLK_CTL_REG;
    return ((localVal & 0x00000F00) >> 8);
}

__INLINE void cpr_ssi1_mclk_ctl__ssi2_mclk_div__setf(uint8_t ssi2_mclk_div)
{
    ASSERT_ERR(((ssi2_mclk_div << 8) & ~0x00000F00) == 0);
    CPR_SSI1_MCLK_CTL_REG = (CPR_SSI1_MCLK_CTL_REG & ~0x00000F00) | ((ssi2_mclk_div << 8) | ((uint32_t)0xF00 << 16));
}

__INLINE uint8_t cpr_ssi1_mclk_ctl__ssi_mclk_en__getf(void)
{
    uint32_t localVal = CPR_SSI1_MCLK_CTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_ssi1_mclk_ctl__ssi_mclk_en__setf(uint8_t ssi_mclk_en)
{
    ASSERT_ERR(((ssi_mclk_en << 4) & ~0x00000010) == 0);
    CPR_SSI1_MCLK_CTL_REG = (CPR_SSI1_MCLK_CTL_REG & ~0x00000010) | ((ssi_mclk_en << 4) | ((uint32_t)0x10 << 16));
}

__INLINE uint8_t cpr_ssi1_mclk_ctl__ssi_mclk_div__getf(void)
{
    uint32_t localVal = CPR_SSI1_MCLK_CTL_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cpr_ssi1_mclk_ctl__ssi_mclk_div__setf(uint8_t ssi_mclk_div)
{
    ASSERT_ERR(((ssi_mclk_div << 0) & ~0x0000000F) == 0);
    CPR_SSI1_MCLK_CTL_REG = (CPR_SSI1_MCLK_CTL_REG & ~0x0000000F) | ((ssi_mclk_div << 0) | ((uint32_t)0xF << 16));
}

/**
 * @brief CPR_TIMER0_CLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  30:28         TIMER_CLKSEL   0x0
 *  15:08       TIMER_CLK1_DIV   0x0
 *  07:00       TIMER_CLK0_DIV   0x0
 * </pre>
 */
#define CPR_TIMER0_CLK_CTL_REG    (*(volatile uint32_t *)(0x40000058))
#define CPR_TIMER0_CLK_CTL_ADDR   0x40000058
#define CPR_TIMER0_CLK_CTL_OFFSET 0x00000058

__INLINE uint32_t cpr_timer0_clk_ctl_get(void)
{
    return CPR_TIMER0_CLK_CTL_REG;
}

__INLINE void cpr_timer0_clk_ctl_set(uint32_t value)
{
    CPR_TIMER0_CLK_CTL_REG = value;
}

// field definitions
#define TIMER_CLKSEL_MASK     0x70000000
#define TIMER_CLKSEL_LSB      28
#define TIMER_CLKSEL_WIDTH    0x00000003
#define TIMER_CLK1_DIV_MASK   0x0000FF00
#define TIMER_CLK1_DIV_LSB    8
#define TIMER_CLK1_DIV_WIDTH  0x00000008
#define TIMER_CLK0_DIV_MASK   0x000000FF
#define TIMER_CLK0_DIV_LSB    0
#define TIMER_CLK0_DIV_WIDTH  0x00000008

#define TIMER_CLKSEL_RST      0x0
#define TIMER_CLK1_DIV_RST    0x0
#define TIMER_CLK0_DIV_RST    0x0

__INLINE void cpr_timer0_clk_ctl_pack(uint8_t timer_clksel, uint8_t timer_clk1_div, uint8_t timer_clk0_div)
{
    ASSERT_ERR(((timer_clksel << 28) & ~0x70000000) == 0);
    ASSERT_ERR(((timer_clk1_div << 8) & ~0x0000FF00) == 0);
    ASSERT_ERR(((timer_clk0_div << 0) & ~0x000000FF) == 0);
    CPR_TIMER0_CLK_CTL_REG =  (timer_clksel << 28) | (timer_clk1_div << 8) | (timer_clk0_div << 0);
}

__INLINE void cpr_timer0_clk_ctl_unpack(uint8_t* timer_clksel, uint8_t* timer_clk1_div, uint8_t* timer_clk0_div)
{
    uint32_t localVal = CPR_TIMER0_CLK_CTL_REG;

    *timer_clksel = (localVal & 0x70000000) >> 28;
    *timer_clk1_div = (localVal & 0x0000FF00) >> 8;
    *timer_clk0_div = (localVal & 0x000000FF) >> 0;
}

__INLINE uint8_t cpr_timer0_clk_ctl__timer_clksel__getf(void)
{
    uint32_t localVal = CPR_TIMER0_CLK_CTL_REG;
    return ((localVal & 0x70000000) >> 28);
}

__INLINE void cpr_timer0_clk_ctl__timer_clksel__setf(uint8_t timer_clksel)
{
    ASSERT_ERR(((timer_clksel << 28) & ~0x70000000) == 0);
    CPR_TIMER0_CLK_CTL_REG = (CPR_TIMER0_CLK_CTL_REG & ~0x70000000) | (timer_clksel << 28);
}

__INLINE uint8_t cpr_timer0_clk_ctl__timer_clk1_div__getf(void)
{
    uint32_t localVal = CPR_TIMER0_CLK_CTL_REG;
    return ((localVal & 0x0000FF00) >> 8);
}

__INLINE void cpr_timer0_clk_ctl__timer_clk1_div__setf(uint8_t timer_clk1_div)
{
    ASSERT_ERR(((timer_clk1_div << 8) & ~0x0000FF00) == 0);
    CPR_TIMER0_CLK_CTL_REG = (CPR_TIMER0_CLK_CTL_REG & ~0x0000FF00) | (timer_clk1_div << 8);
}

__INLINE uint8_t cpr_timer0_clk_ctl__timer_clk0_div__getf(void)
{
    uint32_t localVal = CPR_TIMER0_CLK_CTL_REG;
    return ((localVal & 0x000000FF) >> 0);
}

__INLINE void cpr_timer0_clk_ctl__timer_clk0_div__setf(uint8_t timer_clk0_div)
{
    ASSERT_ERR(((timer_clk0_div << 0) & ~0x000000FF) == 0);
    CPR_TIMER0_CLK_CTL_REG = (CPR_TIMER0_CLK_CTL_REG & ~0x000000FF) | (timer_clk0_div << 0);
}

/**
 * @brief CPR_TIMER1_CLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  30:28         TIMER_CLKSEL   0x0
 *  15:08       TIMER_CLK1_DIV   0x0
 *  07:00       TIMER_CLK0_DIV   0x0
 * </pre>
 */
#define CPR_TIMER1_CLK_CTL_REG    (*(volatile uint32_t *)(0x4000005C))
#define CPR_TIMER1_CLK_CTL_ADDR   0x4000005C
#define CPR_TIMER1_CLK_CTL_OFFSET 0x0000005C

__INLINE uint32_t cpr_timer1_clk_ctl_get(void)
{
    return CPR_TIMER1_CLK_CTL_REG;
}

__INLINE void cpr_timer1_clk_ctl_set(uint32_t value)
{
    CPR_TIMER1_CLK_CTL_REG = value;
}

// field definitions
#define TIMER_CLKSEL_MASK     0x70000000
#define TIMER_CLKSEL_LSB      28
#define TIMER_CLKSEL_WIDTH    0x00000003
#define TIMER_CLK1_DIV_MASK   0x0000FF00
#define TIMER_CLK1_DIV_LSB    8
#define TIMER_CLK1_DIV_WIDTH  0x00000008
#define TIMER_CLK0_DIV_MASK   0x000000FF
#define TIMER_CLK0_DIV_LSB    0
#define TIMER_CLK0_DIV_WIDTH  0x00000008

#define TIMER_CLKSEL_RST      0x0
#define TIMER_CLK1_DIV_RST    0x0
#define TIMER_CLK0_DIV_RST    0x0

__INLINE void cpr_timer1_clk_ctl_pack(uint8_t timer_clksel, uint8_t timer_clk1_div, uint8_t timer_clk0_div)
{
    ASSERT_ERR(((timer_clksel << 28) & ~0x70000000) == 0);
    ASSERT_ERR(((timer_clk1_div << 8) & ~0x0000FF00) == 0);
    ASSERT_ERR(((timer_clk0_div << 0) & ~0x000000FF) == 0);
    CPR_TIMER1_CLK_CTL_REG =  (timer_clksel << 28) | (timer_clk1_div << 8) | (timer_clk0_div << 0);
}

__INLINE void cpr_timer1_clk_ctl_unpack(uint8_t* timer_clksel, uint8_t* timer_clk1_div, uint8_t* timer_clk0_div)
{
    uint32_t localVal = CPR_TIMER1_CLK_CTL_REG;

    *timer_clksel = (localVal & 0x70000000) >> 28;
    *timer_clk1_div = (localVal & 0x0000FF00) >> 8;
    *timer_clk0_div = (localVal & 0x000000FF) >> 0;
}

__INLINE uint8_t cpr_timer1_clk_ctl__timer_clksel__getf(void)
{
    uint32_t localVal = CPR_TIMER1_CLK_CTL_REG;
    return ((localVal & 0x70000000) >> 28);
}

__INLINE void cpr_timer1_clk_ctl__timer_clksel__setf(uint8_t timer_clksel)
{
    ASSERT_ERR(((timer_clksel << 28) & ~0x70000000) == 0);
    CPR_TIMER1_CLK_CTL_REG = (CPR_TIMER1_CLK_CTL_REG & ~0x70000000) | (timer_clksel << 28);
}

__INLINE uint8_t cpr_timer1_clk_ctl__timer_clk1_div__getf(void)
{
    uint32_t localVal = CPR_TIMER1_CLK_CTL_REG;
    return ((localVal & 0x0000FF00) >> 8);
}

__INLINE void cpr_timer1_clk_ctl__timer_clk1_div__setf(uint8_t timer_clk1_div)
{
    ASSERT_ERR(((timer_clk1_div << 8) & ~0x0000FF00) == 0);
    CPR_TIMER1_CLK_CTL_REG = (CPR_TIMER1_CLK_CTL_REG & ~0x0000FF00) | (timer_clk1_div << 8);
}

__INLINE uint8_t cpr_timer1_clk_ctl__timer_clk0_div__getf(void)
{
    uint32_t localVal = CPR_TIMER1_CLK_CTL_REG;
    return ((localVal & 0x000000FF) >> 0);
}

__INLINE void cpr_timer1_clk_ctl__timer_clk0_div__setf(uint8_t timer_clk0_div)
{
    ASSERT_ERR(((timer_clk0_div << 0) & ~0x000000FF) == 0);
    CPR_TIMER1_CLK_CTL_REG = (CPR_TIMER1_CLK_CTL_REG & ~0x000000FF) | (timer_clk0_div << 0);
}

/**
 * @brief CPR_TIMER2_CLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  30:28         TIMER_CLKSEL   0x0
 *  15:08       TIMER_CLK1_DIV   0x0
 *  07:00       TIMER_CLK0_DIV   0x0
 * </pre>
 */
#define CPR_TIMER2_CLK_CTL_REG    (*(volatile uint32_t *)(0x40000060))
#define CPR_TIMER2_CLK_CTL_ADDR   0x40000060
#define CPR_TIMER2_CLK_CTL_OFFSET 0x00000060

__INLINE uint32_t cpr_timer2_clk_ctl_get(void)
{
    return CPR_TIMER2_CLK_CTL_REG;
}

__INLINE void cpr_timer2_clk_ctl_set(uint32_t value)
{
    CPR_TIMER2_CLK_CTL_REG = value;
}

// field definitions
#define TIMER_CLKSEL_MASK     0x70000000
#define TIMER_CLKSEL_LSB      28
#define TIMER_CLKSEL_WIDTH    0x00000003
#define TIMER_CLK1_DIV_MASK   0x0000FF00
#define TIMER_CLK1_DIV_LSB    8
#define TIMER_CLK1_DIV_WIDTH  0x00000008
#define TIMER_CLK0_DIV_MASK   0x000000FF
#define TIMER_CLK0_DIV_LSB    0
#define TIMER_CLK0_DIV_WIDTH  0x00000008

#define TIMER_CLKSEL_RST      0x0
#define TIMER_CLK1_DIV_RST    0x0
#define TIMER_CLK0_DIV_RST    0x0

__INLINE void cpr_timer2_clk_ctl_pack(uint8_t timer_clksel, uint8_t timer_clk1_div, uint8_t timer_clk0_div)
{
    ASSERT_ERR(((timer_clksel << 28) & ~0x70000000) == 0);
    ASSERT_ERR(((timer_clk1_div << 8) & ~0x0000FF00) == 0);
    ASSERT_ERR(((timer_clk0_div << 0) & ~0x000000FF) == 0);
    CPR_TIMER2_CLK_CTL_REG =  (timer_clksel << 28) | (timer_clk1_div << 8) | (timer_clk0_div << 0);
}

__INLINE void cpr_timer2_clk_ctl_unpack(uint8_t* timer_clksel, uint8_t* timer_clk1_div, uint8_t* timer_clk0_div)
{
    uint32_t localVal = CPR_TIMER2_CLK_CTL_REG;

    *timer_clksel = (localVal & 0x70000000) >> 28;
    *timer_clk1_div = (localVal & 0x0000FF00) >> 8;
    *timer_clk0_div = (localVal & 0x000000FF) >> 0;
}

__INLINE uint8_t cpr_timer2_clk_ctl__timer_clksel__getf(void)
{
    uint32_t localVal = CPR_TIMER2_CLK_CTL_REG;
    return ((localVal & 0x70000000) >> 28);
}

__INLINE void cpr_timer2_clk_ctl__timer_clksel__setf(uint8_t timer_clksel)
{
    ASSERT_ERR(((timer_clksel << 28) & ~0x70000000) == 0);
    CPR_TIMER2_CLK_CTL_REG = (CPR_TIMER2_CLK_CTL_REG & ~0x70000000) | (timer_clksel << 28);
}

__INLINE uint8_t cpr_timer2_clk_ctl__timer_clk1_div__getf(void)
{
    uint32_t localVal = CPR_TIMER2_CLK_CTL_REG;
    return ((localVal & 0x0000FF00) >> 8);
}

__INLINE void cpr_timer2_clk_ctl__timer_clk1_div__setf(uint8_t timer_clk1_div)
{
    ASSERT_ERR(((timer_clk1_div << 8) & ~0x0000FF00) == 0);
    CPR_TIMER2_CLK_CTL_REG = (CPR_TIMER2_CLK_CTL_REG & ~0x0000FF00) | (timer_clk1_div << 8);
}

__INLINE uint8_t cpr_timer2_clk_ctl__timer_clk0_div__getf(void)
{
    uint32_t localVal = CPR_TIMER2_CLK_CTL_REG;
    return ((localVal & 0x000000FF) >> 0);
}

__INLINE void cpr_timer2_clk_ctl__timer_clk0_div__setf(uint8_t timer_clk0_div)
{
    ASSERT_ERR(((timer_clk0_div << 0) & ~0x000000FF) == 0);
    CPR_TIMER2_CLK_CTL_REG = (CPR_TIMER2_CLK_CTL_REG & ~0x000000FF) | (timer_clk0_div << 0);
}

/**
 * @brief CPR_TIMER3_CLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  30:28         TIMER_CLKSEL   0x0
 *  15:08       TIMER_CLK1_DIV   0x0
 *  07:00       TIMER_CLK0_DIV   0x0
 * </pre>
 */
#define CPR_TIMER3_CLK_CTL_REG    (*(volatile uint32_t *)(0x40000064))
#define CPR_TIMER3_CLK_CTL_ADDR   0x40000064
#define CPR_TIMER3_CLK_CTL_OFFSET 0x00000064

__INLINE uint32_t cpr_timer3_clk_ctl_get(void)
{
    return CPR_TIMER3_CLK_CTL_REG;
}

__INLINE void cpr_timer3_clk_ctl_set(uint32_t value)
{
    CPR_TIMER3_CLK_CTL_REG = value;
}

// field definitions
#define TIMER_CLKSEL_MASK     0x70000000
#define TIMER_CLKSEL_LSB      28
#define TIMER_CLKSEL_WIDTH    0x00000003
#define TIMER_CLK1_DIV_MASK   0x0000FF00
#define TIMER_CLK1_DIV_LSB    8
#define TIMER_CLK1_DIV_WIDTH  0x00000008
#define TIMER_CLK0_DIV_MASK   0x000000FF
#define TIMER_CLK0_DIV_LSB    0
#define TIMER_CLK0_DIV_WIDTH  0x00000008

#define TIMER_CLKSEL_RST      0x0
#define TIMER_CLK1_DIV_RST    0x0
#define TIMER_CLK0_DIV_RST    0x0

__INLINE void cpr_timer3_clk_ctl_pack(uint8_t timer_clksel, uint8_t timer_clk1_div, uint8_t timer_clk0_div)
{
    ASSERT_ERR(((timer_clksel << 28) & ~0x70000000) == 0);
    ASSERT_ERR(((timer_clk1_div << 8) & ~0x0000FF00) == 0);
    ASSERT_ERR(((timer_clk0_div << 0) & ~0x000000FF) == 0);
    CPR_TIMER3_CLK_CTL_REG =  (timer_clksel << 28) | (timer_clk1_div << 8) | (timer_clk0_div << 0);
}

__INLINE void cpr_timer3_clk_ctl_unpack(uint8_t* timer_clksel, uint8_t* timer_clk1_div, uint8_t* timer_clk0_div)
{
    uint32_t localVal = CPR_TIMER3_CLK_CTL_REG;

    *timer_clksel = (localVal & 0x70000000) >> 28;
    *timer_clk1_div = (localVal & 0x0000FF00) >> 8;
    *timer_clk0_div = (localVal & 0x000000FF) >> 0;
}

__INLINE uint8_t cpr_timer3_clk_ctl__timer_clksel__getf(void)
{
    uint32_t localVal = CPR_TIMER3_CLK_CTL_REG;
    return ((localVal & 0x70000000) >> 28);
}

__INLINE void cpr_timer3_clk_ctl__timer_clksel__setf(uint8_t timer_clksel)
{
    ASSERT_ERR(((timer_clksel << 28) & ~0x70000000) == 0);
    CPR_TIMER3_CLK_CTL_REG = (CPR_TIMER3_CLK_CTL_REG & ~0x70000000) | (timer_clksel << 28);
}

__INLINE uint8_t cpr_timer3_clk_ctl__timer_clk1_div__getf(void)
{
    uint32_t localVal = CPR_TIMER3_CLK_CTL_REG;
    return ((localVal & 0x0000FF00) >> 8);
}

__INLINE void cpr_timer3_clk_ctl__timer_clk1_div__setf(uint8_t timer_clk1_div)
{
    ASSERT_ERR(((timer_clk1_div << 8) & ~0x0000FF00) == 0);
    CPR_TIMER3_CLK_CTL_REG = (CPR_TIMER3_CLK_CTL_REG & ~0x0000FF00) | (timer_clk1_div << 8);
}

__INLINE uint8_t cpr_timer3_clk_ctl__timer_clk0_div__getf(void)
{
    uint32_t localVal = CPR_TIMER3_CLK_CTL_REG;
    return ((localVal & 0x000000FF) >> 0);
}

__INLINE void cpr_timer3_clk_ctl__timer_clk0_div__setf(uint8_t timer_clk0_div)
{
    ASSERT_ERR(((timer_clk0_div << 0) & ~0x000000FF) == 0);
    CPR_TIMER3_CLK_CTL_REG = (CPR_TIMER3_CLK_CTL_REG & ~0x000000FF) | (timer_clk0_div << 0);
}

/**
 * @brief CPR_PWM_CLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31           PWM_CLK_EN   0
 *  30:28           PWM_CLKSEL   0x0
 *  15:08         PWM_CLK1_DIV   0x0
 *  07:00         PWM_CLK0_DIV   0x0
 * </pre>
 */
#define CPR_PWM_CLK_CTL_REG    (*(volatile uint32_t *)(0x40000068))
#define CPR_PWM_CLK_CTL_ADDR   0x40000068
#define CPR_PWM_CLK_CTL_OFFSET 0x00000068

__INLINE uint32_t cpr_pwm_clk_ctl_get(void)
{
    return CPR_PWM_CLK_CTL_REG;
}

__INLINE void cpr_pwm_clk_ctl_set(uint32_t value)
{
    CPR_PWM_CLK_CTL_REG = value;
}

// field definitions
#define PWM_CLK_EN_BIT      0x80000000
#define PWM_CLK_EN_POS      31
#define PWM_CLKSEL_MASK     0x70000000
#define PWM_CLKSEL_LSB      28
#define PWM_CLKSEL_WIDTH    0x00000003
#define PWM_CLK1_DIV_MASK   0x0000FF00
#define PWM_CLK1_DIV_LSB    8
#define PWM_CLK1_DIV_WIDTH  0x00000008
#define PWM_CLK0_DIV_MASK   0x000000FF
#define PWM_CLK0_DIV_LSB    0
#define PWM_CLK0_DIV_WIDTH  0x00000008

#define PWM_CLK_EN_RST      0x0
#define PWM_CLKSEL_RST      0x0
#define PWM_CLK1_DIV_RST    0x0
#define PWM_CLK0_DIV_RST    0x0

__INLINE void cpr_pwm_clk_ctl_pack(uint8_t pwm_clk_en, uint8_t pwm_clksel, uint8_t pwm_clk1_div, uint8_t pwm_clk0_div)
{
    ASSERT_ERR(((pwm_clk_en << 31) & ~0x80000000) == 0);
    ASSERT_ERR(((pwm_clksel << 28) & ~0x70000000) == 0);
    ASSERT_ERR(((pwm_clk1_div << 8) & ~0x0000FF00) == 0);
    ASSERT_ERR(((pwm_clk0_div << 0) & ~0x000000FF) == 0);
    CPR_PWM_CLK_CTL_REG =  (pwm_clk_en << 31) | (pwm_clksel << 28) | (pwm_clk1_div << 8) | (pwm_clk0_div << 0);
}

__INLINE void cpr_pwm_clk_ctl_unpack(uint8_t* pwm_clk_en, uint8_t* pwm_clksel, uint8_t* pwm_clk1_div, uint8_t* pwm_clk0_div)
{
    uint32_t localVal = CPR_PWM_CLK_CTL_REG;

    *pwm_clk_en = (localVal & 0x80000000) >> 31;
    *pwm_clksel = (localVal & 0x70000000) >> 28;
    *pwm_clk1_div = (localVal & 0x0000FF00) >> 8;
    *pwm_clk0_div = (localVal & 0x000000FF) >> 0;
}

__INLINE uint8_t cpr_pwm_clk_ctl__pwm_clk_en__getf(void)
{
    uint32_t localVal = CPR_PWM_CLK_CTL_REG;
    return ((localVal & 0x80000000) >> 31);
}

__INLINE void cpr_pwm_clk_ctl__pwm_clk_en__setf(uint8_t pwm_clk_en)
{
    ASSERT_ERR(((pwm_clk_en << 31) & ~0x80000000) == 0);
    CPR_PWM_CLK_CTL_REG = (CPR_PWM_CLK_CTL_REG & ~0x80000000) | (pwm_clk_en << 31);
}

__INLINE uint8_t cpr_pwm_clk_ctl__pwm_clksel__getf(void)
{
    uint32_t localVal = CPR_PWM_CLK_CTL_REG;
    return ((localVal & 0x70000000) >> 28);
}

__INLINE void cpr_pwm_clk_ctl__pwm_clksel__setf(uint8_t pwm_clksel)
{
    ASSERT_ERR(((pwm_clksel << 28) & ~0x70000000) == 0);
    CPR_PWM_CLK_CTL_REG = (CPR_PWM_CLK_CTL_REG & ~0x70000000) | (pwm_clksel << 28);
}

__INLINE uint8_t cpr_pwm_clk_ctl__pwm_clk1_div__getf(void)
{
    uint32_t localVal = CPR_PWM_CLK_CTL_REG;
    return ((localVal & 0x0000FF00) >> 8);
}

__INLINE void cpr_pwm_clk_ctl__pwm_clk1_div__setf(uint8_t pwm_clk1_div)
{
    ASSERT_ERR(((pwm_clk1_div << 8) & ~0x0000FF00) == 0);
    CPR_PWM_CLK_CTL_REG = (CPR_PWM_CLK_CTL_REG & ~0x0000FF00) | (pwm_clk1_div << 8);
}

__INLINE uint8_t cpr_pwm_clk_ctl__pwm_clk0_div__getf(void)
{
    uint32_t localVal = CPR_PWM_CLK_CTL_REG;
    return ((localVal & 0x000000FF) >> 0);
}

__INLINE void cpr_pwm_clk_ctl__pwm_clk0_div__setf(uint8_t pwm_clk0_div)
{
    ASSERT_ERR(((pwm_clk0_div << 0) & ~0x000000FF) == 0);
    CPR_PWM_CLK_CTL_REG = (CPR_PWM_CLK_CTL_REG & ~0x000000FF) | (pwm_clk0_div << 0);
}

/**
 * @brief CPR_AHBCLKEN_GRCTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04          ROM_HCLK_EN   0
 *     03       M0_RAM_HCLK_EN   0
 *     02          AES_HCLK_EN   0
 *     01       SHRAM0_HCLK_EN   0
 *     00         DMAS_HCLK_EN   0
 * </pre>
 */
#define CPR_AHBCLKEN_GRCTL_REG    (*(volatile uint32_t *)(0x4000006C))
#define CPR_AHBCLKEN_GRCTL_ADDR   0x4000006C
#define CPR_AHBCLKEN_GRCTL_OFFSET 0x0000006C

__INLINE uint32_t cpr_ahbclken_grctl_get(void)
{
    return CPR_AHBCLKEN_GRCTL_REG;
}

__INLINE void cpr_ahbclken_grctl_set(uint32_t value)
{
    CPR_AHBCLKEN_GRCTL_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define ROM_HCLK_EN_BIT       0x00000010
#define ROM_HCLK_EN_POS       4
#define M0_RAM_HCLK_EN_BIT    0x00000008
#define M0_RAM_HCLK_EN_POS    3
#define AES_HCLK_EN_BIT       0x00000004
#define AES_HCLK_EN_POS       2
#define SHRAM0_HCLK_EN_BIT    0x00000002
#define SHRAM0_HCLK_EN_POS    1
#define DMAS_HCLK_EN_BIT      0x00000001
#define DMAS_HCLK_EN_POS      0

#define ROM_HCLK_EN_RST       0x0
#define M0_RAM_HCLK_EN_RST    0x0
#define AES_HCLK_EN_RST       0x0
#define SHRAM0_HCLK_EN_RST    0x0
#define DMAS_HCLK_EN_RST      0x0

__INLINE void cpr_ahbclken_grctl_pack(uint8_t rom_hclk_en, uint8_t m0_ram_hclk_en, uint8_t aes_hclk_en, uint8_t shram0_hclk_en, uint8_t dmas_hclk_en)
{
    ASSERT_ERR(((rom_hclk_en << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((m0_ram_hclk_en << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((aes_hclk_en << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((shram0_hclk_en << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((dmas_hclk_en << 0) & ~0x00000001) == 0);
    CPR_AHBCLKEN_GRCTL_REG =  ((rom_hclk_en << 4) | ((uint32_t)0x10 << 16)) | ((m0_ram_hclk_en << 3) | ((uint32_t)0x8 << 16)) | ((aes_hclk_en << 2) | ((uint32_t)0x4 << 16)) | ((shram0_hclk_en << 1) | ((uint32_t)0x2 << 16)) | ((dmas_hclk_en << 0) | ((uint32_t)0x1 << 16));
}

__INLINE void cpr_ahbclken_grctl_unpack(uint8_t* rom_hclk_en, uint8_t* m0_ram_hclk_en, uint8_t* aes_hclk_en, uint8_t* shram0_hclk_en, uint8_t* dmas_hclk_en)
{
    uint32_t localVal = CPR_AHBCLKEN_GRCTL_REG;

    *rom_hclk_en = (localVal & 0x00000010) >> 4;
    *m0_ram_hclk_en = (localVal & 0x00000008) >> 3;
    *aes_hclk_en = (localVal & 0x00000004) >> 2;
    *shram0_hclk_en = (localVal & 0x00000002) >> 1;
    *dmas_hclk_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cpr_ahbclken_grctl__rom_hclk_en__getf(void)
{
    uint32_t localVal = CPR_AHBCLKEN_GRCTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_ahbclken_grctl__rom_hclk_en__setf(uint8_t rom_hclk_en)
{
    ASSERT_ERR(((rom_hclk_en << 4) & ~0x00000010) == 0);
    CPR_AHBCLKEN_GRCTL_REG = (CPR_AHBCLKEN_GRCTL_REG & ~0x00000010) | ((rom_hclk_en << 4) | ((uint32_t)0x10 << 16));
}

__INLINE uint8_t cpr_ahbclken_grctl__m0_ram_hclk_en__getf(void)
{
    uint32_t localVal = CPR_AHBCLKEN_GRCTL_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cpr_ahbclken_grctl__m0_ram_hclk_en__setf(uint8_t m0_ram_hclk_en)
{
    ASSERT_ERR(((m0_ram_hclk_en << 3) & ~0x00000008) == 0);
    CPR_AHBCLKEN_GRCTL_REG = (CPR_AHBCLKEN_GRCTL_REG & ~0x00000008) | ((m0_ram_hclk_en << 3) | ((uint32_t)0x8 << 16));
}

__INLINE uint8_t cpr_ahbclken_grctl__aes_hclk_en__getf(void)
{
    uint32_t localVal = CPR_AHBCLKEN_GRCTL_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cpr_ahbclken_grctl__aes_hclk_en__setf(uint8_t aes_hclk_en)
{
    ASSERT_ERR(((aes_hclk_en << 2) & ~0x00000004) == 0);
    CPR_AHBCLKEN_GRCTL_REG = (CPR_AHBCLKEN_GRCTL_REG & ~0x00000004) | ((aes_hclk_en << 2) | ((uint32_t)0x4 << 16));
}

__INLINE uint8_t cpr_ahbclken_grctl__shram0_hclk_en__getf(void)
{
    uint32_t localVal = CPR_AHBCLKEN_GRCTL_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cpr_ahbclken_grctl__shram0_hclk_en__setf(uint8_t shram0_hclk_en)
{
    ASSERT_ERR(((shram0_hclk_en << 1) & ~0x00000002) == 0);
    CPR_AHBCLKEN_GRCTL_REG = (CPR_AHBCLKEN_GRCTL_REG & ~0x00000002) | ((shram0_hclk_en << 1) | ((uint32_t)0x2 << 16));
}

__INLINE uint8_t cpr_ahbclken_grctl__dmas_hclk_en__getf(void)
{
    uint32_t localVal = CPR_AHBCLKEN_GRCTL_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_ahbclken_grctl__dmas_hclk_en__setf(uint8_t dmas_hclk_en)
{
    ASSERT_ERR(((dmas_hclk_en << 0) & ~0x00000001) == 0);
    CPR_AHBCLKEN_GRCTL_REG = (CPR_AHBCLKEN_GRCTL_REG & ~0x00000001) | ((dmas_hclk_en << 0) | ((uint32_t)0x1 << 16));
}

/**
 * @brief CPR_CTLAPBCLKEN_GRCTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     15         SSI2_PCLK_EN   0
 *     14          SIM_PCLK_EN   0
 *     13        GPADC_PCLK_EN   0
 *     12          PWM_PCLK_EN   0
 *     11          I2C_PCLK_EN   0
 *     10           BT_PCLK_EN   0
 *     09         SSI1_PCLK_EN   0
 *     08         SSI0_PCLK_EN   0
 *     07          KBS_PCLK_EN   0
 *     06         QDEC_PCLK_EN   0
 *     05        UART1_PCLK_EN   0
 *     04        UART0_PCLK_EN   0
 *     03        TIMER_PCLK_EN   0
 *     02         GPIO_PCLK_EN   0
 *     01          RTC_PCLK_EN   0
 *     00          WDT_PCLK_EN   0
 * </pre>
 */
#define CPR_CTLAPBCLKEN_GRCTL_REG    (*(volatile uint32_t *)(0x40000070))
#define CPR_CTLAPBCLKEN_GRCTL_ADDR   0x40000070
#define CPR_CTLAPBCLKEN_GRCTL_OFFSET 0x00000070

__INLINE uint32_t cpr_ctlapbclken_grctl_get(void)
{
    return CPR_CTLAPBCLKEN_GRCTL_REG;
}

__INLINE void cpr_ctlapbclken_grctl_set(uint32_t value)
{
    CPR_CTLAPBCLKEN_GRCTL_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define SSI2_PCLK_EN_BIT     0x00008000
#define SSI2_PCLK_EN_POS     15
#define SIM_PCLK_EN_BIT      0x00004000
#define SIM_PCLK_EN_POS      14
#define GPADC_PCLK_EN_BIT    0x00002000
#define GPADC_PCLK_EN_POS    13
#define PWM_PCLK_EN_BIT      0x00001000
#define PWM_PCLK_EN_POS      12
#define I2C_PCLK_EN_BIT      0x00000800
#define I2C_PCLK_EN_POS      11
#define BT_PCLK_EN_BIT       0x00000400
#define BT_PCLK_EN_POS       10
#define SSI1_PCLK_EN_BIT     0x00000200
#define SSI1_PCLK_EN_POS     9
#define SSI0_PCLK_EN_BIT     0x00000100
#define SSI0_PCLK_EN_POS     8
#define KBS_PCLK_EN_BIT      0x00000080
#define KBS_PCLK_EN_POS      7
#define QDEC_PCLK_EN_BIT     0x00000040
#define QDEC_PCLK_EN_POS     6
#define UART1_PCLK_EN_BIT    0x00000020
#define UART1_PCLK_EN_POS    5
#define UART0_PCLK_EN_BIT    0x00000010
#define UART0_PCLK_EN_POS    4
#define TIMER_PCLK_EN_BIT    0x00000008
#define TIMER_PCLK_EN_POS    3
#define GPIO_PCLK_EN_BIT     0x00000004
#define GPIO_PCLK_EN_POS     2
#define RTC_PCLK_EN_BIT      0x00000002
#define RTC_PCLK_EN_POS      1
#define WDT_PCLK_EN_BIT      0x00000001
#define WDT_PCLK_EN_POS      0

#define SSI2_PCLK_EN_RST     0x0
#define SIM_PCLK_EN_RST      0x0
#define GPADC_PCLK_EN_RST    0x0
#define PWM_PCLK_EN_RST      0x0
#define I2C_PCLK_EN_RST      0x0
#define BT_PCLK_EN_RST       0x0
#define SSI1_PCLK_EN_RST     0x0
#define SSI0_PCLK_EN_RST     0x0
#define KBS_PCLK_EN_RST      0x0
#define QDEC_PCLK_EN_RST     0x0
#define UART1_PCLK_EN_RST    0x0
#define UART0_PCLK_EN_RST    0x0
#define TIMER_PCLK_EN_RST    0x0
#define GPIO_PCLK_EN_RST     0x0
#define RTC_PCLK_EN_RST      0x0
#define WDT_PCLK_EN_RST      0x0

__INLINE void cpr_ctlapbclken_grctl_pack(uint8_t ssi2_pclk_en, uint8_t sim_pclk_en, uint8_t gpadc_pclk_en, uint8_t pwm_pclk_en, uint8_t i2c_pclk_en, uint8_t bt_pclk_en, uint8_t ssi1_pclk_en, uint8_t ssi0_pclk_en, uint8_t kbs_pclk_en, uint8_t qdec_pclk_en, uint8_t uart1_pclk_en, uint8_t uart0_pclk_en, uint8_t timer_pclk_en, uint8_t gpio_pclk_en, uint8_t rtc_pclk_en, uint8_t wdt_pclk_en)
{
    ASSERT_ERR(((ssi2_pclk_en << 15) & ~0x00008000) == 0);
    ASSERT_ERR(((sim_pclk_en << 14) & ~0x00004000) == 0);
    ASSERT_ERR(((gpadc_pclk_en << 13) & ~0x00002000) == 0);
    ASSERT_ERR(((pwm_pclk_en << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((i2c_pclk_en << 11) & ~0x00000800) == 0);
    ASSERT_ERR(((bt_pclk_en << 10) & ~0x00000400) == 0);
    ASSERT_ERR(((ssi1_pclk_en << 9) & ~0x00000200) == 0);
    ASSERT_ERR(((ssi0_pclk_en << 8) & ~0x00000100) == 0);
    ASSERT_ERR(((kbs_pclk_en << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((qdec_pclk_en << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((uart1_pclk_en << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((uart0_pclk_en << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((timer_pclk_en << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((gpio_pclk_en << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((rtc_pclk_en << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((wdt_pclk_en << 0) & ~0x00000001) == 0);
    CPR_CTLAPBCLKEN_GRCTL_REG =  ((ssi2_pclk_en << 15) | ((uint32_t)0x8000 << 16)) | ((sim_pclk_en << 14) | ((uint32_t)0x4000 << 16)) | ((gpadc_pclk_en << 13) | ((uint32_t)0x2000 << 16)) | ((pwm_pclk_en << 12) | ((uint32_t)0x1000 << 16)) | ((i2c_pclk_en << 11) | ((uint32_t)0x800 << 16)) | ((bt_pclk_en << 10) | ((uint32_t)0x400 << 16)) | ((ssi1_pclk_en << 9) | ((uint32_t)0x200 << 16)) | ((ssi0_pclk_en << 8) | ((uint32_t)0x100 << 16)) | ((kbs_pclk_en << 7) | ((uint32_t)0x80 << 16)) | ((qdec_pclk_en << 6) | ((uint32_t)0x40 << 16)) | ((uart1_pclk_en << 5) | ((uint32_t)0x20 << 16)) | ((uart0_pclk_en << 4) | ((uint32_t)0x10 << 16)) | ((timer_pclk_en << 3) | ((uint32_t)0x8 << 16)) | ((gpio_pclk_en << 2) | ((uint32_t)0x4 << 16)) | ((rtc_pclk_en << 1) | ((uint32_t)0x2 << 16)) | ((wdt_pclk_en << 0) | ((uint32_t)0x1 << 16));
}

__INLINE void cpr_ctlapbclken_grctl_unpack(uint8_t* ssi2_pclk_en, uint8_t* sim_pclk_en, uint8_t* gpadc_pclk_en, uint8_t* pwm_pclk_en, uint8_t* i2c_pclk_en, uint8_t* bt_pclk_en, uint8_t* ssi1_pclk_en, uint8_t* ssi0_pclk_en, uint8_t* kbs_pclk_en, uint8_t* qdec_pclk_en, uint8_t* uart1_pclk_en, uint8_t* uart0_pclk_en, uint8_t* timer_pclk_en, uint8_t* gpio_pclk_en, uint8_t* rtc_pclk_en, uint8_t* wdt_pclk_en)
{
    uint32_t localVal = CPR_CTLAPBCLKEN_GRCTL_REG;

    *ssi2_pclk_en = (localVal & 0x00008000) >> 15;
    *sim_pclk_en = (localVal & 0x00004000) >> 14;
    *gpadc_pclk_en = (localVal & 0x00002000) >> 13;
    *pwm_pclk_en = (localVal & 0x00001000) >> 12;
    *i2c_pclk_en = (localVal & 0x00000800) >> 11;
    *bt_pclk_en = (localVal & 0x00000400) >> 10;
    *ssi1_pclk_en = (localVal & 0x00000200) >> 9;
    *ssi0_pclk_en = (localVal & 0x00000100) >> 8;
    *kbs_pclk_en = (localVal & 0x00000080) >> 7;
    *qdec_pclk_en = (localVal & 0x00000040) >> 6;
    *uart1_pclk_en = (localVal & 0x00000020) >> 5;
    *uart0_pclk_en = (localVal & 0x00000010) >> 4;
    *timer_pclk_en = (localVal & 0x00000008) >> 3;
    *gpio_pclk_en = (localVal & 0x00000004) >> 2;
    *rtc_pclk_en = (localVal & 0x00000002) >> 1;
    *wdt_pclk_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cpr_ctlapbclken_grctl__ssi2_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CTLAPBCLKEN_GRCTL_REG;
    return ((localVal & 0x00008000) >> 15);
}

__INLINE void cpr_ctlapbclken_grctl__ssi2_pclk_en__setf(uint8_t ssi2_pclk_en)
{
    ASSERT_ERR(((ssi2_pclk_en << 15) & ~0x00008000) == 0);
    CPR_CTLAPBCLKEN_GRCTL_REG = (CPR_CTLAPBCLKEN_GRCTL_REG & ~0x00008000) | ((ssi2_pclk_en << 15) | ((uint32_t)0x8000 << 16));
}

__INLINE uint8_t cpr_ctlapbclken_grctl__sim_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CTLAPBCLKEN_GRCTL_REG;
    return ((localVal & 0x00004000) >> 14);
}

__INLINE void cpr_ctlapbclken_grctl__sim_pclk_en__setf(uint8_t sim_pclk_en)
{
    ASSERT_ERR(((sim_pclk_en << 14) & ~0x00004000) == 0);
    CPR_CTLAPBCLKEN_GRCTL_REG = (CPR_CTLAPBCLKEN_GRCTL_REG & ~0x00004000) | ((sim_pclk_en << 14) | ((uint32_t)0x4000 << 16));
}

__INLINE uint8_t cpr_ctlapbclken_grctl__gpadc_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CTLAPBCLKEN_GRCTL_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE void cpr_ctlapbclken_grctl__gpadc_pclk_en__setf(uint8_t gpadc_pclk_en)
{
    ASSERT_ERR(((gpadc_pclk_en << 13) & ~0x00002000) == 0);
    CPR_CTLAPBCLKEN_GRCTL_REG = (CPR_CTLAPBCLKEN_GRCTL_REG & ~0x00002000) | ((gpadc_pclk_en << 13) | ((uint32_t)0x2000 << 16));
}

__INLINE uint8_t cpr_ctlapbclken_grctl__pwm_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CTLAPBCLKEN_GRCTL_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void cpr_ctlapbclken_grctl__pwm_pclk_en__setf(uint8_t pwm_pclk_en)
{
    ASSERT_ERR(((pwm_pclk_en << 12) & ~0x00001000) == 0);
    CPR_CTLAPBCLKEN_GRCTL_REG = (CPR_CTLAPBCLKEN_GRCTL_REG & ~0x00001000) | ((pwm_pclk_en << 12) | ((uint32_t)0x1000 << 16));
}

__INLINE uint8_t cpr_ctlapbclken_grctl__i2c_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CTLAPBCLKEN_GRCTL_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE void cpr_ctlapbclken_grctl__i2c_pclk_en__setf(uint8_t i2c_pclk_en)
{
    ASSERT_ERR(((i2c_pclk_en << 11) & ~0x00000800) == 0);
    CPR_CTLAPBCLKEN_GRCTL_REG = (CPR_CTLAPBCLKEN_GRCTL_REG & ~0x00000800) | ((i2c_pclk_en << 11) | ((uint32_t)0x800 << 16));
}

__INLINE uint8_t cpr_ctlapbclken_grctl__bt_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CTLAPBCLKEN_GRCTL_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE void cpr_ctlapbclken_grctl__bt_pclk_en__setf(uint8_t bt_pclk_en)
{
    ASSERT_ERR(((bt_pclk_en << 10) & ~0x00000400) == 0);
    CPR_CTLAPBCLKEN_GRCTL_REG = (CPR_CTLAPBCLKEN_GRCTL_REG & ~0x00000400) | ((bt_pclk_en << 10) | ((uint32_t)0x400 << 16));
}

__INLINE uint8_t cpr_ctlapbclken_grctl__ssi1_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CTLAPBCLKEN_GRCTL_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE void cpr_ctlapbclken_grctl__ssi1_pclk_en__setf(uint8_t ssi1_pclk_en)
{
    ASSERT_ERR(((ssi1_pclk_en << 9) & ~0x00000200) == 0);
    CPR_CTLAPBCLKEN_GRCTL_REG = (CPR_CTLAPBCLKEN_GRCTL_REG & ~0x00000200) | ((ssi1_pclk_en << 9) | ((uint32_t)0x200 << 16));
}

__INLINE uint8_t cpr_ctlapbclken_grctl__ssi0_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CTLAPBCLKEN_GRCTL_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE void cpr_ctlapbclken_grctl__ssi0_pclk_en__setf(uint8_t ssi0_pclk_en)
{
    ASSERT_ERR(((ssi0_pclk_en << 8) & ~0x00000100) == 0);
    CPR_CTLAPBCLKEN_GRCTL_REG = (CPR_CTLAPBCLKEN_GRCTL_REG & ~0x00000100) | ((ssi0_pclk_en << 8) | ((uint32_t)0x100 << 16));
}

__INLINE uint8_t cpr_ctlapbclken_grctl__kbs_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CTLAPBCLKEN_GRCTL_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void cpr_ctlapbclken_grctl__kbs_pclk_en__setf(uint8_t kbs_pclk_en)
{
    ASSERT_ERR(((kbs_pclk_en << 7) & ~0x00000080) == 0);
    CPR_CTLAPBCLKEN_GRCTL_REG = (CPR_CTLAPBCLKEN_GRCTL_REG & ~0x00000080) | ((kbs_pclk_en << 7) | ((uint32_t)0x80 << 16));
}

__INLINE uint8_t cpr_ctlapbclken_grctl__qdec_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CTLAPBCLKEN_GRCTL_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void cpr_ctlapbclken_grctl__qdec_pclk_en__setf(uint8_t qdec_pclk_en)
{
    ASSERT_ERR(((qdec_pclk_en << 6) & ~0x00000040) == 0);
    CPR_CTLAPBCLKEN_GRCTL_REG = (CPR_CTLAPBCLKEN_GRCTL_REG & ~0x00000040) | ((qdec_pclk_en << 6) | ((uint32_t)0x40 << 16));
}

__INLINE uint8_t cpr_ctlapbclken_grctl__uart1_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CTLAPBCLKEN_GRCTL_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void cpr_ctlapbclken_grctl__uart1_pclk_en__setf(uint8_t uart1_pclk_en)
{
    ASSERT_ERR(((uart1_pclk_en << 5) & ~0x00000020) == 0);
    CPR_CTLAPBCLKEN_GRCTL_REG = (CPR_CTLAPBCLKEN_GRCTL_REG & ~0x00000020) | ((uart1_pclk_en << 5) | ((uint32_t)0x20 << 16));
}

__INLINE uint8_t cpr_ctlapbclken_grctl__uart0_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CTLAPBCLKEN_GRCTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_ctlapbclken_grctl__uart0_pclk_en__setf(uint8_t uart0_pclk_en)
{
    ASSERT_ERR(((uart0_pclk_en << 4) & ~0x00000010) == 0);
    CPR_CTLAPBCLKEN_GRCTL_REG = (CPR_CTLAPBCLKEN_GRCTL_REG & ~0x00000010) | ((uart0_pclk_en << 4) | ((uint32_t)0x10 << 16));
}

__INLINE uint8_t cpr_ctlapbclken_grctl__timer_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CTLAPBCLKEN_GRCTL_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cpr_ctlapbclken_grctl__timer_pclk_en__setf(uint8_t timer_pclk_en)
{
    ASSERT_ERR(((timer_pclk_en << 3) & ~0x00000008) == 0);
    CPR_CTLAPBCLKEN_GRCTL_REG = (CPR_CTLAPBCLKEN_GRCTL_REG & ~0x00000008) | ((timer_pclk_en << 3) | ((uint32_t)0x8 << 16));
}

__INLINE uint8_t cpr_ctlapbclken_grctl__gpio_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CTLAPBCLKEN_GRCTL_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cpr_ctlapbclken_grctl__gpio_pclk_en__setf(uint8_t gpio_pclk_en)
{
    ASSERT_ERR(((gpio_pclk_en << 2) & ~0x00000004) == 0);
    CPR_CTLAPBCLKEN_GRCTL_REG = (CPR_CTLAPBCLKEN_GRCTL_REG & ~0x00000004) | ((gpio_pclk_en << 2) | ((uint32_t)0x4 << 16));
}

__INLINE uint8_t cpr_ctlapbclken_grctl__rtc_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CTLAPBCLKEN_GRCTL_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cpr_ctlapbclken_grctl__rtc_pclk_en__setf(uint8_t rtc_pclk_en)
{
    ASSERT_ERR(((rtc_pclk_en << 1) & ~0x00000002) == 0);
    CPR_CTLAPBCLKEN_GRCTL_REG = (CPR_CTLAPBCLKEN_GRCTL_REG & ~0x00000002) | ((rtc_pclk_en << 1) | ((uint32_t)0x2 << 16));
}

__INLINE uint8_t cpr_ctlapbclken_grctl__wdt_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CTLAPBCLKEN_GRCTL_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_ctlapbclken_grctl__wdt_pclk_en__setf(uint8_t wdt_pclk_en)
{
    ASSERT_ERR(((wdt_pclk_en << 0) & ~0x00000001) == 0);
    CPR_CTLAPBCLKEN_GRCTL_REG = (CPR_CTLAPBCLKEN_GRCTL_REG & ~0x00000001) | ((wdt_pclk_en << 0) | ((uint32_t)0x1 << 16));
}

/**
 * @brief CPR_OTHERCLKEN_GRCTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     03           KBS_CLK_EN   0
 *     02         BT32K_CLK_EN   0
 *     00          GPIO_CLK_EN   0
 * </pre>
 */
#define CPR_OTHERCLKEN_GRCTL_REG    (*(volatile uint32_t *)(0x40000074))
#define CPR_OTHERCLKEN_GRCTL_ADDR   0x40000074
#define CPR_OTHERCLKEN_GRCTL_OFFSET 0x00000074

__INLINE uint32_t cpr_otherclken_grctl_get(void)
{
    return CPR_OTHERCLKEN_GRCTL_REG;
}

__INLINE void cpr_otherclken_grctl_set(uint32_t value)
{
    CPR_OTHERCLKEN_GRCTL_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define KBS_CLK_EN_BIT      0x00000008
#define KBS_CLK_EN_POS      3
#define BT32K_CLK_EN_BIT    0x00000004
#define BT32K_CLK_EN_POS    2
#define GPIO_CLK_EN_BIT     0x00000001
#define GPIO_CLK_EN_POS     0

#define KBS_CLK_EN_RST      0x0
#define BT32K_CLK_EN_RST    0x0
#define GPIO_CLK_EN_RST     0x0

__INLINE void cpr_otherclken_grctl_pack(uint8_t kbs_clk_en, uint8_t bt32k_clk_en, uint8_t gpio_clk_en)
{
    ASSERT_ERR(((kbs_clk_en << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((bt32k_clk_en << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((gpio_clk_en << 0) & ~0x00000001) == 0);
    CPR_OTHERCLKEN_GRCTL_REG =  ((kbs_clk_en << 3) | ((uint32_t)0x8 << 16)) | ((bt32k_clk_en << 2) | ((uint32_t)0x4 << 16)) | ((gpio_clk_en << 0) | ((uint32_t)0x1 << 16));
}

__INLINE void cpr_otherclken_grctl_unpack(uint8_t* kbs_clk_en, uint8_t* bt32k_clk_en, uint8_t* gpio_clk_en)
{
    uint32_t localVal = CPR_OTHERCLKEN_GRCTL_REG;

    *kbs_clk_en = (localVal & 0x00000008) >> 3;
    *bt32k_clk_en = (localVal & 0x00000004) >> 2;
    *gpio_clk_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cpr_otherclken_grctl__kbs_clk_en__getf(void)
{
    uint32_t localVal = CPR_OTHERCLKEN_GRCTL_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cpr_otherclken_grctl__kbs_clk_en__setf(uint8_t kbs_clk_en)
{
    ASSERT_ERR(((kbs_clk_en << 3) & ~0x00000008) == 0);
    CPR_OTHERCLKEN_GRCTL_REG = (CPR_OTHERCLKEN_GRCTL_REG & ~0x00000008) | ((kbs_clk_en << 3) | ((uint32_t)0x8 << 16));
}

__INLINE uint8_t cpr_otherclken_grctl__bt32k_clk_en__getf(void)
{
    uint32_t localVal = CPR_OTHERCLKEN_GRCTL_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cpr_otherclken_grctl__bt32k_clk_en__setf(uint8_t bt32k_clk_en)
{
    ASSERT_ERR(((bt32k_clk_en << 2) & ~0x00000004) == 0);
    CPR_OTHERCLKEN_GRCTL_REG = (CPR_OTHERCLKEN_GRCTL_REG & ~0x00000004) | ((bt32k_clk_en << 2) | ((uint32_t)0x4 << 16));
}

__INLINE uint8_t cpr_otherclken_grctl__gpio_clk_en__getf(void)
{
    uint32_t localVal = CPR_OTHERCLKEN_GRCTL_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_otherclken_grctl__gpio_clk_en__setf(uint8_t gpio_clk_en)
{
    ASSERT_ERR(((gpio_clk_en << 0) & ~0x00000001) == 0);
    CPR_OTHERCLKEN_GRCTL_REG = (CPR_OTHERCLKEN_GRCTL_REG & ~0x00000001) | ((gpio_clk_en << 0) | ((uint32_t)0x1 << 16));
}

/**
 * @brief CPR_I2C_CLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04           I2C_CLK_EN   0
 *  03:00          I2C_CLK_DIV   0x0
 * </pre>
 */
#define CPR_I2C_CLK_CTL_REG    (*(volatile uint32_t *)(0x40000078))
#define CPR_I2C_CLK_CTL_ADDR   0x40000078
#define CPR_I2C_CLK_CTL_OFFSET 0x00000078

__INLINE uint32_t cpr_i2c_clk_ctl_get(void)
{
    return CPR_I2C_CLK_CTL_REG;
}

__INLINE void cpr_i2c_clk_ctl_set(uint32_t value)
{
    CPR_I2C_CLK_CTL_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define I2C_CLK_EN_BIT     0x00000010
#define I2C_CLK_EN_POS     4
#define I2C_CLK_DIV_MASK   0x0000000F
#define I2C_CLK_DIV_LSB    0
#define I2C_CLK_DIV_WIDTH  0x00000004

#define I2C_CLK_EN_RST     0x0
#define I2C_CLK_DIV_RST    0x0

__INLINE void cpr_i2c_clk_ctl_pack(uint8_t i2c_clk_en, uint8_t i2c_clk_div)
{
    ASSERT_ERR(((i2c_clk_en << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((i2c_clk_div << 0) & ~0x0000000F) == 0);
    CPR_I2C_CLK_CTL_REG =  ((i2c_clk_en << 4) | ((uint32_t)0x10 << 16)) | ((i2c_clk_div << 0) | ((uint32_t)0xF << 16));
}

__INLINE void cpr_i2c_clk_ctl_unpack(uint8_t* i2c_clk_en, uint8_t* i2c_clk_div)
{
    uint32_t localVal = CPR_I2C_CLK_CTL_REG;

    *i2c_clk_en = (localVal & 0x00000010) >> 4;
    *i2c_clk_div = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cpr_i2c_clk_ctl__i2c_clk_en__getf(void)
{
    uint32_t localVal = CPR_I2C_CLK_CTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_i2c_clk_ctl__i2c_clk_en__setf(uint8_t i2c_clk_en)
{
    ASSERT_ERR(((i2c_clk_en << 4) & ~0x00000010) == 0);
    CPR_I2C_CLK_CTL_REG = (CPR_I2C_CLK_CTL_REG & ~0x00000010) | ((i2c_clk_en << 4) | ((uint32_t)0x10 << 16));
}

__INLINE uint8_t cpr_i2c_clk_ctl__i2c_clk_div__getf(void)
{
    uint32_t localVal = CPR_I2C_CLK_CTL_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cpr_i2c_clk_ctl__i2c_clk_div__setf(uint8_t i2c_clk_div)
{
    ASSERT_ERR(((i2c_clk_div << 0) & ~0x0000000F) == 0);
    CPR_I2C_CLK_CTL_REG = (CPR_I2C_CLK_CTL_REG & ~0x0000000F) | ((i2c_clk_div << 0) | ((uint32_t)0xF << 16));
}

/**
 * @brief CPR_INT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     10    CDBGPWRUPREQ_INTR   0
 * </pre>
 */
#define CPR_INT_REG    (*(volatile uint32_t *)(0x400000A0))
#define CPR_INT_ADDR   0x400000A0
#define CPR_INT_OFFSET 0x000000A0

__INLINE uint32_t cpr_int_get(void)
{
    return CPR_INT_REG;
}

__INLINE void cpr_int_set(uint32_t value)
{
    CPR_INT_REG = value;
}

// field definitions
#define CDBGPWRUPREQ_INTR_BIT    0x00000400
#define CDBGPWRUPREQ_INTR_POS    10

#define CDBGPWRUPREQ_INTR_RST    0x0

__INLINE uint8_t cpr_int__cdbgpwrupreq_intr__getf(void)
{
    uint32_t localVal = CPR_INT_REG;
    ASSERT_ERR((localVal & ~0x00000400) == 0);
    return (localVal >> 10);
}

__INLINE void cpr_int__cdbgpwrupreq_intr__setf(uint8_t cdbgpwrupreq_intr)
{
    ASSERT_ERR(((cdbgpwrupreq_intr << 10) & ~0x00000400) == 0);
    CPR_INT_REG = cdbgpwrupreq_intr << 10;
}

/**
 * @brief CPR_INT_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     10   CDBGPWRUPREQ_INTR_EN   0
 * </pre>
 */
#define CPR_INT_EN_REG    (*(volatile uint32_t *)(0x400000A4))
#define CPR_INT_EN_ADDR   0x400000A4
#define CPR_INT_EN_OFFSET 0x000000A4

__INLINE uint32_t cpr_int_en_get(void)
{
    return CPR_INT_EN_REG;
}

__INLINE void cpr_int_en_set(uint32_t value)
{
    CPR_INT_EN_REG = value;
}

// field definitions
#define CDBGPWRUPREQ_INTR_EN_BIT    0x00000400
#define CDBGPWRUPREQ_INTR_EN_POS    10

#define CDBGPWRUPREQ_INTR_EN_RST    0x0

__INLINE uint8_t cpr_int_en__cdbgpwrupreq_intr_en__getf(void)
{
    uint32_t localVal = CPR_INT_EN_REG;
    ASSERT_ERR((localVal & ~0x00000400) == 0);
    return (localVal >> 10);
}

__INLINE void cpr_int_en__cdbgpwrupreq_intr_en__setf(uint8_t cdbgpwrupreq_intr_en)
{
    ASSERT_ERR(((cdbgpwrupreq_intr_en << 10) & ~0x00000400) == 0);
    CPR_INT_EN_REG = cdbgpwrupreq_intr_en << 10;
}

/**
 * @brief CPR_INT_RAW register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     10   CDBGPWRUPREQ_INTR_RAW   0
 * </pre>
 */
#define CPR_INT_RAW_REG    (*(volatile uint32_t *)(0x400000A8))
#define CPR_INT_RAW_ADDR   0x400000A8
#define CPR_INT_RAW_OFFSET 0x000000A8

__INLINE uint32_t cpr_int_raw_get(void)
{
    return CPR_INT_RAW_REG;
}

__INLINE void cpr_int_raw_set(uint32_t value)
{
    CPR_INT_RAW_REG = value;
}

// field definitions
#define CDBGPWRUPREQ_INTR_RAW_BIT    0x00000400
#define CDBGPWRUPREQ_INTR_RAW_POS    10

#define CDBGPWRUPREQ_INTR_RAW_RST    0x0

__INLINE uint8_t cpr_int_raw__cdbgpwrupreq_intr_raw__getf(void)
{
    uint32_t localVal = CPR_INT_RAW_REG;
    ASSERT_ERR((localVal & ~0x00000400) == 0);
    return (localVal >> 10);
}

/**
 * @brief CPR_GPIO_FUN_SEL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  28:24        GPIO_FUN_SEL3   0x0
 *  20:16        GPIO_FUN_SEL2   0x0
 *  12:08        GPIO_FUN_SEL1   0x0
 *  04:00        GPIO_FUN_SEL0   0x0
 * </pre>
 */
#define CPR_GPIO_FUN_SEL_REG(i)    (* ((volatile uint32_t *)(0x400000C0 + i*CPR_REG_SIZE)) )
#define CPR_GPIO_FUN_SEL_ADDR(i)   (0x400000C0 + i*CPR_REG_SIZE)
#define CPR_GPIO_FUN_SEL_OFFSET 0x000000C0

__INLINE uint32_t cpr_gpio_fun_sel_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 7);
    return CPR_GPIO_FUN_SEL_REG(reg_idx);
}

__INLINE void cpr_gpio_fun_sel_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 7);
    CPR_GPIO_FUN_SEL_REG(reg_idx) = value;
}

// field definitions
#define GPIO_FUN_SEL3_MASK   0x1F000000
#define GPIO_FUN_SEL3_LSB    24
#define GPIO_FUN_SEL3_WIDTH  0x00000005
#define GPIO_FUN_SEL2_MASK   0x001F0000
#define GPIO_FUN_SEL2_LSB    16
#define GPIO_FUN_SEL2_WIDTH  0x00000005
#define GPIO_FUN_SEL1_MASK   0x00001F00
#define GPIO_FUN_SEL1_LSB    8
#define GPIO_FUN_SEL1_WIDTH  0x00000005
#define GPIO_FUN_SEL0_MASK   0x0000001F
#define GPIO_FUN_SEL0_LSB    0
#define GPIO_FUN_SEL0_WIDTH  0x00000005

#define GPIO_FUN_SEL3_RST    0x0
#define GPIO_FUN_SEL2_RST    0x0
#define GPIO_FUN_SEL1_RST    0x0
#define GPIO_FUN_SEL0_RST    0x0

__INLINE void cpr_gpio_fun_sel_pack(uint32_t reg_idx, uint8_t gpio_fun_sel3, uint8_t gpio_fun_sel2, uint8_t gpio_fun_sel1, uint8_t gpio_fun_sel0)
{
    ASSERT_ERR(reg_idx <= 7);
    ASSERT_ERR(((gpio_fun_sel3 << 24) & ~0x1F000000) == 0);
    ASSERT_ERR(((gpio_fun_sel2 << 16) & ~0x001F0000) == 0);
    ASSERT_ERR(((gpio_fun_sel1 << 8) & ~0x00001F00) == 0);
    ASSERT_ERR(((gpio_fun_sel0 << 0) & ~0x0000001F) == 0);
    CPR_GPIO_FUN_SEL_REG(reg_idx) =  (gpio_fun_sel3 << 24) | (gpio_fun_sel2 << 16) | (gpio_fun_sel1 << 8) | (gpio_fun_sel0 << 0);
}

__INLINE void cpr_gpio_fun_sel_unpack(uint32_t reg_idx, uint8_t* gpio_fun_sel3, uint8_t* gpio_fun_sel2, uint8_t* gpio_fun_sel1, uint8_t* gpio_fun_sel0)
{
    ASSERT_ERR(reg_idx <= 7);
    uint32_t localVal = CPR_GPIO_FUN_SEL_REG(reg_idx);

    *gpio_fun_sel3 = (localVal & 0x1F000000) >> 24;
    *gpio_fun_sel2 = (localVal & 0x001F0000) >> 16;
    *gpio_fun_sel1 = (localVal & 0x00001F00) >> 8;
    *gpio_fun_sel0 = (localVal & 0x0000001F) >> 0;
}

__INLINE uint8_t cpr_gpio_fun_sel__gpio_fun_sel3__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 7);
    uint32_t localVal = CPR_GPIO_FUN_SEL_REG(reg_idx);
    return ((localVal & 0x1F000000) >> 24);
}

__INLINE void cpr_gpio_fun_sel__gpio_fun_sel3__setf(uint32_t reg_idx, uint8_t gpio_fun_sel3)
{
    ASSERT_ERR(reg_idx <= 7);
    ASSERT_ERR(((gpio_fun_sel3 << 24) & ~0x1F000000) == 0);
    CPR_GPIO_FUN_SEL_REG(reg_idx) = (CPR_GPIO_FUN_SEL_REG(reg_idx) & ~0x1F000000) | (gpio_fun_sel3 << 24);
}

__INLINE uint8_t cpr_gpio_fun_sel__gpio_fun_sel2__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 7);
    uint32_t localVal = CPR_GPIO_FUN_SEL_REG(reg_idx);
    return ((localVal & 0x001F0000) >> 16);
}

__INLINE void cpr_gpio_fun_sel__gpio_fun_sel2__setf(uint32_t reg_idx, uint8_t gpio_fun_sel2)
{
    ASSERT_ERR(reg_idx <= 7);
    ASSERT_ERR(((gpio_fun_sel2 << 16) & ~0x001F0000) == 0);
    CPR_GPIO_FUN_SEL_REG(reg_idx) = (CPR_GPIO_FUN_SEL_REG(reg_idx) & ~0x001F0000) | (gpio_fun_sel2 << 16);
}

__INLINE uint8_t cpr_gpio_fun_sel__gpio_fun_sel1__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 7);
    uint32_t localVal = CPR_GPIO_FUN_SEL_REG(reg_idx);
    return ((localVal & 0x00001F00) >> 8);
}

__INLINE void cpr_gpio_fun_sel__gpio_fun_sel1__setf(uint32_t reg_idx, uint8_t gpio_fun_sel1)
{
    ASSERT_ERR(reg_idx <= 7);
    ASSERT_ERR(((gpio_fun_sel1 << 8) & ~0x00001F00) == 0);
    CPR_GPIO_FUN_SEL_REG(reg_idx) = (CPR_GPIO_FUN_SEL_REG(reg_idx) & ~0x00001F00) | (gpio_fun_sel1 << 8);
}

__INLINE uint8_t cpr_gpio_fun_sel__gpio_fun_sel0__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 7);
    uint32_t localVal = CPR_GPIO_FUN_SEL_REG(reg_idx);
    return ((localVal & 0x0000001F) >> 0);
}

__INLINE void cpr_gpio_fun_sel__gpio_fun_sel0__setf(uint32_t reg_idx, uint8_t gpio_fun_sel0)
{
    ASSERT_ERR(reg_idx <= 7);
    ASSERT_ERR(((gpio_fun_sel0 << 0) & ~0x0000001F) == 0);
    CPR_GPIO_FUN_SEL_REG(reg_idx) = (CPR_GPIO_FUN_SEL_REG(reg_idx) & ~0x0000001F) | (gpio_fun_sel0 << 0);
}

/**
 * @brief CPR_RSTCTL_CTLAPB_SW register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     12           GPADC_RSTN   0
 *     11             PWM_RSTN   0
 *     10            QDEC_RSTN   0
 *     09             KBS_RSTN   0
 *     08         CTL_APB_RSTN   0
 *     07        TIMER_PRESETN   0
 *     06          TIMER3_RSTN   0
 *     05          TIMER2_RSTN   0
 *     04          TIMER1_RSTN   0
 *     03          TIMER0_RSTN   0
 *     02             WDT_RSTN   0
 *     00            GPIO_RSTN   0
 * </pre>
 */
#define CPR_RSTCTL_CTLAPB_SW_REG    (*(volatile uint32_t *)(0x40000100))
#define CPR_RSTCTL_CTLAPB_SW_ADDR   0x40000100
#define CPR_RSTCTL_CTLAPB_SW_OFFSET 0x00000100

__INLINE uint32_t cpr_rstctl_ctlapb_sw_get(void)
{
    return CPR_RSTCTL_CTLAPB_SW_REG;
}

__INLINE void cpr_rstctl_ctlapb_sw_set(uint32_t value)
{
    CPR_RSTCTL_CTLAPB_SW_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define GPADC_RSTN_BIT       0x00001000
#define GPADC_RSTN_POS       12
#define PWM_RSTN_BIT         0x00000800
#define PWM_RSTN_POS         11
#define QDEC_RSTN_BIT        0x00000400
#define QDEC_RSTN_POS        10
#define KBS_RSTN_BIT         0x00000200
#define KBS_RSTN_POS         9
#define CTL_APB_RSTN_BIT     0x00000100
#define CTL_APB_RSTN_POS     8
#define TIMER_PRESETN_BIT    0x00000080
#define TIMER_PRESETN_POS    7
#define TIMER3_RSTN_BIT      0x00000040
#define TIMER3_RSTN_POS      6
#define TIMER2_RSTN_BIT      0x00000020
#define TIMER2_RSTN_POS      5
#define TIMER1_RSTN_BIT      0x00000010
#define TIMER1_RSTN_POS      4
#define TIMER0_RSTN_BIT      0x00000008
#define TIMER0_RSTN_POS      3
#define WDT_RSTN_BIT         0x00000004
#define WDT_RSTN_POS         2
#define GPIO_RSTN_BIT        0x00000001
#define GPIO_RSTN_POS        0

#define GPADC_RSTN_RST       0x0
#define PWM_RSTN_RST         0x0
#define QDEC_RSTN_RST        0x0
#define KBS_RSTN_RST         0x0
#define CTL_APB_RSTN_RST     0x0
#define TIMER_PRESETN_RST    0x0
#define TIMER3_RSTN_RST      0x0
#define TIMER2_RSTN_RST      0x0
#define TIMER1_RSTN_RST      0x0
#define TIMER0_RSTN_RST      0x0
#define WDT_RSTN_RST         0x0
#define GPIO_RSTN_RST        0x0

__INLINE void cpr_rstctl_ctlapb_sw_pack(uint8_t gpadc_rstn, uint8_t pwm_rstn, uint8_t qdec_rstn, uint8_t kbs_rstn, uint8_t ctl_apb_rstn, uint8_t timer_presetn, uint8_t timer3_rstn, uint8_t timer2_rstn, uint8_t timer1_rstn, uint8_t timer0_rstn, uint8_t wdt_rstn, uint8_t gpio_rstn)
{
    ASSERT_ERR(((gpadc_rstn << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((pwm_rstn << 11) & ~0x00000800) == 0);
    ASSERT_ERR(((qdec_rstn << 10) & ~0x00000400) == 0);
    ASSERT_ERR(((kbs_rstn << 9) & ~0x00000200) == 0);
    ASSERT_ERR(((ctl_apb_rstn << 8) & ~0x00000100) == 0);
    ASSERT_ERR(((timer_presetn << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((timer3_rstn << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((timer2_rstn << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((timer1_rstn << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((timer0_rstn << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((wdt_rstn << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((gpio_rstn << 0) & ~0x00000001) == 0);
    CPR_RSTCTL_CTLAPB_SW_REG =  ((gpadc_rstn << 12) | ((uint32_t)0x1000 << 16)) | ((pwm_rstn << 11) | ((uint32_t)0x800 << 16)) | ((qdec_rstn << 10) | ((uint32_t)0x400 << 16)) | ((kbs_rstn << 9) | ((uint32_t)0x200 << 16)) | ((ctl_apb_rstn << 8) | ((uint32_t)0x100 << 16)) | ((timer_presetn << 7) | ((uint32_t)0x80 << 16)) | ((timer3_rstn << 6) | ((uint32_t)0x40 << 16)) | ((timer2_rstn << 5) | ((uint32_t)0x20 << 16)) | ((timer1_rstn << 4) | ((uint32_t)0x10 << 16)) | ((timer0_rstn << 3) | ((uint32_t)0x8 << 16)) | ((wdt_rstn << 2) | ((uint32_t)0x4 << 16)) | ((gpio_rstn << 0) | ((uint32_t)0x1 << 16));
}

__INLINE void cpr_rstctl_ctlapb_sw_unpack(uint8_t* gpadc_rstn, uint8_t* pwm_rstn, uint8_t* qdec_rstn, uint8_t* kbs_rstn, uint8_t* ctl_apb_rstn, uint8_t* timer_presetn, uint8_t* timer3_rstn, uint8_t* timer2_rstn, uint8_t* timer1_rstn, uint8_t* timer0_rstn, uint8_t* wdt_rstn, uint8_t* gpio_rstn)
{
    uint32_t localVal = CPR_RSTCTL_CTLAPB_SW_REG;

    *gpadc_rstn = (localVal & 0x00001000) >> 12;
    *pwm_rstn = (localVal & 0x00000800) >> 11;
    *qdec_rstn = (localVal & 0x00000400) >> 10;
    *kbs_rstn = (localVal & 0x00000200) >> 9;
    *ctl_apb_rstn = (localVal & 0x00000100) >> 8;
    *timer_presetn = (localVal & 0x00000080) >> 7;
    *timer3_rstn = (localVal & 0x00000040) >> 6;
    *timer2_rstn = (localVal & 0x00000020) >> 5;
    *timer1_rstn = (localVal & 0x00000010) >> 4;
    *timer0_rstn = (localVal & 0x00000008) >> 3;
    *wdt_rstn = (localVal & 0x00000004) >> 2;
    *gpio_rstn = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cpr_rstctl_ctlapb_sw__gpadc_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_CTLAPB_SW_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void cpr_rstctl_ctlapb_sw__gpadc_rstn__setf(uint8_t gpadc_rstn)
{
    ASSERT_ERR(((gpadc_rstn << 12) & ~0x00001000) == 0);
    CPR_RSTCTL_CTLAPB_SW_REG = (CPR_RSTCTL_CTLAPB_SW_REG & ~0x00001000) | ((gpadc_rstn << 12) | ((uint32_t)0x1000 << 16));
}

__INLINE uint8_t cpr_rstctl_ctlapb_sw__pwm_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_CTLAPB_SW_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE void cpr_rstctl_ctlapb_sw__pwm_rstn__setf(uint8_t pwm_rstn)
{
    ASSERT_ERR(((pwm_rstn << 11) & ~0x00000800) == 0);
    CPR_RSTCTL_CTLAPB_SW_REG = (CPR_RSTCTL_CTLAPB_SW_REG & ~0x00000800) | ((pwm_rstn << 11) | ((uint32_t)0x800 << 16));
}

__INLINE uint8_t cpr_rstctl_ctlapb_sw__qdec_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_CTLAPB_SW_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE void cpr_rstctl_ctlapb_sw__qdec_rstn__setf(uint8_t qdec_rstn)
{
    ASSERT_ERR(((qdec_rstn << 10) & ~0x00000400) == 0);
    CPR_RSTCTL_CTLAPB_SW_REG = (CPR_RSTCTL_CTLAPB_SW_REG & ~0x00000400) | ((qdec_rstn << 10) | ((uint32_t)0x400 << 16));
}

__INLINE uint8_t cpr_rstctl_ctlapb_sw__kbs_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_CTLAPB_SW_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE void cpr_rstctl_ctlapb_sw__kbs_rstn__setf(uint8_t kbs_rstn)
{
    ASSERT_ERR(((kbs_rstn << 9) & ~0x00000200) == 0);
    CPR_RSTCTL_CTLAPB_SW_REG = (CPR_RSTCTL_CTLAPB_SW_REG & ~0x00000200) | ((kbs_rstn << 9) | ((uint32_t)0x200 << 16));
}

__INLINE uint8_t cpr_rstctl_ctlapb_sw__ctl_apb_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_CTLAPB_SW_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE void cpr_rstctl_ctlapb_sw__ctl_apb_rstn__setf(uint8_t ctl_apb_rstn)
{
    ASSERT_ERR(((ctl_apb_rstn << 8) & ~0x00000100) == 0);
    CPR_RSTCTL_CTLAPB_SW_REG = (CPR_RSTCTL_CTLAPB_SW_REG & ~0x00000100) | ((ctl_apb_rstn << 8) | ((uint32_t)0x100 << 16));
}

__INLINE uint8_t cpr_rstctl_ctlapb_sw__timer_presetn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_CTLAPB_SW_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void cpr_rstctl_ctlapb_sw__timer_presetn__setf(uint8_t timer_presetn)
{
    ASSERT_ERR(((timer_presetn << 7) & ~0x00000080) == 0);
    CPR_RSTCTL_CTLAPB_SW_REG = (CPR_RSTCTL_CTLAPB_SW_REG & ~0x00000080) | ((timer_presetn << 7) | ((uint32_t)0x80 << 16));
}

__INLINE uint8_t cpr_rstctl_ctlapb_sw__timer3_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_CTLAPB_SW_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void cpr_rstctl_ctlapb_sw__timer3_rstn__setf(uint8_t timer3_rstn)
{
    ASSERT_ERR(((timer3_rstn << 6) & ~0x00000040) == 0);
    CPR_RSTCTL_CTLAPB_SW_REG = (CPR_RSTCTL_CTLAPB_SW_REG & ~0x00000040) | ((timer3_rstn << 6) | ((uint32_t)0x40 << 16));
}

__INLINE uint8_t cpr_rstctl_ctlapb_sw__timer2_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_CTLAPB_SW_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void cpr_rstctl_ctlapb_sw__timer2_rstn__setf(uint8_t timer2_rstn)
{
    ASSERT_ERR(((timer2_rstn << 5) & ~0x00000020) == 0);
    CPR_RSTCTL_CTLAPB_SW_REG = (CPR_RSTCTL_CTLAPB_SW_REG & ~0x00000020) | ((timer2_rstn << 5) | ((uint32_t)0x20 << 16));
}

__INLINE uint8_t cpr_rstctl_ctlapb_sw__timer1_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_CTLAPB_SW_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_rstctl_ctlapb_sw__timer1_rstn__setf(uint8_t timer1_rstn)
{
    ASSERT_ERR(((timer1_rstn << 4) & ~0x00000010) == 0);
    CPR_RSTCTL_CTLAPB_SW_REG = (CPR_RSTCTL_CTLAPB_SW_REG & ~0x00000010) | ((timer1_rstn << 4) | ((uint32_t)0x10 << 16));
}

__INLINE uint8_t cpr_rstctl_ctlapb_sw__timer0_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_CTLAPB_SW_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cpr_rstctl_ctlapb_sw__timer0_rstn__setf(uint8_t timer0_rstn)
{
    ASSERT_ERR(((timer0_rstn << 3) & ~0x00000008) == 0);
    CPR_RSTCTL_CTLAPB_SW_REG = (CPR_RSTCTL_CTLAPB_SW_REG & ~0x00000008) | ((timer0_rstn << 3) | ((uint32_t)0x8 << 16));
}

__INLINE uint8_t cpr_rstctl_ctlapb_sw__wdt_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_CTLAPB_SW_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cpr_rstctl_ctlapb_sw__wdt_rstn__setf(uint8_t wdt_rstn)
{
    ASSERT_ERR(((wdt_rstn << 2) & ~0x00000004) == 0);
    CPR_RSTCTL_CTLAPB_SW_REG = (CPR_RSTCTL_CTLAPB_SW_REG & ~0x00000004) | ((wdt_rstn << 2) | ((uint32_t)0x4 << 16));
}

__INLINE uint8_t cpr_rstctl_ctlapb_sw__gpio_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_CTLAPB_SW_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_rstctl_ctlapb_sw__gpio_rstn__setf(uint8_t gpio_rstn)
{
    ASSERT_ERR(((gpio_rstn << 0) & ~0x00000001) == 0);
    CPR_RSTCTL_CTLAPB_SW_REG = (CPR_RSTCTL_CTLAPB_SW_REG & ~0x00000001) | ((gpio_rstn << 0) | ((uint32_t)0x1 << 16));
}

/**
 * @brief CPR_RSTCTL_SUBRST_SW register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     13             CAN_RSTN   0
 *     12             I2S_RSTN   0
 *     11           UART2_RSTN   0
 *     10            SSI2_RSTN   0
 *     09             SIM_RSTN   0
 *     08             AES_RSTN   0
 *     07          SHRAM0_RSTN   0
 *     06             I2C_RSTN   0
 *     05              BT_RSTN   0
 *     04            DMAS_RSTN   0
 *     03            SSI1_RSTN   0
 *     02            SSI0_RSTN   0
 *     01           UART1_RSTN   0
 *     00           UART0_RSTN   0
 * </pre>
 */
#define CPR_RSTCTL_SUBRST_SW_REG    (*(volatile uint32_t *)(0x40000104))
#define CPR_RSTCTL_SUBRST_SW_ADDR   0x40000104
#define CPR_RSTCTL_SUBRST_SW_OFFSET 0x00000104

__INLINE uint32_t cpr_rstctl_subrst_sw_get(void)
{
    return CPR_RSTCTL_SUBRST_SW_REG;
}

__INLINE void cpr_rstctl_subrst_sw_set(uint32_t value)
{
    CPR_RSTCTL_SUBRST_SW_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define CAN_RSTN_BIT       0x00002000
#define CAN_RSTN_POS       13
#define I2S_RSTN_BIT       0x00001000
#define I2S_RSTN_POS       12
#define UART2_RSTN_BIT     0x00000800
#define UART2_RSTN_POS     11
#define SSI2_RSTN_BIT      0x00000400
#define SSI2_RSTN_POS      10
#define SIM_RSTN_BIT       0x00000200
#define SIM_RSTN_POS       9
#define AES_RSTN_BIT       0x00000100
#define AES_RSTN_POS       8
#define SHRAM0_RSTN_BIT    0x00000080
#define SHRAM0_RSTN_POS    7
#define I2C_RSTN_BIT       0x00000040
#define I2C_RSTN_POS       6
#define BT_RSTN_BIT        0x00000020
#define BT_RSTN_POS        5
#define DMAS_RSTN_BIT      0x00000010
#define DMAS_RSTN_POS      4
#define SSI1_RSTN_BIT      0x00000008
#define SSI1_RSTN_POS      3
#define SSI0_RSTN_BIT      0x00000004
#define SSI0_RSTN_POS      2
#define UART1_RSTN_BIT     0x00000002
#define UART1_RSTN_POS     1
#define UART0_RSTN_BIT     0x00000001
#define UART0_RSTN_POS     0

#define CAN_RSTN_RST       0x0
#define I2S_RSTN_RST       0x0
#define UART2_RSTN_RST     0x0
#define SSI2_RSTN_RST      0x0
#define SIM_RSTN_RST       0x0
#define AES_RSTN_RST       0x0
#define SHRAM0_RSTN_RST    0x0
#define I2C_RSTN_RST       0x0
#define BT_RSTN_RST        0x0
#define DMAS_RSTN_RST      0x0
#define SSI1_RSTN_RST      0x0
#define SSI0_RSTN_RST      0x0
#define UART1_RSTN_RST     0x0
#define UART0_RSTN_RST     0x0

__INLINE void cpr_rstctl_subrst_sw_pack(uint8_t can_rstn, uint8_t i2s_rstn, uint8_t uart2_rstn, uint8_t ssi2_rstn, uint8_t sim_rstn, uint8_t aes_rstn, uint8_t shram0_rstn, uint8_t i2c_rstn, uint8_t bt_rstn, uint8_t dmas_rstn, uint8_t ssi1_rstn, uint8_t ssi0_rstn, uint8_t uart1_rstn, uint8_t uart0_rstn)
{
    ASSERT_ERR(((can_rstn << 13) & ~0x00002000) == 0);
    ASSERT_ERR(((i2s_rstn << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((uart2_rstn << 11) & ~0x00000800) == 0);
    ASSERT_ERR(((ssi2_rstn << 10) & ~0x00000400) == 0);
    ASSERT_ERR(((sim_rstn << 9) & ~0x00000200) == 0);
    ASSERT_ERR(((aes_rstn << 8) & ~0x00000100) == 0);
    ASSERT_ERR(((shram0_rstn << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((i2c_rstn << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((bt_rstn << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((dmas_rstn << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((ssi1_rstn << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((ssi0_rstn << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((uart1_rstn << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((uart0_rstn << 0) & ~0x00000001) == 0);
    CPR_RSTCTL_SUBRST_SW_REG =  ((can_rstn << 13) | ((uint32_t)0x2000 << 16)) | ((i2s_rstn << 12) | ((uint32_t)0x1000 << 16)) | ((uart2_rstn << 11) | ((uint32_t)0x800 << 16)) | ((ssi2_rstn << 10) | ((uint32_t)0x400 << 16)) | ((sim_rstn << 9) | ((uint32_t)0x200 << 16)) | ((aes_rstn << 8) | ((uint32_t)0x100 << 16)) | ((shram0_rstn << 7) | ((uint32_t)0x80 << 16)) | ((i2c_rstn << 6) | ((uint32_t)0x40 << 16)) | ((bt_rstn << 5) | ((uint32_t)0x20 << 16)) | ((dmas_rstn << 4) | ((uint32_t)0x10 << 16)) | ((ssi1_rstn << 3) | ((uint32_t)0x8 << 16)) | ((ssi0_rstn << 2) | ((uint32_t)0x4 << 16)) | ((uart1_rstn << 1) | ((uint32_t)0x2 << 16)) | ((uart0_rstn << 0) | ((uint32_t)0x1 << 16));
}

__INLINE void cpr_rstctl_subrst_sw_unpack(uint8_t* can_rstn, uint8_t* i2s_rstn, uint8_t* uart2_rstn, uint8_t* ssi2_rstn, uint8_t* sim_rstn, uint8_t* aes_rstn, uint8_t* shram0_rstn, uint8_t* i2c_rstn, uint8_t* bt_rstn, uint8_t* dmas_rstn, uint8_t* ssi1_rstn, uint8_t* ssi0_rstn, uint8_t* uart1_rstn, uint8_t* uart0_rstn)
{
    uint32_t localVal = CPR_RSTCTL_SUBRST_SW_REG;

    *can_rstn = (localVal & 0x00002000) >> 13;
    *i2s_rstn = (localVal & 0x00001000) >> 12;
    *uart2_rstn = (localVal & 0x00000800) >> 11;
    *ssi2_rstn = (localVal & 0x00000400) >> 10;
    *sim_rstn = (localVal & 0x00000200) >> 9;
    *aes_rstn = (localVal & 0x00000100) >> 8;
    *shram0_rstn = (localVal & 0x00000080) >> 7;
    *i2c_rstn = (localVal & 0x00000040) >> 6;
    *bt_rstn = (localVal & 0x00000020) >> 5;
    *dmas_rstn = (localVal & 0x00000010) >> 4;
    *ssi1_rstn = (localVal & 0x00000008) >> 3;
    *ssi0_rstn = (localVal & 0x00000004) >> 2;
    *uart1_rstn = (localVal & 0x00000002) >> 1;
    *uart0_rstn = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cpr_rstctl_subrst_sw__can_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_SUBRST_SW_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE void cpr_rstctl_subrst_sw__can_rstn__setf(uint8_t can_rstn)
{
    ASSERT_ERR(((can_rstn << 13) & ~0x00002000) == 0);
    CPR_RSTCTL_SUBRST_SW_REG = (CPR_RSTCTL_SUBRST_SW_REG & ~0x00002000) | ((can_rstn << 13) | ((uint32_t)0x2000 << 16));
}

__INLINE uint8_t cpr_rstctl_subrst_sw__i2s_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_SUBRST_SW_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void cpr_rstctl_subrst_sw__i2s_rstn__setf(uint8_t i2s_rstn)
{
    ASSERT_ERR(((i2s_rstn << 12) & ~0x00001000) == 0);
    CPR_RSTCTL_SUBRST_SW_REG = (CPR_RSTCTL_SUBRST_SW_REG & ~0x00001000) | ((i2s_rstn << 12) | ((uint32_t)0x1000 << 16));
}

__INLINE uint8_t cpr_rstctl_subrst_sw__uart2_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_SUBRST_SW_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE void cpr_rstctl_subrst_sw__uart2_rstn__setf(uint8_t uart2_rstn)
{
    ASSERT_ERR(((uart2_rstn << 11) & ~0x00000800) == 0);
    CPR_RSTCTL_SUBRST_SW_REG = (CPR_RSTCTL_SUBRST_SW_REG & ~0x00000800) | ((uart2_rstn << 11) | ((uint32_t)0x800 << 16));
}

__INLINE uint8_t cpr_rstctl_subrst_sw__ssi2_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_SUBRST_SW_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE void cpr_rstctl_subrst_sw__ssi2_rstn__setf(uint8_t ssi2_rstn)
{
    ASSERT_ERR(((ssi2_rstn << 10) & ~0x00000400) == 0);
    CPR_RSTCTL_SUBRST_SW_REG = (CPR_RSTCTL_SUBRST_SW_REG & ~0x00000400) | ((ssi2_rstn << 10) | ((uint32_t)0x400 << 16));
}

__INLINE uint8_t cpr_rstctl_subrst_sw__sim_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_SUBRST_SW_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE void cpr_rstctl_subrst_sw__sim_rstn__setf(uint8_t sim_rstn)
{
    ASSERT_ERR(((sim_rstn << 9) & ~0x00000200) == 0);
    CPR_RSTCTL_SUBRST_SW_REG = (CPR_RSTCTL_SUBRST_SW_REG & ~0x00000200) | ((sim_rstn << 9) | ((uint32_t)0x200 << 16));
}

__INLINE uint8_t cpr_rstctl_subrst_sw__aes_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_SUBRST_SW_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE void cpr_rstctl_subrst_sw__aes_rstn__setf(uint8_t aes_rstn)
{
    ASSERT_ERR(((aes_rstn << 8) & ~0x00000100) == 0);
    CPR_RSTCTL_SUBRST_SW_REG = (CPR_RSTCTL_SUBRST_SW_REG & ~0x00000100) | ((aes_rstn << 8) | ((uint32_t)0x100 << 16));
}

__INLINE uint8_t cpr_rstctl_subrst_sw__shram0_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_SUBRST_SW_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void cpr_rstctl_subrst_sw__shram0_rstn__setf(uint8_t shram0_rstn)
{
    ASSERT_ERR(((shram0_rstn << 7) & ~0x00000080) == 0);
    CPR_RSTCTL_SUBRST_SW_REG = (CPR_RSTCTL_SUBRST_SW_REG & ~0x00000080) | ((shram0_rstn << 7) | ((uint32_t)0x80 << 16));
}

__INLINE uint8_t cpr_rstctl_subrst_sw__i2c_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_SUBRST_SW_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void cpr_rstctl_subrst_sw__i2c_rstn__setf(uint8_t i2c_rstn)
{
    ASSERT_ERR(((i2c_rstn << 6) & ~0x00000040) == 0);
    CPR_RSTCTL_SUBRST_SW_REG = (CPR_RSTCTL_SUBRST_SW_REG & ~0x00000040) | ((i2c_rstn << 6) | ((uint32_t)0x40 << 16));
}

__INLINE uint8_t cpr_rstctl_subrst_sw__bt_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_SUBRST_SW_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void cpr_rstctl_subrst_sw__bt_rstn__setf(uint8_t bt_rstn)
{
    ASSERT_ERR(((bt_rstn << 5) & ~0x00000020) == 0);
    CPR_RSTCTL_SUBRST_SW_REG = (CPR_RSTCTL_SUBRST_SW_REG & ~0x00000020) | ((bt_rstn << 5) | ((uint32_t)0x20 << 16));
}

__INLINE uint8_t cpr_rstctl_subrst_sw__dmas_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_SUBRST_SW_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_rstctl_subrst_sw__dmas_rstn__setf(uint8_t dmas_rstn)
{
    ASSERT_ERR(((dmas_rstn << 4) & ~0x00000010) == 0);
    CPR_RSTCTL_SUBRST_SW_REG = (CPR_RSTCTL_SUBRST_SW_REG & ~0x00000010) | ((dmas_rstn << 4) | ((uint32_t)0x10 << 16));
}

__INLINE uint8_t cpr_rstctl_subrst_sw__ssi1_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_SUBRST_SW_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cpr_rstctl_subrst_sw__ssi1_rstn__setf(uint8_t ssi1_rstn)
{
    ASSERT_ERR(((ssi1_rstn << 3) & ~0x00000008) == 0);
    CPR_RSTCTL_SUBRST_SW_REG = (CPR_RSTCTL_SUBRST_SW_REG & ~0x00000008) | ((ssi1_rstn << 3) | ((uint32_t)0x8 << 16));
}

__INLINE uint8_t cpr_rstctl_subrst_sw__ssi0_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_SUBRST_SW_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cpr_rstctl_subrst_sw__ssi0_rstn__setf(uint8_t ssi0_rstn)
{
    ASSERT_ERR(((ssi0_rstn << 2) & ~0x00000004) == 0);
    CPR_RSTCTL_SUBRST_SW_REG = (CPR_RSTCTL_SUBRST_SW_REG & ~0x00000004) | ((ssi0_rstn << 2) | ((uint32_t)0x4 << 16));
}

__INLINE uint8_t cpr_rstctl_subrst_sw__uart1_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_SUBRST_SW_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cpr_rstctl_subrst_sw__uart1_rstn__setf(uint8_t uart1_rstn)
{
    ASSERT_ERR(((uart1_rstn << 1) & ~0x00000002) == 0);
    CPR_RSTCTL_SUBRST_SW_REG = (CPR_RSTCTL_SUBRST_SW_REG & ~0x00000002) | ((uart1_rstn << 1) | ((uint32_t)0x2 << 16));
}

__INLINE uint8_t cpr_rstctl_subrst_sw__uart0_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_SUBRST_SW_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_rstctl_subrst_sw__uart0_rstn__setf(uint8_t uart0_rstn)
{
    ASSERT_ERR(((uart0_rstn << 0) & ~0x00000001) == 0);
    CPR_RSTCTL_SUBRST_SW_REG = (CPR_RSTCTL_SUBRST_SW_REG & ~0x00000001) | ((uart0_rstn << 0) | ((uint32_t)0x1 << 16));
}

/**
 * @brief CPR_RSTCTL_M0RST_SW register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04          M0_RAM_RSTN   0
 *     03             ROM_RSTN   0
 *     02         DBG_PORESETN   0
 *     01          M0_PORESETN   0
 *     00         M0_SYSRESETN   0
 * </pre>
 */
#define CPR_RSTCTL_M0RST_SW_REG    (*(volatile uint32_t *)(0x40000108))
#define CPR_RSTCTL_M0RST_SW_ADDR   0x40000108
#define CPR_RSTCTL_M0RST_SW_OFFSET 0x00000108

__INLINE uint32_t cpr_rstctl_m0rst_sw_get(void)
{
    return CPR_RSTCTL_M0RST_SW_REG;
}

__INLINE void cpr_rstctl_m0rst_sw_set(uint32_t value)
{
    CPR_RSTCTL_M0RST_SW_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define M0_RAM_RSTN_BIT     0x00000010
#define M0_RAM_RSTN_POS     4
#define ROM_RSTN_BIT        0x00000008
#define ROM_RSTN_POS        3
#define DBG_PORESETN_BIT    0x00000004
#define DBG_PORESETN_POS    2
#define M0_PORESETN_BIT     0x00000002
#define M0_PORESETN_POS     1
#define M0_SYSRESETN_BIT    0x00000001
#define M0_SYSRESETN_POS    0

#define M0_RAM_RSTN_RST     0x0
#define ROM_RSTN_RST        0x0
#define DBG_PORESETN_RST    0x0
#define M0_PORESETN_RST     0x0
#define M0_SYSRESETN_RST    0x0

__INLINE void cpr_rstctl_m0rst_sw_pack(uint8_t m0_ram_rstn, uint8_t rom_rstn, uint8_t dbg_poresetn, uint8_t m0_poresetn, uint8_t m0_sysresetn)
{
    ASSERT_ERR(((m0_ram_rstn << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((rom_rstn << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((dbg_poresetn << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((m0_poresetn << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((m0_sysresetn << 0) & ~0x00000001) == 0);
    CPR_RSTCTL_M0RST_SW_REG =  ((m0_ram_rstn << 4) | ((uint32_t)0x10 << 16)) | ((rom_rstn << 3) | ((uint32_t)0x8 << 16)) | ((dbg_poresetn << 2) | ((uint32_t)0x4 << 16)) | ((m0_poresetn << 1) | ((uint32_t)0x2 << 16)) | ((m0_sysresetn << 0) | ((uint32_t)0x1 << 16));
}

__INLINE void cpr_rstctl_m0rst_sw_unpack(uint8_t* m0_ram_rstn, uint8_t* rom_rstn, uint8_t* dbg_poresetn, uint8_t* m0_poresetn, uint8_t* m0_sysresetn)
{
    uint32_t localVal = CPR_RSTCTL_M0RST_SW_REG;

    *m0_ram_rstn = (localVal & 0x00000010) >> 4;
    *rom_rstn = (localVal & 0x00000008) >> 3;
    *dbg_poresetn = (localVal & 0x00000004) >> 2;
    *m0_poresetn = (localVal & 0x00000002) >> 1;
    *m0_sysresetn = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cpr_rstctl_m0rst_sw__m0_ram_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_M0RST_SW_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_rstctl_m0rst_sw__m0_ram_rstn__setf(uint8_t m0_ram_rstn)
{
    ASSERT_ERR(((m0_ram_rstn << 4) & ~0x00000010) == 0);
    CPR_RSTCTL_M0RST_SW_REG = (CPR_RSTCTL_M0RST_SW_REG & ~0x00000010) | ((m0_ram_rstn << 4) | ((uint32_t)0x10 << 16));
}

__INLINE uint8_t cpr_rstctl_m0rst_sw__rom_rstn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_M0RST_SW_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cpr_rstctl_m0rst_sw__rom_rstn__setf(uint8_t rom_rstn)
{
    ASSERT_ERR(((rom_rstn << 3) & ~0x00000008) == 0);
    CPR_RSTCTL_M0RST_SW_REG = (CPR_RSTCTL_M0RST_SW_REG & ~0x00000008) | ((rom_rstn << 3) | ((uint32_t)0x8 << 16));
}

__INLINE uint8_t cpr_rstctl_m0rst_sw__dbg_poresetn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_M0RST_SW_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cpr_rstctl_m0rst_sw__dbg_poresetn__setf(uint8_t dbg_poresetn)
{
    ASSERT_ERR(((dbg_poresetn << 2) & ~0x00000004) == 0);
    CPR_RSTCTL_M0RST_SW_REG = (CPR_RSTCTL_M0RST_SW_REG & ~0x00000004) | ((dbg_poresetn << 2) | ((uint32_t)0x4 << 16));
}

__INLINE uint8_t cpr_rstctl_m0rst_sw__m0_poresetn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_M0RST_SW_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cpr_rstctl_m0rst_sw__m0_poresetn__setf(uint8_t m0_poresetn)
{
    ASSERT_ERR(((m0_poresetn << 1) & ~0x00000002) == 0);
    CPR_RSTCTL_M0RST_SW_REG = (CPR_RSTCTL_M0RST_SW_REG & ~0x00000002) | ((m0_poresetn << 1) | ((uint32_t)0x2 << 16));
}

__INLINE uint8_t cpr_rstctl_m0rst_sw__m0_sysresetn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_M0RST_SW_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_rstctl_m0rst_sw__m0_sysresetn__setf(uint8_t m0_sysresetn)
{
    ASSERT_ERR(((m0_sysresetn << 0) & ~0x00000001) == 0);
    CPR_RSTCTL_M0RST_SW_REG = (CPR_RSTCTL_M0RST_SW_REG & ~0x00000001) | ((m0_sysresetn << 0) | ((uint32_t)0x1 << 16));
}

/**
 * @brief CPR_RSTCTL_M0RST_MASK register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04       M0_LOCKUP_MASK   0
 *     03   M0_SYSRESETREQ_MASK   0
 *     02         DBG_PORESETN   0
 *     01     M0_PORESETN_MASK   0
 *     00    M0_SYSRESETN_MASK   0
 * </pre>
 */
#define CPR_RSTCTL_M0RST_MASK_REG    (*(volatile uint32_t *)(0x4000010C))
#define CPR_RSTCTL_M0RST_MASK_ADDR   0x4000010C
#define CPR_RSTCTL_M0RST_MASK_OFFSET 0x0000010C

__INLINE uint32_t cpr_rstctl_m0rst_mask_get(void)
{
    return CPR_RSTCTL_M0RST_MASK_REG;
}

__INLINE void cpr_rstctl_m0rst_mask_set(uint32_t value)
{
    CPR_RSTCTL_M0RST_MASK_REG = value;
}

// field definitions
#define M0_LOCKUP_MASK_BIT         0x00000010
#define M0_LOCKUP_MASK_POS         4
#define M0_SYSRESETREQ_MASK_BIT    0x00000008
#define M0_SYSRESETREQ_MASK_POS    3
#define DBG_PORESETN_BIT           0x00000004
#define DBG_PORESETN_POS           2
#define M0_PORESETN_MASK_BIT       0x00000002
#define M0_PORESETN_MASK_POS       1
#define M0_SYSRESETN_MASK_BIT      0x00000001
#define M0_SYSRESETN_MASK_POS      0

#define M0_LOCKUP_MASK_RST         0x0
#define M0_SYSRESETREQ_MASK_RST    0x0
#define DBG_PORESETN_RST           0x0
#define M0_PORESETN_MASK_RST       0x0
#define M0_SYSRESETN_MASK_RST      0x0

__INLINE void cpr_rstctl_m0rst_mask_pack(uint8_t m0_lockup_mask, uint8_t m0_sysresetreq_mask, uint8_t dbg_poresetn, uint8_t m0_poresetn_mask, uint8_t m0_sysresetn_mask)
{
    ASSERT_ERR(((m0_lockup_mask << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((m0_sysresetreq_mask << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((dbg_poresetn << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((m0_poresetn_mask << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((m0_sysresetn_mask << 0) & ~0x00000001) == 0);
    CPR_RSTCTL_M0RST_MASK_REG =  (m0_lockup_mask << 4) | (m0_sysresetreq_mask << 3) | (dbg_poresetn << 2) | (m0_poresetn_mask << 1) | (m0_sysresetn_mask << 0);
}

__INLINE void cpr_rstctl_m0rst_mask_unpack(uint8_t* m0_lockup_mask, uint8_t* m0_sysresetreq_mask, uint8_t* dbg_poresetn, uint8_t* m0_poresetn_mask, uint8_t* m0_sysresetn_mask)
{
    uint32_t localVal = CPR_RSTCTL_M0RST_MASK_REG;

    *m0_lockup_mask = (localVal & 0x00000010) >> 4;
    *m0_sysresetreq_mask = (localVal & 0x00000008) >> 3;
    *dbg_poresetn = (localVal & 0x00000004) >> 2;
    *m0_poresetn_mask = (localVal & 0x00000002) >> 1;
    *m0_sysresetn_mask = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cpr_rstctl_m0rst_mask__m0_lockup_mask__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_M0RST_MASK_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_rstctl_m0rst_mask__m0_lockup_mask__setf(uint8_t m0_lockup_mask)
{
    ASSERT_ERR(((m0_lockup_mask << 4) & ~0x00000010) == 0);
    CPR_RSTCTL_M0RST_MASK_REG = (CPR_RSTCTL_M0RST_MASK_REG & ~0x00000010) | (m0_lockup_mask << 4);
}

__INLINE uint8_t cpr_rstctl_m0rst_mask__m0_sysresetreq_mask__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_M0RST_MASK_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cpr_rstctl_m0rst_mask__m0_sysresetreq_mask__setf(uint8_t m0_sysresetreq_mask)
{
    ASSERT_ERR(((m0_sysresetreq_mask << 3) & ~0x00000008) == 0);
    CPR_RSTCTL_M0RST_MASK_REG = (CPR_RSTCTL_M0RST_MASK_REG & ~0x00000008) | (m0_sysresetreq_mask << 3);
}

__INLINE uint8_t cpr_rstctl_m0rst_mask__dbg_poresetn__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_M0RST_MASK_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cpr_rstctl_m0rst_mask__dbg_poresetn__setf(uint8_t dbg_poresetn)
{
    ASSERT_ERR(((dbg_poresetn << 2) & ~0x00000004) == 0);
    CPR_RSTCTL_M0RST_MASK_REG = (CPR_RSTCTL_M0RST_MASK_REG & ~0x00000004) | (dbg_poresetn << 2);
}

__INLINE uint8_t cpr_rstctl_m0rst_mask__m0_poresetn_mask__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_M0RST_MASK_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cpr_rstctl_m0rst_mask__m0_poresetn_mask__setf(uint8_t m0_poresetn_mask)
{
    ASSERT_ERR(((m0_poresetn_mask << 1) & ~0x00000002) == 0);
    CPR_RSTCTL_M0RST_MASK_REG = (CPR_RSTCTL_M0RST_MASK_REG & ~0x00000002) | (m0_poresetn_mask << 1);
}

__INLINE uint8_t cpr_rstctl_m0rst_mask__m0_sysresetn_mask__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_M0RST_MASK_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_rstctl_m0rst_mask__m0_sysresetn_mask__setf(uint8_t m0_sysresetn_mask)
{
    ASSERT_ERR(((m0_sysresetn_mask << 0) & ~0x00000001) == 0);
    CPR_RSTCTL_M0RST_MASK_REG = (CPR_RSTCTL_M0RST_MASK_REG & ~0x00000001) | (m0_sysresetn_mask << 0);
}

/**
 * @brief CPR_RSTCTL_LOCKUP_STATE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00            M0_LOCKUP   0
 * </pre>
 */
#define CPR_RSTCTL_LOCKUP_STATE_REG    (*(volatile uint32_t *)(0x40000110))
#define CPR_RSTCTL_LOCKUP_STATE_ADDR   0x40000110
#define CPR_RSTCTL_LOCKUP_STATE_OFFSET 0x00000110

__INLINE uint32_t cpr_rstctl_lockup_state_get(void)
{
    return CPR_RSTCTL_LOCKUP_STATE_REG;
}

__INLINE void cpr_rstctl_lockup_state_set(uint32_t value)
{
    CPR_RSTCTL_LOCKUP_STATE_REG = value;
}

// field definitions
#define M0_LOCKUP_BIT    0x00000001
#define M0_LOCKUP_POS    0

#define M0_LOCKUP_RST    0x0

__INLINE uint8_t cpr_rstctl_lockup_state__m0_lockup__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_LOCKUP_STATE_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief CPR_RSTCTL_WDTRST_MASK register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     01     WDT_M0_RSTN_MASK   0
 *     00    WDT_SYS_RSTN_MASK   0
 * </pre>
 */
#define CPR_RSTCTL_WDTRST_MASK_REG    (*(volatile uint32_t *)(0x40000114))
#define CPR_RSTCTL_WDTRST_MASK_ADDR   0x40000114
#define CPR_RSTCTL_WDTRST_MASK_OFFSET 0x00000114

__INLINE uint32_t cpr_rstctl_wdtrst_mask_get(void)
{
    return CPR_RSTCTL_WDTRST_MASK_REG;
}

__INLINE void cpr_rstctl_wdtrst_mask_set(uint32_t value)
{
    CPR_RSTCTL_WDTRST_MASK_REG = value;
}

// field definitions
#define WDT_M0_RSTN_MASK_BIT     0x00000002
#define WDT_M0_RSTN_MASK_POS     1
#define WDT_SYS_RSTN_MASK_BIT    0x00000001
#define WDT_SYS_RSTN_MASK_POS    0

#define WDT_M0_RSTN_MASK_RST     0x0
#define WDT_SYS_RSTN_MASK_RST    0x0

__INLINE void cpr_rstctl_wdtrst_mask_pack(uint8_t wdt_m0_rstn_mask, uint8_t wdt_sys_rstn_mask)
{
    ASSERT_ERR(((wdt_m0_rstn_mask << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((wdt_sys_rstn_mask << 0) & ~0x00000001) == 0);
    CPR_RSTCTL_WDTRST_MASK_REG =  (wdt_m0_rstn_mask << 1) | (wdt_sys_rstn_mask << 0);
}

__INLINE void cpr_rstctl_wdtrst_mask_unpack(uint8_t* wdt_m0_rstn_mask, uint8_t* wdt_sys_rstn_mask)
{
    uint32_t localVal = CPR_RSTCTL_WDTRST_MASK_REG;

    *wdt_m0_rstn_mask = (localVal & 0x00000002) >> 1;
    *wdt_sys_rstn_mask = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cpr_rstctl_wdtrst_mask__wdt_m0_rstn_mask__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_WDTRST_MASK_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cpr_rstctl_wdtrst_mask__wdt_m0_rstn_mask__setf(uint8_t wdt_m0_rstn_mask)
{
    ASSERT_ERR(((wdt_m0_rstn_mask << 1) & ~0x00000002) == 0);
    CPR_RSTCTL_WDTRST_MASK_REG = (CPR_RSTCTL_WDTRST_MASK_REG & ~0x00000002) | (wdt_m0_rstn_mask << 1);
}

__INLINE uint8_t cpr_rstctl_wdtrst_mask__wdt_sys_rstn_mask__getf(void)
{
    uint32_t localVal = CPR_RSTCTL_WDTRST_MASK_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_rstctl_wdtrst_mask__wdt_sys_rstn_mask__setf(uint8_t wdt_sys_rstn_mask)
{
    ASSERT_ERR(((wdt_sys_rstn_mask << 0) & ~0x00000001) == 0);
    CPR_RSTCTL_WDTRST_MASK_REG = (CPR_RSTCTL_WDTRST_MASK_REG & ~0x00000001) | (wdt_sys_rstn_mask << 0);
}

/**
 * @brief CPR_LP_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     12          wdt_tclk_en   0
 *     11         wdt_pclk_sel   0
 *     10        DAP_CLK_LP_EN   0
 *     08     SHRAM0_ICM_LP_EN   0
 *     07     CTLAPB_ICM_LP_EN   0
 *     06         M0_BUS_LP_EN   0
 *     05       DMAS_BUS_LP_EN   0
 *     04            MEM_LP_EN   0
 *     03        M0_HCLK_LP_EN   0
 *     02     TIMER_SYSCLK_SEL   0
 *     01   UART0_CLK_OFF_PROTECT_EN   0
 *     00   UART1_CLK_OFF_PROTECT_EN   0
 * </pre>
 */
#define CPR_LP_CTL_REG    (*(volatile uint32_t *)(0x40000118))
#define CPR_LP_CTL_ADDR   0x40000118
#define CPR_LP_CTL_OFFSET 0x00000118

__INLINE uint32_t cpr_lp_ctl_get(void)
{
    return CPR_LP_CTL_REG;
}

__INLINE void cpr_lp_ctl_set(uint32_t value)
{
    CPR_LP_CTL_REG = value;
}

// field definitions
#define WDT_TCLK_EN_BIT                 0x00001000
#define WDT_TCLK_EN_POS                 12
#define WDT_PCLK_SEL_BIT                0x00000800
#define WDT_PCLK_SEL_POS                11
#define DAP_CLK_LP_EN_BIT               0x00000400
#define DAP_CLK_LP_EN_POS               10
#define SHRAM0_ICM_LP_EN_BIT            0x00000100
#define SHRAM0_ICM_LP_EN_POS            8
#define CTLAPB_ICM_LP_EN_BIT            0x00000080
#define CTLAPB_ICM_LP_EN_POS            7
#define M0_BUS_LP_EN_BIT                0x00000040
#define M0_BUS_LP_EN_POS                6
#define DMAS_BUS_LP_EN_BIT              0x00000020
#define DMAS_BUS_LP_EN_POS              5
#define MEM_LP_EN_BIT                   0x00000010
#define MEM_LP_EN_POS                   4
#define M0_HCLK_LP_EN_BIT               0x00000008
#define M0_HCLK_LP_EN_POS               3
#define TIMER_SYSCLK_SEL_BIT            0x00000004
#define TIMER_SYSCLK_SEL_POS            2
#define UART0_CLK_OFF_PROTECT_EN_BIT    0x00000002
#define UART0_CLK_OFF_PROTECT_EN_POS    1
#define UART1_CLK_OFF_PROTECT_EN_BIT    0x00000001
#define UART1_CLK_OFF_PROTECT_EN_POS    0

#define WDT_TCLK_EN_RST                 0x0
#define WDT_PCLK_SEL_RST                0x0
#define DAP_CLK_LP_EN_RST               0x0
#define SHRAM0_ICM_LP_EN_RST            0x0
#define CTLAPB_ICM_LP_EN_RST            0x0
#define M0_BUS_LP_EN_RST                0x0
#define DMAS_BUS_LP_EN_RST              0x0
#define MEM_LP_EN_RST                   0x0
#define M0_HCLK_LP_EN_RST               0x0
#define TIMER_SYSCLK_SEL_RST            0x0
#define UART0_CLK_OFF_PROTECT_EN_RST    0x0
#define UART1_CLK_OFF_PROTECT_EN_RST    0x0

__INLINE void cpr_lp_ctl_pack(uint8_t wdt_tclk_en, uint8_t wdt_pclk_sel, uint8_t dap_clk_lp_en, uint8_t shram0_icm_lp_en, uint8_t ctlapb_icm_lp_en, uint8_t m0_bus_lp_en, uint8_t dmas_bus_lp_en, uint8_t mem_lp_en, uint8_t m0_hclk_lp_en, uint8_t timer_sysclk_sel, uint8_t uart0_clk_off_protect_en, uint8_t uart1_clk_off_protect_en)
{
    ASSERT_ERR(((wdt_tclk_en << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((wdt_pclk_sel << 11) & ~0x00000800) == 0);
    ASSERT_ERR(((dap_clk_lp_en << 10) & ~0x00000400) == 0);
    ASSERT_ERR(((shram0_icm_lp_en << 8) & ~0x00000100) == 0);
    ASSERT_ERR(((ctlapb_icm_lp_en << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((m0_bus_lp_en << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((dmas_bus_lp_en << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((mem_lp_en << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((m0_hclk_lp_en << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((timer_sysclk_sel << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((uart0_clk_off_protect_en << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((uart1_clk_off_protect_en << 0) & ~0x00000001) == 0);
    CPR_LP_CTL_REG =  (wdt_tclk_en << 12) | (wdt_pclk_sel << 11) | (dap_clk_lp_en << 10) | (shram0_icm_lp_en << 8) | (ctlapb_icm_lp_en << 7) | (m0_bus_lp_en << 6) | (dmas_bus_lp_en << 5) | (mem_lp_en << 4) | (m0_hclk_lp_en << 3) | (timer_sysclk_sel << 2) | (uart0_clk_off_protect_en << 1) | (uart1_clk_off_protect_en << 0);
}

__INLINE void cpr_lp_ctl_unpack(uint8_t* wdt_tclk_en, uint8_t* wdt_pclk_sel, uint8_t* dap_clk_lp_en, uint8_t* shram0_icm_lp_en, uint8_t* ctlapb_icm_lp_en, uint8_t* m0_bus_lp_en, uint8_t* dmas_bus_lp_en, uint8_t* mem_lp_en, uint8_t* m0_hclk_lp_en, uint8_t* timer_sysclk_sel, uint8_t* uart0_clk_off_protect_en, uint8_t* uart1_clk_off_protect_en)
{
    uint32_t localVal = CPR_LP_CTL_REG;

    *wdt_tclk_en = (localVal & 0x00001000) >> 12;
    *wdt_pclk_sel = (localVal & 0x00000800) >> 11;
    *dap_clk_lp_en = (localVal & 0x00000400) >> 10;
    *shram0_icm_lp_en = (localVal & 0x00000100) >> 8;
    *ctlapb_icm_lp_en = (localVal & 0x00000080) >> 7;
    *m0_bus_lp_en = (localVal & 0x00000040) >> 6;
    *dmas_bus_lp_en = (localVal & 0x00000020) >> 5;
    *mem_lp_en = (localVal & 0x00000010) >> 4;
    *m0_hclk_lp_en = (localVal & 0x00000008) >> 3;
    *timer_sysclk_sel = (localVal & 0x00000004) >> 2;
    *uart0_clk_off_protect_en = (localVal & 0x00000002) >> 1;
    *uart1_clk_off_protect_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cpr_lp_ctl__wdt_tclk_en__getf(void)
{
    uint32_t localVal = CPR_LP_CTL_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void cpr_lp_ctl__wdt_tclk_en__setf(uint8_t wdt_tclk_en)
{
    ASSERT_ERR(((wdt_tclk_en << 12) & ~0x00001000) == 0);
    CPR_LP_CTL_REG = (CPR_LP_CTL_REG & ~0x00001000) | (wdt_tclk_en << 12);
}

__INLINE uint8_t cpr_lp_ctl__wdt_pclk_sel__getf(void)
{
    uint32_t localVal = CPR_LP_CTL_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE void cpr_lp_ctl__wdt_pclk_sel__setf(uint8_t wdt_pclk_sel)
{
    ASSERT_ERR(((wdt_pclk_sel << 11) & ~0x00000800) == 0);
    CPR_LP_CTL_REG = (CPR_LP_CTL_REG & ~0x00000800) | (wdt_pclk_sel << 11);
}

__INLINE uint8_t cpr_lp_ctl__dap_clk_lp_en__getf(void)
{
    uint32_t localVal = CPR_LP_CTL_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE void cpr_lp_ctl__dap_clk_lp_en__setf(uint8_t dap_clk_lp_en)
{
    ASSERT_ERR(((dap_clk_lp_en << 10) & ~0x00000400) == 0);
    CPR_LP_CTL_REG = (CPR_LP_CTL_REG & ~0x00000400) | (dap_clk_lp_en << 10);
}

__INLINE uint8_t cpr_lp_ctl__shram0_icm_lp_en__getf(void)
{
    uint32_t localVal = CPR_LP_CTL_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE void cpr_lp_ctl__shram0_icm_lp_en__setf(uint8_t shram0_icm_lp_en)
{
    ASSERT_ERR(((shram0_icm_lp_en << 8) & ~0x00000100) == 0);
    CPR_LP_CTL_REG = (CPR_LP_CTL_REG & ~0x00000100) | (shram0_icm_lp_en << 8);
}

__INLINE uint8_t cpr_lp_ctl__ctlapb_icm_lp_en__getf(void)
{
    uint32_t localVal = CPR_LP_CTL_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void cpr_lp_ctl__ctlapb_icm_lp_en__setf(uint8_t ctlapb_icm_lp_en)
{
    ASSERT_ERR(((ctlapb_icm_lp_en << 7) & ~0x00000080) == 0);
    CPR_LP_CTL_REG = (CPR_LP_CTL_REG & ~0x00000080) | (ctlapb_icm_lp_en << 7);
}

__INLINE uint8_t cpr_lp_ctl__m0_bus_lp_en__getf(void)
{
    uint32_t localVal = CPR_LP_CTL_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void cpr_lp_ctl__m0_bus_lp_en__setf(uint8_t m0_bus_lp_en)
{
    ASSERT_ERR(((m0_bus_lp_en << 6) & ~0x00000040) == 0);
    CPR_LP_CTL_REG = (CPR_LP_CTL_REG & ~0x00000040) | (m0_bus_lp_en << 6);
}

__INLINE uint8_t cpr_lp_ctl__dmas_bus_lp_en__getf(void)
{
    uint32_t localVal = CPR_LP_CTL_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void cpr_lp_ctl__dmas_bus_lp_en__setf(uint8_t dmas_bus_lp_en)
{
    ASSERT_ERR(((dmas_bus_lp_en << 5) & ~0x00000020) == 0);
    CPR_LP_CTL_REG = (CPR_LP_CTL_REG & ~0x00000020) | (dmas_bus_lp_en << 5);
}

__INLINE uint8_t cpr_lp_ctl__mem_lp_en__getf(void)
{
    uint32_t localVal = CPR_LP_CTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_lp_ctl__mem_lp_en__setf(uint8_t mem_lp_en)
{
    ASSERT_ERR(((mem_lp_en << 4) & ~0x00000010) == 0);
    CPR_LP_CTL_REG = (CPR_LP_CTL_REG & ~0x00000010) | (mem_lp_en << 4);
}

__INLINE uint8_t cpr_lp_ctl__m0_hclk_lp_en__getf(void)
{
    uint32_t localVal = CPR_LP_CTL_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cpr_lp_ctl__m0_hclk_lp_en__setf(uint8_t m0_hclk_lp_en)
{
    ASSERT_ERR(((m0_hclk_lp_en << 3) & ~0x00000008) == 0);
    CPR_LP_CTL_REG = (CPR_LP_CTL_REG & ~0x00000008) | (m0_hclk_lp_en << 3);
}

__INLINE uint8_t cpr_lp_ctl__timer_sysclk_sel__getf(void)
{
    uint32_t localVal = CPR_LP_CTL_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cpr_lp_ctl__timer_sysclk_sel__setf(uint8_t timer_sysclk_sel)
{
    ASSERT_ERR(((timer_sysclk_sel << 2) & ~0x00000004) == 0);
    CPR_LP_CTL_REG = (CPR_LP_CTL_REG & ~0x00000004) | (timer_sysclk_sel << 2);
}

__INLINE uint8_t cpr_lp_ctl__uart0_clk_off_protect_en__getf(void)
{
    uint32_t localVal = CPR_LP_CTL_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cpr_lp_ctl__uart0_clk_off_protect_en__setf(uint8_t uart0_clk_off_protect_en)
{
    ASSERT_ERR(((uart0_clk_off_protect_en << 1) & ~0x00000002) == 0);
    CPR_LP_CTL_REG = (CPR_LP_CTL_REG & ~0x00000002) | (uart0_clk_off_protect_en << 1);
}

__INLINE uint8_t cpr_lp_ctl__uart1_clk_off_protect_en__getf(void)
{
    uint32_t localVal = CPR_LP_CTL_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_lp_ctl__uart1_clk_off_protect_en__setf(uint8_t uart1_clk_off_protect_en)
{
    ASSERT_ERR(((uart1_clk_off_protect_en << 0) & ~0x00000001) == 0);
    CPR_LP_CTL_REG = (CPR_LP_CTL_REG & ~0x00000001) | (uart1_clk_off_protect_en << 0);
}

/**
 * @brief CPR_CTL_SHRAM_ICM_PRIORITY register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00   SHRAM0_ICM_PRIORITY   0x0
 * </pre>
 */
#define CPR_CTL_SHRAM_ICM_PRIORITY_REG    (*(volatile uint32_t *)(0x40000120))
#define CPR_CTL_SHRAM_ICM_PRIORITY_ADDR   0x40000120
#define CPR_CTL_SHRAM_ICM_PRIORITY_OFFSET 0x00000120

__INLINE uint32_t cpr_ctl_shram_icm_priority_get(void)
{
    return CPR_CTL_SHRAM_ICM_PRIORITY_REG;
}

__INLINE void cpr_ctl_shram_icm_priority_set(uint32_t value)
{
    CPR_CTL_SHRAM_ICM_PRIORITY_REG = value;
}

// field definitions
#define SHRAM0_ICM_PRIORITY_MASK   0x00000003
#define SHRAM0_ICM_PRIORITY_LSB    0
#define SHRAM0_ICM_PRIORITY_WIDTH  0x00000002

#define SHRAM0_ICM_PRIORITY_RST    0x0

__INLINE uint8_t cpr_ctl_shram_icm_priority__shram0_icm_priority__getf(void)
{
    uint32_t localVal = CPR_CTL_SHRAM_ICM_PRIORITY_REG;
    ASSERT_ERR((localVal & ~0x00000003) == 0);
    return (localVal >> 0);
}

__INLINE void cpr_ctl_shram_icm_priority__shram0_icm_priority__setf(uint8_t shram0_icm_priority)
{
    ASSERT_ERR(((shram0_icm_priority << 0) & ~0x00000003) == 0);
    CPR_CTL_SHRAM_ICM_PRIORITY_REG = shram0_icm_priority << 0;
}

/**
 * @brief CPR_CTL_CTLAPB_ICM_PRIORITY register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00   CTLAPB_ICM_PRIORITY   0x0
 * </pre>
 */
#define CPR_CTL_CTLAPB_ICM_PRIORITY_REG    (*(volatile uint32_t *)(0x40000124))
#define CPR_CTL_CTLAPB_ICM_PRIORITY_ADDR   0x40000124
#define CPR_CTL_CTLAPB_ICM_PRIORITY_OFFSET 0x00000124

__INLINE uint32_t cpr_ctl_ctlapb_icm_priority_get(void)
{
    return CPR_CTL_CTLAPB_ICM_PRIORITY_REG;
}

__INLINE void cpr_ctl_ctlapb_icm_priority_set(uint32_t value)
{
    CPR_CTL_CTLAPB_ICM_PRIORITY_REG = value;
}

// field definitions
#define CTLAPB_ICM_PRIORITY_MASK   0x00000003
#define CTLAPB_ICM_PRIORITY_LSB    0
#define CTLAPB_ICM_PRIORITY_WIDTH  0x00000002

#define CTLAPB_ICM_PRIORITY_RST    0x0

__INLINE uint8_t cpr_ctl_ctlapb_icm_priority__ctlapb_icm_priority__getf(void)
{
    uint32_t localVal = CPR_CTL_CTLAPB_ICM_PRIORITY_REG;
    ASSERT_ERR((localVal & ~0x00000003) == 0);
    return (localVal >> 0);
}

__INLINE void cpr_ctl_ctlapb_icm_priority__ctlapb_icm_priority__setf(uint8_t ctlapb_icm_priority)
{
    ASSERT_ERR(((ctlapb_icm_priority << 0) & ~0x00000003) == 0);
    CPR_CTL_CTLAPB_ICM_PRIORITY_REG = ctlapb_icm_priority << 0;
}

/**
 * @brief CPR_CTL_MUXCTL1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00              MUXCTL1   0x0
 * </pre>
 */
#define CPR_CTL_MUXCTL1_REG    (*(volatile uint32_t *)(0x40000128))
#define CPR_CTL_MUXCTL1_ADDR   0x40000128
#define CPR_CTL_MUXCTL1_OFFSET 0x00000128

__INLINE uint32_t cpr_ctl_muxctl1_get(void)
{
    return CPR_CTL_MUXCTL1_REG;
}

__INLINE void cpr_ctl_muxctl1_set(uint32_t value)
{
    CPR_CTL_MUXCTL1_REG = value;
}

// field definitions
#define MUXCTL1_MASK   0xFFFFFFFF
#define MUXCTL1_LSB    0
#define MUXCTL1_WIDTH  0x00000020

#define MUXCTL1_RST    0x0

__INLINE uint32_t cpr_ctl_muxctl1__muxctl1__getf(void)
{
    uint32_t localVal = CPR_CTL_MUXCTL1_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void cpr_ctl_muxctl1__muxctl1__setf(uint32_t muxctl1)
{
    ASSERT_ERR(((muxctl1 << 0) & ~0xFFFFFFFF) == 0);
    CPR_CTL_MUXCTL1_REG = muxctl1 << 0;
}

/**
 * @brief CPR_CTL_MUXCTL2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00              MUXCTL2   0x0
 * </pre>
 */
#define CPR_CTL_MUXCTL2_REG    (*(volatile uint32_t *)(0x4000012C))
#define CPR_CTL_MUXCTL2_ADDR   0x4000012C
#define CPR_CTL_MUXCTL2_OFFSET 0x0000012C

__INLINE uint32_t cpr_ctl_muxctl2_get(void)
{
    return CPR_CTL_MUXCTL2_REG;
}

__INLINE void cpr_ctl_muxctl2_set(uint32_t value)
{
    CPR_CTL_MUXCTL2_REG = value;
}

// field definitions
#define MUXCTL2_MASK   0xFFFFFFFF
#define MUXCTL2_LSB    0
#define MUXCTL2_WIDTH  0x00000020

#define MUXCTL2_RST    0x0

__INLINE uint32_t cpr_ctl_muxctl2__muxctl2__getf(void)
{
    uint32_t localVal = CPR_CTL_MUXCTL2_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void cpr_ctl_muxctl2__muxctl2__setf(uint32_t muxctl2)
{
    ASSERT_ERR(((muxctl2 << 0) & ~0xFFFFFFFF) == 0);
    CPR_CTL_MUXCTL2_REG = muxctl2 << 0;
}

/**
 * @brief CPR_RF_REG3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:08       cossin_freq_in   0x0
 *     06      cossin_unsigned   0
 *     05         tx_cossin_en   0
 *     04        cossin_enable   0
 *  02:01         mclk_src_sel   0x0
 *     00         BB_CBUS_MODE   0
 * </pre>
 */
#define CPR_RF_REG3_REG    (*(volatile uint32_t *)(0x40000130))
#define CPR_RF_REG3_ADDR   0x40000130
#define CPR_RF_REG3_OFFSET 0x00000130

__INLINE uint32_t cpr_rf_reg3_get(void)
{
    return CPR_RF_REG3_REG;
}

__INLINE void cpr_rf_reg3_set(uint32_t value)
{
    CPR_RF_REG3_REG = value;
}

// field definitions
#define COSSIN_FREQ_IN_MASK    0xFFFFFF00
#define COSSIN_FREQ_IN_LSB     8
#define COSSIN_FREQ_IN_WIDTH   0x00000018
#define COSSIN_UNSIGNED_BIT    0x00000040
#define COSSIN_UNSIGNED_POS    6
#define TX_COSSIN_EN_BIT       0x00000020
#define TX_COSSIN_EN_POS       5
#define COSSIN_ENABLE_BIT      0x00000010
#define COSSIN_ENABLE_POS      4
#define MCLK_SRC_SEL_MASK      0x00000006
#define MCLK_SRC_SEL_LSB       1
#define MCLK_SRC_SEL_WIDTH     0x00000002
#define BB_CBUS_MODE_BIT       0x00000001
#define BB_CBUS_MODE_POS       0

#define COSSIN_FREQ_IN_RST     0x0
#define COSSIN_UNSIGNED_RST    0x0
#define TX_COSSIN_EN_RST       0x0
#define COSSIN_ENABLE_RST      0x0
#define MCLK_SRC_SEL_RST       0x0
#define BB_CBUS_MODE_RST       0x0

__INLINE void cpr_rf_reg3_pack(uint32_t cossin_freq_in, uint8_t cossin_unsigned, uint8_t tx_cossin_en, uint8_t cossin_enable, uint8_t mclk_src_sel, uint8_t bb_cbus_mode)
{
    ASSERT_ERR(((cossin_freq_in << 8) & ~0xFFFFFF00) == 0);
    ASSERT_ERR(((cossin_unsigned << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((tx_cossin_en << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((cossin_enable << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((mclk_src_sel << 1) & ~0x00000006) == 0);
    ASSERT_ERR(((bb_cbus_mode << 0) & ~0x00000001) == 0);
    CPR_RF_REG3_REG =  (cossin_freq_in << 8) | (cossin_unsigned << 6) | (tx_cossin_en << 5) | (cossin_enable << 4) | (mclk_src_sel << 1) | (bb_cbus_mode << 0);
}

__INLINE void cpr_rf_reg3_unpack(uint32_t* cossin_freq_in, uint8_t* cossin_unsigned, uint8_t* tx_cossin_en, uint8_t* cossin_enable, uint8_t* mclk_src_sel, uint8_t* bb_cbus_mode)
{
    uint32_t localVal = CPR_RF_REG3_REG;

    *cossin_freq_in = (localVal & 0xFFFFFF00) >> 8;
    *cossin_unsigned = (localVal & 0x00000040) >> 6;
    *tx_cossin_en = (localVal & 0x00000020) >> 5;
    *cossin_enable = (localVal & 0x00000010) >> 4;
    *mclk_src_sel = (localVal & 0x00000006) >> 1;
    *bb_cbus_mode = (localVal & 0x00000001) >> 0;
}

__INLINE uint32_t cpr_rf_reg3__cossin_freq_in__getf(void)
{
    uint32_t localVal = CPR_RF_REG3_REG;
    return ((localVal & 0xFFFFFF00) >> 8);
}

__INLINE void cpr_rf_reg3__cossin_freq_in__setf(uint32_t cossin_freq_in)
{
    ASSERT_ERR(((cossin_freq_in << 8) & ~0xFFFFFF00) == 0);
    CPR_RF_REG3_REG = (CPR_RF_REG3_REG & ~0xFFFFFF00) | (cossin_freq_in << 8);
}

__INLINE uint8_t cpr_rf_reg3__cossin_unsigned__getf(void)
{
    uint32_t localVal = CPR_RF_REG3_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void cpr_rf_reg3__cossin_unsigned__setf(uint8_t cossin_unsigned)
{
    ASSERT_ERR(((cossin_unsigned << 6) & ~0x00000040) == 0);
    CPR_RF_REG3_REG = (CPR_RF_REG3_REG & ~0x00000040) | (cossin_unsigned << 6);
}

__INLINE uint8_t cpr_rf_reg3__tx_cossin_en__getf(void)
{
    uint32_t localVal = CPR_RF_REG3_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void cpr_rf_reg3__tx_cossin_en__setf(uint8_t tx_cossin_en)
{
    ASSERT_ERR(((tx_cossin_en << 5) & ~0x00000020) == 0);
    CPR_RF_REG3_REG = (CPR_RF_REG3_REG & ~0x00000020) | (tx_cossin_en << 5);
}

__INLINE uint8_t cpr_rf_reg3__cossin_enable__getf(void)
{
    uint32_t localVal = CPR_RF_REG3_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_rf_reg3__cossin_enable__setf(uint8_t cossin_enable)
{
    ASSERT_ERR(((cossin_enable << 4) & ~0x00000010) == 0);
    CPR_RF_REG3_REG = (CPR_RF_REG3_REG & ~0x00000010) | (cossin_enable << 4);
}

__INLINE uint8_t cpr_rf_reg3__mclk_src_sel__getf(void)
{
    uint32_t localVal = CPR_RF_REG3_REG;
    return ((localVal & 0x00000006) >> 1);
}

__INLINE void cpr_rf_reg3__mclk_src_sel__setf(uint8_t mclk_src_sel)
{
    ASSERT_ERR(((mclk_src_sel << 1) & ~0x00000006) == 0);
    CPR_RF_REG3_REG = (CPR_RF_REG3_REG & ~0x00000006) | (mclk_src_sel << 1);
}

__INLINE uint8_t cpr_rf_reg3__bb_cbus_mode__getf(void)
{
    uint32_t localVal = CPR_RF_REG3_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_rf_reg3__bb_cbus_mode__setf(uint8_t bb_cbus_mode)
{
    ASSERT_ERR(((bb_cbus_mode << 0) & ~0x00000001) == 0);
    CPR_RF_REG3_REG = (CPR_RF_REG3_REG & ~0x00000001) | (bb_cbus_mode << 0);
}

/**
 * @brief CPR_RF_REG4 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     05         clkout12m_en   0
 *     04         bbpll_clk_en   0
 *  03:00        bbpll_clk_div   0x0
 * </pre>
 */
#define CPR_RF_REG4_REG    (*(volatile uint32_t *)(0x40000134))
#define CPR_RF_REG4_ADDR   0x40000134
#define CPR_RF_REG4_OFFSET 0x00000134

__INLINE uint32_t cpr_rf_reg4_get(void)
{
    return CPR_RF_REG4_REG;
}

__INLINE void cpr_rf_reg4_set(uint32_t value)
{
    CPR_RF_REG4_REG = value;
}

// field definitions
#define CLKOUT_12M_EN_BIT    0x00000020
#define CLKOUT_12M_EN_POS    5
#define BBPLL_CLK_EN_BIT     0x00000010
#define BBPLL_CLK_EN_POS     4
#define BBPLL_CLK_DIV_MASK   0x0000000F
#define BBPLL_CLK_DIV_LSB    0
#define BBPLL_CLK_DIV_WIDTH  0x00000004

#define CLKOUT_12M_EN_RST    0x0
#define BBPLL_CLK_EN_RST     0x0
#define BBPLL_CLK_DIV_RST    0x0

__INLINE void cpr_rf_reg4_pack(uint8_t clkout12m_en, uint8_t bbpll_clk_en, uint8_t bbpll_clk_div)
{
    ASSERT_ERR(((clkout12m_en << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((bbpll_clk_en << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((bbpll_clk_div << 0) & ~0x0000000F) == 0);
    CPR_RF_REG4_REG =  (clkout12m_en << 5) | (bbpll_clk_en << 4) | (bbpll_clk_div << 0);
}

__INLINE void cpr_rf_reg4_unpack(uint8_t* clkout12m_en, uint8_t* bbpll_clk_en, uint8_t* bbpll_clk_div)
{
    uint32_t localVal = CPR_RF_REG4_REG;

    *clkout12m_en = (localVal & 0x00000020) >> 5;
    *bbpll_clk_en = (localVal & 0x00000010) >> 4;
    *bbpll_clk_div = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cpr_rf_reg4__clkout_12m_en__getf(void)
{
    uint32_t localVal = CPR_RF_REG4_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void cpr_rf_reg4__clkout_12m_en__setf(uint8_t clkout12m_en)
{
    ASSERT_ERR(((clkout12m_en << 5) & ~0x00000020) == 0);
    CPR_RF_REG4_REG = (CPR_RF_REG4_REG & ~0x00000020) | (clkout12m_en << 5);
}

__INLINE uint8_t cpr_rf_reg4__bbpll_clk_en__getf(void)
{
    uint32_t localVal = CPR_RF_REG4_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_rf_reg4__bbpll_clk_en__setf(uint8_t bbpll_clk_en)
{
    ASSERT_ERR(((bbpll_clk_en << 4) & ~0x00000010) == 0);
    CPR_RF_REG4_REG = (CPR_RF_REG4_REG & ~0x00000010) | (bbpll_clk_en << 4);
}

__INLINE uint8_t cpr_rf_reg4__bbpll_clk_div__getf(void)
{
    uint32_t localVal = CPR_RF_REG4_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cpr_rf_reg4__bbpll_clk_div__setf(uint8_t bbpll_clk_div)
{
    ASSERT_ERR(((bbpll_clk_div << 0) & ~0x0000000F) == 0);
    CPR_RF_REG4_REG = (CPR_RF_REG4_REG & ~0x0000000F) | (bbpll_clk_div << 0);
}

/**
 * @brief CPR_REMAP_CTRL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:12           REMAP_BASE   0x0
 *     01         SLP_ST_FINAL   0
 *     00                REMAP   0
 * </pre>
 */
#define CPR_REMAP_CTRL_REG    (*(volatile uint32_t *)(0x4000013C))
#define CPR_REMAP_CTRL_ADDR   0x4000013C
#define CPR_REMAP_CTRL_OFFSET 0x0000013C

__INLINE uint32_t cpr_remap_ctrl_get(void)
{
    return CPR_REMAP_CTRL_REG;
}

__INLINE void cpr_remap_ctrl_set(uint32_t value)
{
    CPR_REMAP_CTRL_REG = value;
}

// field definitions
#define REMAP_BASE_MASK     0xFFFFF000
#define REMAP_BASE_LSB      12
#define REMAP_BASE_WIDTH    0x00000014
#define SLP_ST_FINAL_BIT    0x00000002
#define SLP_ST_FINAL_POS    1
#define REMAP_BIT           0x00000001
#define REMAP_POS           0

#define REMAP_BASE_RST      0x0
#define SLP_ST_FINAL_RST    0x0
#define REMAP_RST           0x0

__INLINE void cpr_remap_ctrl_pack(uint32_t remap_base, uint8_t slp_st_final, uint8_t remap)
{
    ASSERT_ERR(((remap_base << 12) & ~0xFFFFF000) == 0);
    ASSERT_ERR(((slp_st_final << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((remap << 0) & ~0x00000001) == 0);
    CPR_REMAP_CTRL_REG =  (remap_base << 12) | (slp_st_final << 1) | (remap << 0);
}

__INLINE void cpr_remap_ctrl_unpack(uint32_t* remap_base, uint8_t* slp_st_final, uint8_t* remap)
{
    uint32_t localVal = CPR_REMAP_CTRL_REG;

    *remap_base = (localVal & 0xFFFFF000) >> 12;
    *slp_st_final = (localVal & 0x00000002) >> 1;
    *remap = (localVal & 0x00000001) >> 0;
}

__INLINE uint32_t cpr_remap_ctrl__remap_base__getf(void)
{
    uint32_t localVal = CPR_REMAP_CTRL_REG;
    return ((localVal & 0xFFFFF000) >> 12);
}

__INLINE void cpr_remap_ctrl__remap_base__setf(uint32_t remap_base)
{
    ASSERT_ERR(((remap_base << 12) & ~0xFFFFF000) == 0);
    CPR_REMAP_CTRL_REG = (CPR_REMAP_CTRL_REG & ~0xFFFFF000) | (remap_base << 12);
}

__INLINE uint8_t cpr_remap_ctrl__slp_st_final__getf(void)
{
    uint32_t localVal = CPR_REMAP_CTRL_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cpr_remap_ctrl__slp_st_final__setf(uint8_t slp_st_final)
{
    ASSERT_ERR(((slp_st_final << 1) & ~0x00000002) == 0);
    CPR_REMAP_CTRL_REG = (CPR_REMAP_CTRL_REG & ~0x00000002) | (slp_st_final << 1);
}

__INLINE uint8_t cpr_remap_ctrl__remap__getf(void)
{
    uint32_t localVal = CPR_REMAP_CTRL_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_remap_ctrl__remap__setf(uint8_t remap)
{
    ASSERT_ERR(((remap << 0) & ~0x00000001) == 0);
    CPR_REMAP_CTRL_REG = (CPR_REMAP_CTRL_REG & ~0x00000001) | (remap << 0);
}

/**
 * @brief CPR_CTL_BOOTCTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00              BOOTCTL   0
 * </pre>
 */
#define CPR_CTL_BOOTCTL_REG    (*(volatile uint32_t *)(0x40000140))
#define CPR_CTL_BOOTCTL_ADDR   0x40000140
#define CPR_CTL_BOOTCTL_OFFSET 0x00000140

__INLINE uint32_t cpr_ctl_bootctl_get(void)
{
    return CPR_CTL_BOOTCTL_REG;
}

__INLINE void cpr_ctl_bootctl_set(uint32_t value)
{
    CPR_CTL_BOOTCTL_REG = value;
}

// field definitions
#define BOOTCTL_BIT    0x00000001
#define BOOTCTL_POS    0

#define BOOTCTL_RST    0x0

__INLINE uint8_t cpr_ctl_bootctl__bootctl__getf(void)
{
    uint32_t localVal = CPR_CTL_BOOTCTL_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief CPR_CTL_M0_STCALIB register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     25         USE_M0_STCLK   0
 *     24   M0_STCALIB_10MS_ACCURACY   0
 *  23:00     M0_STCALIB_CYCLE   0x0
 * </pre>
 */
#define CPR_CTL_M0_STCALIB_REG    (*(volatile uint32_t *)(0x40000144))
#define CPR_CTL_M0_STCALIB_ADDR   0x40000144
#define CPR_CTL_M0_STCALIB_OFFSET 0x00000144

__INLINE uint32_t cpr_ctl_m0_stcalib_get(void)
{
    return CPR_CTL_M0_STCALIB_REG;
}

__INLINE void cpr_ctl_m0_stcalib_set(uint32_t value)
{
    CPR_CTL_M0_STCALIB_REG = value;
}

// field definitions
#define USE_M0_STCLK_BIT                0x02000000
#define USE_M0_STCLK_POS                25
#define M0_STCALIB_10MS_ACCURACY_BIT    0x01000000
#define M0_STCALIB_10MS_ACCURACY_POS    24
#define M0_STCALIB_CYCLE_MASK           0x00FFFFFF
#define M0_STCALIB_CYCLE_LSB            0
#define M0_STCALIB_CYCLE_WIDTH          0x00000018

#define USE_M0_STCLK_RST                0x0
#define M0_STCALIB_10MS_ACCURACY_RST    0x0
#define M0_STCALIB_CYCLE_RST            0x0

__INLINE void cpr_ctl_m0_stcalib_pack(uint8_t use_m0_stclk, uint8_t m0_stcalib_10ms_accuracy, uint32_t m0_stcalib_cycle)
{
    ASSERT_ERR(((use_m0_stclk << 25) & ~0x02000000) == 0);
    ASSERT_ERR(((m0_stcalib_10ms_accuracy << 24) & ~0x01000000) == 0);
    ASSERT_ERR(((m0_stcalib_cycle << 0) & ~0x00FFFFFF) == 0);
    CPR_CTL_M0_STCALIB_REG =  (use_m0_stclk << 25) | (m0_stcalib_10ms_accuracy << 24) | (m0_stcalib_cycle << 0);
}

__INLINE void cpr_ctl_m0_stcalib_unpack(uint8_t* use_m0_stclk, uint8_t* m0_stcalib_10ms_accuracy, uint32_t* m0_stcalib_cycle)
{
    uint32_t localVal = CPR_CTL_M0_STCALIB_REG;

    *use_m0_stclk = (localVal & 0x02000000) >> 25;
    *m0_stcalib_10ms_accuracy = (localVal & 0x01000000) >> 24;
    *m0_stcalib_cycle = (localVal & 0x00FFFFFF) >> 0;
}

__INLINE uint8_t cpr_ctl_m0_stcalib__use_m0_stclk__getf(void)
{
    uint32_t localVal = CPR_CTL_M0_STCALIB_REG;
    return ((localVal & 0x02000000) >> 25);
}

__INLINE void cpr_ctl_m0_stcalib__use_m0_stclk__setf(uint8_t use_m0_stclk)
{
    ASSERT_ERR(((use_m0_stclk << 25) & ~0x02000000) == 0);
    CPR_CTL_M0_STCALIB_REG = (CPR_CTL_M0_STCALIB_REG & ~0x02000000) | (use_m0_stclk << 25);
}

__INLINE uint8_t cpr_ctl_m0_stcalib__m0_stcalib_10ms_accuracy__getf(void)
{
    uint32_t localVal = CPR_CTL_M0_STCALIB_REG;
    return ((localVal & 0x01000000) >> 24);
}

__INLINE void cpr_ctl_m0_stcalib__m0_stcalib_10ms_accuracy__setf(uint8_t m0_stcalib_10ms_accuracy)
{
    ASSERT_ERR(((m0_stcalib_10ms_accuracy << 24) & ~0x01000000) == 0);
    CPR_CTL_M0_STCALIB_REG = (CPR_CTL_M0_STCALIB_REG & ~0x01000000) | (m0_stcalib_10ms_accuracy << 24);
}

__INLINE uint32_t cpr_ctl_m0_stcalib__m0_stcalib_cycle__getf(void)
{
    uint32_t localVal = CPR_CTL_M0_STCALIB_REG;
    return ((localVal & 0x00FFFFFF) >> 0);
}

__INLINE void cpr_ctl_m0_stcalib__m0_stcalib_cycle__setf(uint32_t m0_stcalib_cycle)
{
    ASSERT_ERR(((m0_stcalib_cycle << 0) & ~0x00FFFFFF) == 0);
    CPR_CTL_M0_STCALIB_REG = (CPR_CTL_M0_STCALIB_REG & ~0x00FFFFFF) | (m0_stcalib_cycle << 0);
}

/**
 * @brief CPR_CTL_M0_IRQLATENCY register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:00        M0_IRQLATENCY   0x0
 * </pre>
 */
#define CPR_CTL_M0_IRQLATENCY_REG    (*(volatile uint32_t *)(0x40000148))
#define CPR_CTL_M0_IRQLATENCY_ADDR   0x40000148
#define CPR_CTL_M0_IRQLATENCY_OFFSET 0x00000148

__INLINE uint32_t cpr_ctl_m0_irqlatency_get(void)
{
    return CPR_CTL_M0_IRQLATENCY_REG;
}

__INLINE void cpr_ctl_m0_irqlatency_set(uint32_t value)
{
    CPR_CTL_M0_IRQLATENCY_REG = value;
}

// field definitions
#define M0_IRQLATENCY_MASK   0x000000FF
#define M0_IRQLATENCY_LSB    0
#define M0_IRQLATENCY_WIDTH  0x00000008

#define M0_IRQLATENCY_RST    0x0

__INLINE uint8_t cpr_ctl_m0_irqlatency__m0_irqlatency__getf(void)
{
    uint32_t localVal = CPR_CTL_M0_IRQLATENCY_REG;
    ASSERT_ERR((localVal & ~0x000000FF) == 0);
    return (localVal >> 0);
}

__INLINE void cpr_ctl_m0_irqlatency__m0_irqlatency__setf(uint8_t m0_irqlatency)
{
    ASSERT_ERR(((m0_irqlatency << 0) & ~0x000000FF) == 0);
    CPR_CTL_M0_IRQLATENCY_REG = m0_irqlatency << 0;
}

/**
 * @brief CPR_SSI_CTRL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     05       SSI1_MASTER_EN   0
 *     04        SSI1_PROTOCOL   0
 *     01        SSI2_PROTOCOL   0
 *     00        SSI0_PROTOCOL   0
 * </pre>
 */
#define CPR_SSI_CTRL_REG    (*(volatile uint32_t *)(0x40000160))
#define CPR_SSI_CTRL_ADDR   0x40000160
#define CPR_SSI_CTRL_OFFSET 0x00000160

__INLINE uint32_t cpr_ssi_ctrl_get(void)
{
    return CPR_SSI_CTRL_REG;
}

__INLINE void cpr_ssi_ctrl_set(uint32_t value)
{
    CPR_SSI_CTRL_REG = value;
}

// field definitions
#define SSI1_MASTER_EN_BIT    0x00000020
#define SSI1_MASTER_EN_POS    5
#define SSI1_PROTOCOL_BIT     0x00000010
#define SSI1_PROTOCOL_POS     4
#define SSI2_PROTOCOL_BIT     0x00000002
#define SSI2_PROTOCOL_POS     1
#define SSI0_PROTOCOL_BIT     0x00000001
#define SSI0_PROTOCOL_POS     0

#define SSI1_MASTER_EN_RST    0x0
#define SSI1_PROTOCOL_RST     0x0
#define SSI2_PROTOCOL_RST     0x0
#define SSI0_PROTOCOL_RST     0x0

__INLINE void cpr_ssi_ctrl_pack(uint8_t ssi1_master_en, uint8_t ssi1_protocol, uint8_t ssi2_protocol, uint8_t ssi0_protocol)
{
    ASSERT_ERR(((ssi1_master_en << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((ssi1_protocol << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((ssi2_protocol << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((ssi0_protocol << 0) & ~0x00000001) == 0);
    CPR_SSI_CTRL_REG =  (ssi1_master_en << 5) | (ssi1_protocol << 4) | (ssi2_protocol << 1) | (ssi0_protocol << 0);
}

__INLINE void cpr_ssi_ctrl_unpack(uint8_t* ssi1_master_en, uint8_t* ssi1_protocol, uint8_t* ssi2_protocol, uint8_t* ssi0_protocol)
{
    uint32_t localVal = CPR_SSI_CTRL_REG;

    *ssi1_master_en = (localVal & 0x00000020) >> 5;
    *ssi1_protocol = (localVal & 0x00000010) >> 4;
    *ssi2_protocol = (localVal & 0x00000002) >> 1;
    *ssi0_protocol = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cpr_ssi_ctrl__ssi1_master_en__getf(void)
{
    uint32_t localVal = CPR_SSI_CTRL_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void cpr_ssi_ctrl__ssi1_master_en__setf(uint8_t ssi1_master_en)
{
    ASSERT_ERR(((ssi1_master_en << 5) & ~0x00000020) == 0);
    CPR_SSI_CTRL_REG = (CPR_SSI_CTRL_REG & ~0x00000020) | (ssi1_master_en << 5);
}

__INLINE uint8_t cpr_ssi_ctrl__ssi1_protocol__getf(void)
{
    uint32_t localVal = CPR_SSI_CTRL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_ssi_ctrl__ssi1_protocol__setf(uint8_t ssi1_protocol)
{
    ASSERT_ERR(((ssi1_protocol << 4) & ~0x00000010) == 0);
    CPR_SSI_CTRL_REG = (CPR_SSI_CTRL_REG & ~0x00000010) | (ssi1_protocol << 4);
}

__INLINE uint8_t cpr_ssi_ctrl__ssi2_protocol__getf(void)
{
    uint32_t localVal = CPR_SSI_CTRL_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cpr_ssi_ctrl__ssi2_protocol__setf(uint8_t ssi2_protocol)
{
    ASSERT_ERR(((ssi2_protocol << 1) & ~0x00000002) == 0);
    CPR_SSI_CTRL_REG = (CPR_SSI_CTRL_REG & ~0x00000002) | (ssi2_protocol << 1);
}

__INLINE uint8_t cpr_ssi_ctrl__ssi0_protocol__getf(void)
{
    uint32_t localVal = CPR_SSI_CTRL_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_ssi_ctrl__ssi0_protocol__setf(uint8_t ssi0_protocol)
{
    ASSERT_ERR(((ssi0_protocol << 0) & ~0x00000001) == 0);
    CPR_SSI_CTRL_REG = (CPR_SSI_CTRL_REG & ~0x00000001) | (ssi0_protocol << 0);
}

/**
 * @brief CPR_TESTCTRL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:00             TESTCTRL   0x0
 * </pre>
 */
#define CPR_TESTCTRL_REG(i)    (* ((volatile uint32_t *)(0x40000170 + i*CPR_REG_SIZE)) )
#define CPR_TESTCTRL_ADDR(i)   (0x40000170 + i*CPR_REG_SIZE)
#define CPR_TESTCTRL_OFFSET 0x00000170

__INLINE uint32_t cpr_testctrl_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 9);
    return CPR_TESTCTRL_REG(reg_idx);
}

__INLINE void cpr_testctrl_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 9);
    CPR_TESTCTRL_REG(reg_idx) = value;
}

// field definitions
#define TESTCTRL_MASK   0x000000FF
#define TESTCTRL_LSB    0
#define TESTCTRL_WIDTH  0x00000008

#define TESTCTRL_RST    0x0

__INLINE uint8_t cpr_testctrl__testctrl__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 9);
    uint32_t localVal = CPR_TESTCTRL_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x000000FF) == 0);
    return (localVal >> 0);
}

__INLINE void cpr_testctrl__testctrl__setf(uint32_t reg_idx, uint8_t testctrl)
{
    ASSERT_ERR(reg_idx <= 9);
    ASSERT_ERR(((testctrl << 0) & ~0x000000FF) == 0);
    CPR_TESTCTRL_REG(reg_idx) = testctrl << 0;
}

/**
 * @brief CPR_CTL_MUXCTL3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00              MUXCTL3   0x0
 * </pre>
 */
#define CPR_CTL_MUXCTL3_REG    (*(volatile uint32_t *)(0x4000019C))
#define CPR_CTL_MUXCTL3_ADDR   0x4000019C
#define CPR_CTL_MUXCTL3_OFFSET 0x0000019C

__INLINE uint32_t cpr_ctl_muxctl3_get(void)
{
    return CPR_CTL_MUXCTL3_REG;
}

__INLINE void cpr_ctl_muxctl3_set(uint32_t value)
{
    CPR_CTL_MUXCTL3_REG = value;
}

// field definitions
#define MUXCTL3_MASK   0x0000FFFF
#define MUXCTL3_LSB    0
#define MUXCTL3_WIDTH  0x00000010

#define MUXCTL3_RST    0x0

__INLINE uint16_t cpr_ctl_muxctl3__muxctl3__getf(void)
{
    uint32_t localVal = CPR_CTL_MUXCTL3_REG;
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

__INLINE void cpr_ctl_muxctl3__muxctl3__setf(uint16_t muxctl3)
{
    ASSERT_ERR(((muxctl3 << 0) & ~0x0000FFFF) == 0);
    CPR_CTL_MUXCTL3_REG = muxctl3 << 0;
}

/**
 * @brief CPR_RF_REG5 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     28    fmc_rdata_reverse   0
 *     27           can_int_in   0
 *     26             can_test   0
 *     25   can_nint_en_bypass   0
 *     24            can_lp_en   0
 *  22:21       usbphy_usb_ibc   0x0
 *     20     usbphy_rxrcv_inv   0
 *     19     usbphy_rxdpm_inv   0
 *     18     usbphy_txdat_inv   0
 *     17              usb_sel   0
 *  16:00            usb_rwreg   0x0
 * </pre>
 */
#define CPR_RF_REG5_REG    (*(volatile uint32_t *)(0x400001A0))
#define CPR_RF_REG5_ADDR   0x400001A0
#define CPR_RF_REG5_OFFSET 0x000001A0

__INLINE uint32_t cpr_rf_reg5_get(void)
{
    return CPR_RF_REG5_REG;
}

__INLINE void cpr_rf_reg5_set(uint32_t value)
{
    CPR_RF_REG5_REG = value;
}

// field definitions
#define FMC_RDATA_REVERSE_BIT     0x10000000
#define FMC_RDATA_REVERSE_POS     28
#define CAN_INT_IN_BIT            0x08000000
#define CAN_INT_IN_POS            27
#define CAN_TEST_BIT              0x04000000
#define CAN_TEST_POS              26
#define CAN_NINT_EN_BYPASS_BIT    0x02000000
#define CAN_NINT_EN_BYPASS_POS    25
#define CAN_LP_EN_BIT             0x01000000
#define CAN_LP_EN_POS             24
#define USBPHY_USB_IBC_MASK       0x00600000
#define USBPHY_USB_IBC_LSB        21
#define USBPHY_USB_IBC_WIDTH      0x00000002
#define USBPHY_RXRCV_INV_BIT      0x00100000
#define USBPHY_RXRCV_INV_POS      20
#define USBPHY_RXDPM_INV_BIT      0x00080000
#define USBPHY_RXDPM_INV_POS      19
#define USBPHY_TXDAT_INV_BIT      0x00040000
#define USBPHY_TXDAT_INV_POS      18
#define USB_SEL_BIT               0x00020000
#define USB_SEL_POS               17
#define USB_RWREG_MASK            0x0001FFFF
#define USB_RWREG_LSB             0
#define USB_RWREG_WIDTH           0x00000011

#define FMC_RDATA_REVERSE_RST     0x0
#define CAN_INT_IN_RST            0x0
#define CAN_TEST_RST              0x0
#define CAN_NINT_EN_BYPASS_RST    0x0
#define CAN_LP_EN_RST             0x0
#define USBPHY_USB_IBC_RST        0x0
#define USBPHY_RXRCV_INV_RST      0x0
#define USBPHY_RXDPM_INV_RST      0x0
#define USBPHY_TXDAT_INV_RST      0x0
#define USB_SEL_RST               0x0
#define USB_RWREG_RST             0x0

__INLINE void cpr_rf_reg5_pack(uint8_t fmc_rdata_reverse, uint8_t can_int_in, uint8_t can_test, uint8_t can_nint_en_bypass, uint8_t can_lp_en, uint8_t usbphy_usb_ibc, uint8_t usbphy_rxrcv_inv, uint8_t usbphy_rxdpm_inv, uint8_t usbphy_txdat_inv, uint8_t usb_sel, uint32_t usb_rwreg)
{
    ASSERT_ERR(((fmc_rdata_reverse << 28) & ~0x10000000) == 0);
    ASSERT_ERR(((can_int_in << 27) & ~0x08000000) == 0);
    ASSERT_ERR(((can_test << 26) & ~0x04000000) == 0);
    ASSERT_ERR(((can_nint_en_bypass << 25) & ~0x02000000) == 0);
    ASSERT_ERR(((can_lp_en << 24) & ~0x01000000) == 0);
    ASSERT_ERR(((usbphy_usb_ibc << 21) & ~0x00600000) == 0);
    ASSERT_ERR(((usbphy_rxrcv_inv << 20) & ~0x00100000) == 0);
    ASSERT_ERR(((usbphy_rxdpm_inv << 19) & ~0x00080000) == 0);
    ASSERT_ERR(((usbphy_txdat_inv << 18) & ~0x00040000) == 0);
    ASSERT_ERR(((usb_sel << 17) & ~0x00020000) == 0);
    ASSERT_ERR(((usb_rwreg << 0) & ~0x0001FFFF) == 0);
    CPR_RF_REG5_REG =  (fmc_rdata_reverse << 28) | (can_int_in << 27) | (can_test << 26) | (can_nint_en_bypass << 25) | (can_lp_en << 24) | (usbphy_usb_ibc << 21) | (usbphy_rxrcv_inv << 20) | (usbphy_rxdpm_inv << 19) | (usbphy_txdat_inv << 18) | (usb_sel << 17) | (usb_rwreg << 0);
}

__INLINE void cpr_rf_reg5_unpack(uint8_t* fmc_rdata_reverse, uint8_t* can_int_in, uint8_t* can_test, uint8_t* can_nint_en_bypass, uint8_t* can_lp_en, uint8_t* usbphy_usb_ibc, uint8_t* usbphy_rxrcv_inv, uint8_t* usbphy_rxdpm_inv, uint8_t* usbphy_txdat_inv, uint8_t* usb_sel, uint32_t* usb_rwreg)
{
    uint32_t localVal = CPR_RF_REG5_REG;

    *fmc_rdata_reverse = (localVal & 0x10000000) >> 28;
    *can_int_in = (localVal & 0x08000000) >> 27;
    *can_test = (localVal & 0x04000000) >> 26;
    *can_nint_en_bypass = (localVal & 0x02000000) >> 25;
    *can_lp_en = (localVal & 0x01000000) >> 24;
    *usbphy_usb_ibc = (localVal & 0x00600000) >> 21;
    *usbphy_rxrcv_inv = (localVal & 0x00100000) >> 20;
    *usbphy_rxdpm_inv = (localVal & 0x00080000) >> 19;
    *usbphy_txdat_inv = (localVal & 0x00040000) >> 18;
    *usb_sel = (localVal & 0x00020000) >> 17;
    *usb_rwreg = (localVal & 0x0001FFFF) >> 0;
}

__INLINE uint8_t cpr_rf_reg5__fmc_rdata_reverse__getf(void)
{
    uint32_t localVal = CPR_RF_REG5_REG;
    return ((localVal & 0x10000000) >> 28);
}

__INLINE void cpr_rf_reg5__fmc_rdata_reverse__setf(uint8_t fmc_rdata_reverse)
{
    ASSERT_ERR(((fmc_rdata_reverse << 28) & ~0x10000000) == 0);
    CPR_RF_REG5_REG = (CPR_RF_REG5_REG & ~0x10000000) | (fmc_rdata_reverse << 28);
}

__INLINE uint8_t cpr_rf_reg5__can_int_in__getf(void)
{
    uint32_t localVal = CPR_RF_REG5_REG;
    return ((localVal & 0x08000000) >> 27);
}

__INLINE void cpr_rf_reg5__can_int_in__setf(uint8_t can_int_in)
{
    ASSERT_ERR(((can_int_in << 27) & ~0x08000000) == 0);
    CPR_RF_REG5_REG = (CPR_RF_REG5_REG & ~0x08000000) | (can_int_in << 27);
}

__INLINE uint8_t cpr_rf_reg5__can_test__getf(void)
{
    uint32_t localVal = CPR_RF_REG5_REG;
    return ((localVal & 0x04000000) >> 26);
}

__INLINE void cpr_rf_reg5__can_test__setf(uint8_t can_test)
{
    ASSERT_ERR(((can_test << 26) & ~0x04000000) == 0);
    CPR_RF_REG5_REG = (CPR_RF_REG5_REG & ~0x04000000) | (can_test << 26);
}

__INLINE uint8_t cpr_rf_reg5__can_nint_en_bypass__getf(void)
{
    uint32_t localVal = CPR_RF_REG5_REG;
    return ((localVal & 0x02000000) >> 25);
}

__INLINE void cpr_rf_reg5__can_nint_en_bypass__setf(uint8_t can_nint_en_bypass)
{
    ASSERT_ERR(((can_nint_en_bypass << 25) & ~0x02000000) == 0);
    CPR_RF_REG5_REG = (CPR_RF_REG5_REG & ~0x02000000) | (can_nint_en_bypass << 25);
}

__INLINE uint8_t cpr_rf_reg5__can_lp_en__getf(void)
{
    uint32_t localVal = CPR_RF_REG5_REG;
    return ((localVal & 0x01000000) >> 24);
}

__INLINE void cpr_rf_reg5__can_lp_en__setf(uint8_t can_lp_en)
{
    ASSERT_ERR(((can_lp_en << 24) & ~0x01000000) == 0);
    CPR_RF_REG5_REG = (CPR_RF_REG5_REG & ~0x01000000) | (can_lp_en << 24);
}

__INLINE uint8_t cpr_rf_reg5__usbphy_usb_ibc__getf(void)
{
    uint32_t localVal = CPR_RF_REG5_REG;
    return ((localVal & 0x00600000) >> 21);
}

__INLINE void cpr_rf_reg5__usbphy_usb_ibc__setf(uint8_t usbphy_usb_ibc)
{
    ASSERT_ERR(((usbphy_usb_ibc << 21) & ~0x00600000) == 0);
    CPR_RF_REG5_REG = (CPR_RF_REG5_REG & ~0x00600000) | (usbphy_usb_ibc << 21);
}

__INLINE uint8_t cpr_rf_reg5__usbphy_rxrcv_inv__getf(void)
{
    uint32_t localVal = CPR_RF_REG5_REG;
    return ((localVal & 0x00100000) >> 20);
}

__INLINE void cpr_rf_reg5__usbphy_rxrcv_inv__setf(uint8_t usbphy_rxrcv_inv)
{
    ASSERT_ERR(((usbphy_rxrcv_inv << 20) & ~0x00100000) == 0);
    CPR_RF_REG5_REG = (CPR_RF_REG5_REG & ~0x00100000) | (usbphy_rxrcv_inv << 20);
}

__INLINE uint8_t cpr_rf_reg5__usbphy_rxdpm_inv__getf(void)
{
    uint32_t localVal = CPR_RF_REG5_REG;
    return ((localVal & 0x00080000) >> 19);
}

__INLINE void cpr_rf_reg5__usbphy_rxdpm_inv__setf(uint8_t usbphy_rxdpm_inv)
{
    ASSERT_ERR(((usbphy_rxdpm_inv << 19) & ~0x00080000) == 0);
    CPR_RF_REG5_REG = (CPR_RF_REG5_REG & ~0x00080000) | (usbphy_rxdpm_inv << 19);
}

__INLINE uint8_t cpr_rf_reg5__usbphy_txdat_inv__getf(void)
{
    uint32_t localVal = CPR_RF_REG5_REG;
    return ((localVal & 0x00040000) >> 18);
}

__INLINE void cpr_rf_reg5__usbphy_txdat_inv__setf(uint8_t usbphy_txdat_inv)
{
    ASSERT_ERR(((usbphy_txdat_inv << 18) & ~0x00040000) == 0);
    CPR_RF_REG5_REG = (CPR_RF_REG5_REG & ~0x00040000) | (usbphy_txdat_inv << 18);
}

__INLINE uint8_t cpr_rf_reg5__usb_sel__getf(void)
{
    uint32_t localVal = CPR_RF_REG5_REG;
    return ((localVal & 0x00020000) >> 17);
}

__INLINE void cpr_rf_reg5__usb_sel__setf(uint8_t usb_sel)
{
    ASSERT_ERR(((usb_sel << 17) & ~0x00020000) == 0);
    CPR_RF_REG5_REG = (CPR_RF_REG5_REG & ~0x00020000) | (usb_sel << 17);
}

__INLINE uint32_t cpr_rf_reg5__usb_rwreg__getf(void)
{
    uint32_t localVal = CPR_RF_REG5_REG;
    return ((localVal & 0x0001FFFF) >> 0);
}

__INLINE void cpr_rf_reg5__usb_rwreg__setf(uint32_t usb_rwreg)
{
    ASSERT_ERR(((usb_rwreg << 0) & ~0x0001FFFF) == 0);
    CPR_RF_REG5_REG = (CPR_RF_REG5_REG & ~0x0001FFFF) | (usb_rwreg << 0);
}

/**
 * @brief CPR_RF_REG0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     29        rc16m_disalbe   0
 *     28            boot_done   0
 *  27:20          rc16m_rtune   0x0
 *  18:17          rc16m_ctune   0x0
 *     16        rc16m_en_soft   0
 *     15   rf24g_dac_sample_edge   0
 *     14       rf24g_hwagc_en   0
 *     13               rom_ls   0
 *     12               rom_pd   0
 *     11         usbphy_debug   0
 *     10          sel_24g_agc   0
 *     09        sel_24g_hwpin   0
 *     08       BB_BT_AGC_MODE   0
 *     07     BB_WFRX_MODE_SEL   0
 *     06            BB_WB_SEL   0
 *     05      BB_PLL2_480M_EN   0
 *     04       BB_PLL1_64M_EN   0
 *     01            AES_RET1N   0
 *     00            USB_RET1N   0
 * </pre>
 */
#define CPR_RF_REG0_REG    (*(volatile uint32_t *)(0x400001B0))
#define CPR_RF_REG0_ADDR   0x400001B0
#define CPR_RF_REG0_OFFSET 0x000001B0

__INLINE uint32_t cpr_rf_reg0_get(void)
{
    return CPR_RF_REG0_REG;
}

__INLINE void cpr_rf_reg0_set(uint32_t value)
{
    CPR_RF_REG0_REG = value;
}

// field definitions
#define RC_16M_DISALBE_BIT            0x20000000
#define RC_16M_DISALBE_POS            29
#define BOOT_DONE_BIT                 0x10000000
#define BOOT_DONE_POS                 28
#define RC_16M_RTUNE_MASK             0x0FF00000
#define RC_16M_RTUNE_LSB              20
#define RC_16M_RTUNE_WIDTH            0x00000008
#define RC_16M_CTUNE_MASK             0x00060000
#define RC_16M_CTUNE_LSB              17
#define RC_16M_CTUNE_WIDTH            0x00000002
#define RC_16M_EN_SOFT_BIT            0x00010000
#define RC_16M_EN_SOFT_POS            16
#define RF_24G_DAC_SAMPLE_EDGE_BIT    0x00008000
#define RF_24G_DAC_SAMPLE_EDGE_POS    15
#define RF_24G_HWAGC_EN_BIT           0x00004000
#define RF_24G_HWAGC_EN_POS           14
#define ROM_LS_BIT                    0x00002000
#define ROM_LS_POS                    13
#define ROM_PD_BIT                    0x00001000
#define ROM_PD_POS                    12
#define USBPHY_DEBUG_BIT              0x00000800
#define USBPHY_DEBUG_POS              11
#define SEL__24G_AGC_BIT              0x00000400
#define SEL__24G_AGC_POS              10
#define SEL__24G_HWPIN_BIT            0x00000200
#define SEL__24G_HWPIN_POS            9
#define BB_BT_AGC_MODE_BIT            0x00000100
#define BB_BT_AGC_MODE_POS            8
#define BB_WFRX_MODE_SEL_BIT          0x00000080
#define BB_WFRX_MODE_SEL_POS          7
#define BB_WB_SEL_BIT                 0x00000040
#define BB_WB_SEL_POS                 6
#define BB_PLL2_480M_EN_BIT           0x00000020
#define BB_PLL2_480M_EN_POS           5
#define BB_PLL1_64M_EN_BIT            0x00000010
#define BB_PLL1_64M_EN_POS            4
#define AES_RET1N_BIT                 0x00000002
#define AES_RET1N_POS                 1
#define USB_RET1N_BIT                 0x00000001
#define USB_RET1N_POS                 0

#define RC_16M_DISALBE_RST            0x0
#define BOOT_DONE_RST                 0x0
#define RC_16M_RTUNE_RST              0x0
#define RC_16M_CTUNE_RST              0x0
#define RC_16M_EN_SOFT_RST            0x0
#define RF_24G_DAC_SAMPLE_EDGE_RST    0x0
#define RF_24G_HWAGC_EN_RST           0x0
#define ROM_LS_RST                    0x0
#define ROM_PD_RST                    0x0
#define USBPHY_DEBUG_RST              0x0
#define SEL__24G_AGC_RST              0x0
#define SEL__24G_HWPIN_RST            0x0
#define BB_BT_AGC_MODE_RST            0x0
#define BB_WFRX_MODE_SEL_RST          0x0
#define BB_WB_SEL_RST                 0x0
#define BB_PLL2_480M_EN_RST           0x0
#define BB_PLL1_64M_EN_RST            0x0
#define AES_RET1N_RST                 0x0
#define USB_RET1N_RST                 0x0

__INLINE void cpr_rf_reg0_pack(uint8_t rc16m_disalbe, uint8_t boot_done, uint8_t rc16m_rtune, uint8_t rc16m_ctune, uint8_t rc16m_en_soft, uint8_t rf24g_dac_sample_edge, uint8_t rf24g_hwagc_en, uint8_t rom_ls, uint8_t rom_pd, uint8_t usbphy_debug, uint8_t sel_24g_agc, uint8_t sel_24g_hwpin, uint8_t bb_bt_agc_mode, uint8_t bb_wfrx_mode_sel, uint8_t bb_wb_sel, uint8_t bb_pll2_480m_en, uint8_t bb_pll1_64m_en, uint8_t aes_ret1n, uint8_t usb_ret1n)
{
    ASSERT_ERR(((rc16m_disalbe << 29) & ~0x20000000) == 0);
    ASSERT_ERR(((boot_done << 28) & ~0x10000000) == 0);
    ASSERT_ERR(((rc16m_rtune << 20) & ~0x0FF00000) == 0);
    ASSERT_ERR(((rc16m_ctune << 17) & ~0x00060000) == 0);
    ASSERT_ERR(((rc16m_en_soft << 16) & ~0x00010000) == 0);
    ASSERT_ERR(((rf24g_dac_sample_edge << 15) & ~0x00008000) == 0);
    ASSERT_ERR(((rf24g_hwagc_en << 14) & ~0x00004000) == 0);
    ASSERT_ERR(((rom_ls << 13) & ~0x00002000) == 0);
    ASSERT_ERR(((rom_pd << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((usbphy_debug << 11) & ~0x00000800) == 0);
    ASSERT_ERR(((sel_24g_agc << 10) & ~0x00000400) == 0);
    ASSERT_ERR(((sel_24g_hwpin << 9) & ~0x00000200) == 0);
    ASSERT_ERR(((bb_bt_agc_mode << 8) & ~0x00000100) == 0);
    ASSERT_ERR(((bb_wfrx_mode_sel << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((bb_wb_sel << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((bb_pll2_480m_en << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((bb_pll1_64m_en << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((aes_ret1n << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((usb_ret1n << 0) & ~0x00000001) == 0);
    CPR_RF_REG0_REG =  (rc16m_disalbe << 29) | (boot_done << 28) | (rc16m_rtune << 20) | (rc16m_ctune << 17) | (rc16m_en_soft << 16) | (rf24g_dac_sample_edge << 15) | (rf24g_hwagc_en << 14) | (rom_ls << 13) | (rom_pd << 12) | (usbphy_debug << 11) | (sel_24g_agc << 10) | (sel_24g_hwpin << 9) | (bb_bt_agc_mode << 8) | (bb_wfrx_mode_sel << 7) | (bb_wb_sel << 6) | (bb_pll2_480m_en << 5) | (bb_pll1_64m_en << 4) | (aes_ret1n << 1) | (usb_ret1n << 0);
}

__INLINE void cpr_rf_reg0_unpack(uint8_t* rc16m_disalbe, uint8_t* boot_done, uint8_t* rc16m_rtune, uint8_t* rc16m_ctune, uint8_t* rc16m_en_soft, uint8_t* rf24g_dac_sample_edge, uint8_t* rf24g_hwagc_en, uint8_t* rom_ls, uint8_t* rom_pd, uint8_t* usbphy_debug, uint8_t* sel_24g_agc, uint8_t* sel_24g_hwpin, uint8_t* bb_bt_agc_mode, uint8_t* bb_wfrx_mode_sel, uint8_t* bb_wb_sel, uint8_t* bb_pll2_480m_en, uint8_t* bb_pll1_64m_en, uint8_t* aes_ret1n, uint8_t* usb_ret1n)
{
    uint32_t localVal = CPR_RF_REG0_REG;

    *rc16m_disalbe = (localVal & 0x20000000) >> 29;
    *boot_done = (localVal & 0x10000000) >> 28;
    *rc16m_rtune = (localVal & 0x0FF00000) >> 20;
    *rc16m_ctune = (localVal & 0x00060000) >> 17;
    *rc16m_en_soft = (localVal & 0x00010000) >> 16;
    *rf24g_dac_sample_edge = (localVal & 0x00008000) >> 15;
    *rf24g_hwagc_en = (localVal & 0x00004000) >> 14;
    *rom_ls = (localVal & 0x00002000) >> 13;
    *rom_pd = (localVal & 0x00001000) >> 12;
    *usbphy_debug = (localVal & 0x00000800) >> 11;
    *sel_24g_agc = (localVal & 0x00000400) >> 10;
    *sel_24g_hwpin = (localVal & 0x00000200) >> 9;
    *bb_bt_agc_mode = (localVal & 0x00000100) >> 8;
    *bb_wfrx_mode_sel = (localVal & 0x00000080) >> 7;
    *bb_wb_sel = (localVal & 0x00000040) >> 6;
    *bb_pll2_480m_en = (localVal & 0x00000020) >> 5;
    *bb_pll1_64m_en = (localVal & 0x00000010) >> 4;
    *aes_ret1n = (localVal & 0x00000002) >> 1;
    *usb_ret1n = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cpr_rf_reg0__rc_16m_disalbe__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x20000000) >> 29);
}

__INLINE void cpr_rf_reg0__rc_16m_disalbe__setf(uint8_t rc16m_disalbe)
{
    ASSERT_ERR(((rc16m_disalbe << 29) & ~0x20000000) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x20000000) | (rc16m_disalbe << 29);
}

__INLINE uint8_t cpr_rf_reg0__boot_done__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x10000000) >> 28);
}

__INLINE void cpr_rf_reg0__boot_done__setf(uint8_t boot_done)
{
    ASSERT_ERR(((boot_done << 28) & ~0x10000000) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x10000000) | (boot_done << 28);
}

__INLINE uint8_t cpr_rf_reg0__rc_16m_rtune__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x0FF00000) >> 20);
}

__INLINE void cpr_rf_reg0__rc_16m_rtune__setf(uint8_t rc16m_rtune)
{
    ASSERT_ERR(((rc16m_rtune << 20) & ~0x0FF00000) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x0FF00000) | (rc16m_rtune << 20);
}

__INLINE uint8_t cpr_rf_reg0__rc_16m_ctune__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x00060000) >> 17);
}

__INLINE void cpr_rf_reg0__rc_16m_ctune__setf(uint8_t rc16m_ctune)
{
    ASSERT_ERR(((rc16m_ctune << 17) & ~0x00060000) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x00060000) | (rc16m_ctune << 17);
}

__INLINE uint8_t cpr_rf_reg0__rc_16m_en_soft__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x00010000) >> 16);
}

__INLINE void cpr_rf_reg0__rc_16m_en_soft__setf(uint8_t rc16m_en_soft)
{
    ASSERT_ERR(((rc16m_en_soft << 16) & ~0x00010000) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x00010000) | (rc16m_en_soft << 16);
}

__INLINE uint8_t cpr_rf_reg0__rf_24g_dac_sample_edge__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x00008000) >> 15);
}

__INLINE void cpr_rf_reg0__rf_24g_dac_sample_edge__setf(uint8_t rf24g_dac_sample_edge)
{
    ASSERT_ERR(((rf24g_dac_sample_edge << 15) & ~0x00008000) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x00008000) | (rf24g_dac_sample_edge << 15);
}

__INLINE uint8_t cpr_rf_reg0__rf_24g_hwagc_en__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x00004000) >> 14);
}

__INLINE void cpr_rf_reg0__rf_24g_hwagc_en__setf(uint8_t rf24g_hwagc_en)
{
    ASSERT_ERR(((rf24g_hwagc_en << 14) & ~0x00004000) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x00004000) | (rf24g_hwagc_en << 14);
}

__INLINE uint8_t cpr_rf_reg0__rom_ls__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE void cpr_rf_reg0__rom_ls__setf(uint8_t rom_ls)
{
    ASSERT_ERR(((rom_ls << 13) & ~0x00002000) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x00002000) | (rom_ls << 13);
}

__INLINE uint8_t cpr_rf_reg0__rom_pd__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void cpr_rf_reg0__rom_pd__setf(uint8_t rom_pd)
{
    ASSERT_ERR(((rom_pd << 12) & ~0x00001000) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x00001000) | (rom_pd << 12);
}

__INLINE uint8_t cpr_rf_reg0__usbphy_debug__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE void cpr_rf_reg0__usbphy_debug__setf(uint8_t usbphy_debug)
{
    ASSERT_ERR(((usbphy_debug << 11) & ~0x00000800) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x00000800) | (usbphy_debug << 11);
}

__INLINE uint8_t cpr_rf_reg0__sel__24g_agc__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE void cpr_rf_reg0__sel__24g_agc__setf(uint8_t sel_24g_agc)
{
    ASSERT_ERR(((sel_24g_agc << 10) & ~0x00000400) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x00000400) | (sel_24g_agc << 10);
}

__INLINE uint8_t cpr_rf_reg0__sel__24g_hwpin__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE void cpr_rf_reg0__sel__24g_hwpin__setf(uint8_t sel_24g_hwpin)
{
    ASSERT_ERR(((sel_24g_hwpin << 9) & ~0x00000200) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x00000200) | (sel_24g_hwpin << 9);
}

__INLINE uint8_t cpr_rf_reg0__bb_bt_agc_mode__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE void cpr_rf_reg0__bb_bt_agc_mode__setf(uint8_t bb_bt_agc_mode)
{
    ASSERT_ERR(((bb_bt_agc_mode << 8) & ~0x00000100) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x00000100) | (bb_bt_agc_mode << 8);
}

__INLINE uint8_t cpr_rf_reg0__bb_wfrx_mode_sel__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void cpr_rf_reg0__bb_wfrx_mode_sel__setf(uint8_t bb_wfrx_mode_sel)
{
    ASSERT_ERR(((bb_wfrx_mode_sel << 7) & ~0x00000080) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x00000080) | (bb_wfrx_mode_sel << 7);
}

__INLINE uint8_t cpr_rf_reg0__bb_wb_sel__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void cpr_rf_reg0__bb_wb_sel__setf(uint8_t bb_wb_sel)
{
    ASSERT_ERR(((bb_wb_sel << 6) & ~0x00000040) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x00000040) | (bb_wb_sel << 6);
}

__INLINE uint8_t cpr_rf_reg0__bb_pll2_480m_en__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void cpr_rf_reg0__bb_pll2_480m_en__setf(uint8_t bb_pll2_480m_en)
{
    ASSERT_ERR(((bb_pll2_480m_en << 5) & ~0x00000020) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x00000020) | (bb_pll2_480m_en << 5);
}

__INLINE uint8_t cpr_rf_reg0__bb_pll1_64m_en__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_rf_reg0__bb_pll1_64m_en__setf(uint8_t bb_pll1_64m_en)
{
    ASSERT_ERR(((bb_pll1_64m_en << 4) & ~0x00000010) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x00000010) | (bb_pll1_64m_en << 4);
}

__INLINE uint8_t cpr_rf_reg0__aes_ret1n__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cpr_rf_reg0__aes_ret1n__setf(uint8_t aes_ret1n)
{
    ASSERT_ERR(((aes_ret1n << 1) & ~0x00000002) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x00000002) | (aes_ret1n << 1);
}

__INLINE uint8_t cpr_rf_reg0__usb_ret1n__getf(void)
{
    uint32_t localVal = CPR_RF_REG0_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_rf_reg0__usb_ret1n__setf(uint8_t usb_ret1n)
{
    ASSERT_ERR(((usb_ret1n << 0) & ~0x00000001) == 0);
    CPR_RF_REG0_REG = (CPR_RF_REG0_REG & ~0x00000001) | (usb_ret1n << 0);
}

/**
 * @brief CPR_RF_REG1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     28      USB_UTMI_CLK_EN   0
 *  27:24     USB_UTMI_CLK_DIV   0x0
 *     23       CDC_CLK_INV_EN   0
 *     22         CDC_RSTN_REG   0
 *     21       RF24G_RSTN_REG   0
 *     20         USB_RSTN_REG   0
 *     17      CDC_MCLK_GR_UPD   0
 *     16          CDC_HCLK_EN   0
 *     15        RF24G_MCLK_EN   0
 *     14        RF24G_HCLK_EN   0
 *     13          USB_MCLK_EN   0
 *     12          USB_HCLK_EN   0
 *  11:08          CDC_MCLK_GR   0x0
 *  07:04       RF24G_MCLK_DIV   0x0
 *  03:00         USB_MCLK_DIV   0x0
 * </pre>
 */
#define CPR_RF_REG1_REG    (*(volatile uint32_t *)(0x400001B4))
#define CPR_RF_REG1_ADDR   0x400001B4
#define CPR_RF_REG1_OFFSET 0x000001B4

__INLINE uint32_t cpr_rf_reg1_get(void)
{
    return CPR_RF_REG1_REG;
}

__INLINE void cpr_rf_reg1_set(uint32_t value)
{
    CPR_RF_REG1_REG = value;
}

// field definitions
#define USB_UTMI_CLK_EN_BIT     0x10000000
#define USB_UTMI_CLK_EN_POS     28
#define USB_UTMI_CLK_DIV_MASK   0x0F000000
#define USB_UTMI_CLK_DIV_LSB    24
#define USB_UTMI_CLK_DIV_WIDTH  0x00000004
#define CDC_CLK_INV_EN_BIT      0x00800000
#define CDC_CLK_INV_EN_POS      23
#define CDC_RSTN_REG_BIT        0x00400000
#define CDC_RSTN_REG_POS        22
#define RF24G_RSTN_REG_BIT      0x00200000
#define RF24G_RSTN_REG_POS      21
#define USB_RSTN_REG_BIT        0x00100000
#define USB_RSTN_REG_POS        20
#define CDC_MCLK_GR_UPD_BIT     0x00020000
#define CDC_MCLK_GR_UPD_POS     17
#define CDC_HCLK_EN_BIT         0x00010000
#define CDC_HCLK_EN_POS         16
#define RF24G_MCLK_EN_BIT       0x00008000
#define RF24G_MCLK_EN_POS       15
#define RF24G_HCLK_EN_BIT       0x00004000
#define RF24G_HCLK_EN_POS       14
#define USB_MCLK_EN_BIT         0x00002000
#define USB_MCLK_EN_POS         13
#define USB_HCLK_EN_BIT         0x00001000
#define USB_HCLK_EN_POS         12
#define CDC_MCLK_GR_MASK        0x00000F00
#define CDC_MCLK_GR_LSB         8
#define CDC_MCLK_GR_WIDTH       0x00000004
#define RF24G_MCLK_DIV_MASK     0x000000F0
#define RF24G_MCLK_DIV_LSB      4
#define RF24G_MCLK_DIV_WIDTH    0x00000004
#define USB_MCLK_DIV_MASK       0x0000000F
#define USB_MCLK_DIV_LSB        0
#define USB_MCLK_DIV_WIDTH      0x00000004

#define USB_UTMI_CLK_EN_RST     0x0
#define USB_UTMI_CLK_DIV_RST    0x0
#define CDC_CLK_INV_EN_RST      0x0
#define CDC_RSTN_REG_RST        0x0
#define RF24G_RSTN_REG_RST      0x0
#define USB_RSTN_REG_RST        0x0
#define CDC_MCLK_GR_UPD_RST     0x0
#define CDC_HCLK_EN_RST         0x0
#define RF24G_MCLK_EN_RST       0x0
#define RF24G_HCLK_EN_RST       0x0
#define USB_MCLK_EN_RST         0x0
#define USB_HCLK_EN_RST         0x0
#define CDC_MCLK_GR_RST         0x0
#define RF24G_MCLK_DIV_RST      0x0
#define USB_MCLK_DIV_RST        0x0

__INLINE void cpr_rf_reg1_pack(uint8_t usb_utmi_clk_en, uint8_t usb_utmi_clk_div, uint8_t cdc_clk_inv_en, uint8_t cdc_rstn_reg, uint8_t rf24g_rstn_reg, uint8_t usb_rstn_reg, uint8_t cdc_mclk_gr_upd, uint8_t cdc_hclk_en, uint8_t rf24g_mclk_en, uint8_t rf24g_hclk_en, uint8_t usb_mclk_en, uint8_t usb_hclk_en, uint8_t cdc_mclk_gr, uint8_t rf24g_mclk_div, uint8_t usb_mclk_div)
{
    ASSERT_ERR(((usb_utmi_clk_en << 28) & ~0x10000000) == 0);
    ASSERT_ERR(((usb_utmi_clk_div << 24) & ~0x0F000000) == 0);
    ASSERT_ERR(((cdc_clk_inv_en << 23) & ~0x00800000) == 0);
    ASSERT_ERR(((cdc_rstn_reg << 22) & ~0x00400000) == 0);
    ASSERT_ERR(((rf24g_rstn_reg << 21) & ~0x00200000) == 0);
    ASSERT_ERR(((usb_rstn_reg << 20) & ~0x00100000) == 0);
    ASSERT_ERR(((cdc_mclk_gr_upd << 17) & ~0x00020000) == 0);
    ASSERT_ERR(((cdc_hclk_en << 16) & ~0x00010000) == 0);
    ASSERT_ERR(((rf24g_mclk_en << 15) & ~0x00008000) == 0);
    ASSERT_ERR(((rf24g_hclk_en << 14) & ~0x00004000) == 0);
    ASSERT_ERR(((usb_mclk_en << 13) & ~0x00002000) == 0);
    ASSERT_ERR(((usb_hclk_en << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((cdc_mclk_gr << 8) & ~0x00000F00) == 0);
    ASSERT_ERR(((rf24g_mclk_div << 4) & ~0x000000F0) == 0);
    ASSERT_ERR(((usb_mclk_div << 0) & ~0x0000000F) == 0);
    CPR_RF_REG1_REG =  (usb_utmi_clk_en << 28) | (usb_utmi_clk_div << 24) | (cdc_clk_inv_en << 23) | (cdc_rstn_reg << 22) | (rf24g_rstn_reg << 21) | (usb_rstn_reg << 20) | (cdc_mclk_gr_upd << 17) | (cdc_hclk_en << 16) | (rf24g_mclk_en << 15) | (rf24g_hclk_en << 14) | (usb_mclk_en << 13) | (usb_hclk_en << 12) | (cdc_mclk_gr << 8) | (rf24g_mclk_div << 4) | (usb_mclk_div << 0);
}

__INLINE void cpr_rf_reg1_unpack(uint8_t* usb_utmi_clk_en, uint8_t* usb_utmi_clk_div, uint8_t* cdc_clk_inv_en, uint8_t* cdc_rstn_reg, uint8_t* rf24g_rstn_reg, uint8_t* usb_rstn_reg, uint8_t* cdc_mclk_gr_upd, uint8_t* cdc_hclk_en, uint8_t* rf24g_mclk_en, uint8_t* rf24g_hclk_en, uint8_t* usb_mclk_en, uint8_t* usb_hclk_en, uint8_t* cdc_mclk_gr, uint8_t* rf24g_mclk_div, uint8_t* usb_mclk_div)
{
    uint32_t localVal = CPR_RF_REG1_REG;

    *usb_utmi_clk_en = (localVal & 0x10000000) >> 28;
    *usb_utmi_clk_div = (localVal & 0x0F000000) >> 24;
    *cdc_clk_inv_en = (localVal & 0x00800000) >> 23;
    *cdc_rstn_reg = (localVal & 0x00400000) >> 22;
    *rf24g_rstn_reg = (localVal & 0x00200000) >> 21;
    *usb_rstn_reg = (localVal & 0x00100000) >> 20;
    *cdc_mclk_gr_upd = (localVal & 0x00020000) >> 17;
    *cdc_hclk_en = (localVal & 0x00010000) >> 16;
    *rf24g_mclk_en = (localVal & 0x00008000) >> 15;
    *rf24g_hclk_en = (localVal & 0x00004000) >> 14;
    *usb_mclk_en = (localVal & 0x00002000) >> 13;
    *usb_hclk_en = (localVal & 0x00001000) >> 12;
    *cdc_mclk_gr = (localVal & 0x00000F00) >> 8;
    *rf24g_mclk_div = (localVal & 0x000000F0) >> 4;
    *usb_mclk_div = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cpr_rf_reg1__usb_utmi_clk_en__getf(void)
{
    uint32_t localVal = CPR_RF_REG1_REG;
    return ((localVal & 0x10000000) >> 28);
}

__INLINE void cpr_rf_reg1__usb_utmi_clk_en__setf(uint8_t usb_utmi_clk_en)
{
    ASSERT_ERR(((usb_utmi_clk_en << 28) & ~0x10000000) == 0);
    CPR_RF_REG1_REG = (CPR_RF_REG1_REG & ~0x10000000) | (usb_utmi_clk_en << 28);
}

__INLINE uint8_t cpr_rf_reg1__usb_utmi_clk_div__getf(void)
{
    uint32_t localVal = CPR_RF_REG1_REG;
    return ((localVal & 0x0F000000) >> 24);
}

__INLINE void cpr_rf_reg1__usb_utmi_clk_div__setf(uint8_t usb_utmi_clk_div)
{
    ASSERT_ERR(((usb_utmi_clk_div << 24) & ~0x0F000000) == 0);
    CPR_RF_REG1_REG = (CPR_RF_REG1_REG & ~0x0F000000) | (usb_utmi_clk_div << 24);
}

__INLINE uint8_t cpr_rf_reg1__cdc_clk_inv_en__getf(void)
{
    uint32_t localVal = CPR_RF_REG1_REG;
    return ((localVal & 0x00800000) >> 23);
}

__INLINE void cpr_rf_reg1__cdc_clk_inv_en__setf(uint8_t cdc_clk_inv_en)
{
    ASSERT_ERR(((cdc_clk_inv_en << 23) & ~0x00800000) == 0);
    CPR_RF_REG1_REG = (CPR_RF_REG1_REG & ~0x00800000) | (cdc_clk_inv_en << 23);
}

__INLINE uint8_t cpr_rf_reg1__cdc_rstn_reg__getf(void)
{
    uint32_t localVal = CPR_RF_REG1_REG;
    return ((localVal & 0x00400000) >> 22);
}

__INLINE void cpr_rf_reg1__cdc_rstn_reg__setf(uint8_t cdc_rstn_reg)
{
    ASSERT_ERR(((cdc_rstn_reg << 22) & ~0x00400000) == 0);
    CPR_RF_REG1_REG = (CPR_RF_REG1_REG & ~0x00400000) | (cdc_rstn_reg << 22);
}

__INLINE uint8_t cpr_rf_reg1__rf24g_rstn_reg__getf(void)
{
    uint32_t localVal = CPR_RF_REG1_REG;
    return ((localVal & 0x00200000) >> 21);
}

__INLINE void cpr_rf_reg1__rf24g_rstn_reg__setf(uint8_t rf24g_rstn_reg)
{
    ASSERT_ERR(((rf24g_rstn_reg << 21) & ~0x00200000) == 0);
    CPR_RF_REG1_REG = (CPR_RF_REG1_REG & ~0x00200000) | (rf24g_rstn_reg << 21);
}

__INLINE uint8_t cpr_rf_reg1__usb_rstn_reg__getf(void)
{
    uint32_t localVal = CPR_RF_REG1_REG;
    return ((localVal & 0x00100000) >> 20);
}

__INLINE void cpr_rf_reg1__usb_rstn_reg__setf(uint8_t usb_rstn_reg)
{
    ASSERT_ERR(((usb_rstn_reg << 20) & ~0x00100000) == 0);
    CPR_RF_REG1_REG = (CPR_RF_REG1_REG & ~0x00100000) | (usb_rstn_reg << 20);
}

__INLINE uint8_t cpr_rf_reg1__cdc_mclk_gr_upd__getf(void)
{
    uint32_t localVal = CPR_RF_REG1_REG;
    return ((localVal & 0x00020000) >> 17);
}

__INLINE void cpr_rf_reg1__cdc_mclk_gr_upd__setf(uint8_t cdc_mclk_gr_upd)
{
    ASSERT_ERR(((cdc_mclk_gr_upd << 17) & ~0x00020000) == 0);
    CPR_RF_REG1_REG = (CPR_RF_REG1_REG & ~0x00020000) | (cdc_mclk_gr_upd << 17);
}

__INLINE uint8_t cpr_rf_reg1__cdc_hclk_en__getf(void)
{
    uint32_t localVal = CPR_RF_REG1_REG;
    return ((localVal & 0x00010000) >> 16);
}

__INLINE void cpr_rf_reg1__cdc_hclk_en__setf(uint8_t cdc_hclk_en)
{
    ASSERT_ERR(((cdc_hclk_en << 16) & ~0x00010000) == 0);
    CPR_RF_REG1_REG = (CPR_RF_REG1_REG & ~0x00010000) | (cdc_hclk_en << 16);
}

__INLINE uint8_t cpr_rf_reg1__rf24g_mclk_en__getf(void)
{
    uint32_t localVal = CPR_RF_REG1_REG;
    return ((localVal & 0x00008000) >> 15);
}

__INLINE void cpr_rf_reg1__rf24g_mclk_en__setf(uint8_t rf24g_mclk_en)
{
    ASSERT_ERR(((rf24g_mclk_en << 15) & ~0x00008000) == 0);
    CPR_RF_REG1_REG = (CPR_RF_REG1_REG & ~0x00008000) | (rf24g_mclk_en << 15);
}

__INLINE uint8_t cpr_rf_reg1__rf24g_hclk_en__getf(void)
{
    uint32_t localVal = CPR_RF_REG1_REG;
    return ((localVal & 0x00004000) >> 14);
}

__INLINE void cpr_rf_reg1__rf24g_hclk_en__setf(uint8_t rf24g_hclk_en)
{
    ASSERT_ERR(((rf24g_hclk_en << 14) & ~0x00004000) == 0);
    CPR_RF_REG1_REG = (CPR_RF_REG1_REG & ~0x00004000) | (rf24g_hclk_en << 14);
}

__INLINE uint8_t cpr_rf_reg1__usb_mclk_en__getf(void)
{
    uint32_t localVal = CPR_RF_REG1_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE void cpr_rf_reg1__usb_mclk_en__setf(uint8_t usb_mclk_en)
{
    ASSERT_ERR(((usb_mclk_en << 13) & ~0x00002000) == 0);
    CPR_RF_REG1_REG = (CPR_RF_REG1_REG & ~0x00002000) | (usb_mclk_en << 13);
}

__INLINE uint8_t cpr_rf_reg1__usb_hclk_en__getf(void)
{
    uint32_t localVal = CPR_RF_REG1_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void cpr_rf_reg1__usb_hclk_en__setf(uint8_t usb_hclk_en)
{
    ASSERT_ERR(((usb_hclk_en << 12) & ~0x00001000) == 0);
    CPR_RF_REG1_REG = (CPR_RF_REG1_REG & ~0x00001000) | (usb_hclk_en << 12);
}

__INLINE uint8_t cpr_rf_reg1__cdc_mclk_gr__getf(void)
{
    uint32_t localVal = CPR_RF_REG1_REG;
    return ((localVal & 0x00000F00) >> 8);
}

__INLINE void cpr_rf_reg1__cdc_mclk_gr__setf(uint8_t cdc_mclk_gr)
{
    ASSERT_ERR(((cdc_mclk_gr << 8) & ~0x00000F00) == 0);
    CPR_RF_REG1_REG = (CPR_RF_REG1_REG & ~0x00000F00) | (cdc_mclk_gr << 8);
}

__INLINE uint8_t cpr_rf_reg1__rf24g_mclk_div__getf(void)
{
    uint32_t localVal = CPR_RF_REG1_REG;
    return ((localVal & 0x000000F0) >> 4);
}

__INLINE void cpr_rf_reg1__rf24g_mclk_div__setf(uint8_t rf24g_mclk_div)
{
    ASSERT_ERR(((rf24g_mclk_div << 4) & ~0x000000F0) == 0);
    CPR_RF_REG1_REG = (CPR_RF_REG1_REG & ~0x000000F0) | (rf24g_mclk_div << 4);
}

__INLINE uint8_t cpr_rf_reg1__usb_mclk_div__getf(void)
{
    uint32_t localVal = CPR_RF_REG1_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cpr_rf_reg1__usb_mclk_div__setf(uint8_t usb_mclk_div)
{
    ASSERT_ERR(((usb_mclk_div << 0) & ~0x0000000F) == 0);
    CPR_RF_REG1_REG = (CPR_RF_REG1_REG & ~0x0000000F) | (usb_mclk_div << 0);
}

/**
 * @brief CPR_RF_REG2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:16         CDC_MCLK_MUL   0x0
 *  15:00         CDC_MCLK_DIV   0x0
 * </pre>
 */
#define CPR_RF_REG2_REG    (*(volatile uint32_t *)(0x400001B8))
#define CPR_RF_REG2_ADDR   0x400001B8
#define CPR_RF_REG2_OFFSET 0x000001B8

__INLINE uint32_t cpr_rf_reg2_get(void)
{
    return CPR_RF_REG2_REG;
}

__INLINE void cpr_rf_reg2_set(uint32_t value)
{
    CPR_RF_REG2_REG = value;
}

// field definitions
#define CDC_MCLK_MUL_MASK   0xFFFF0000
#define CDC_MCLK_MUL_LSB    16
#define CDC_MCLK_MUL_WIDTH  0x00000010
#define CDC_MCLK_DIV_MASK   0x0000FFFF
#define CDC_MCLK_DIV_LSB    0
#define CDC_MCLK_DIV_WIDTH  0x00000010

#define CDC_MCLK_MUL_RST    0x0
#define CDC_MCLK_DIV_RST    0x0

__INLINE void cpr_rf_reg2_pack(uint16_t cdc_mclk_mul, uint16_t cdc_mclk_div)
{
    ASSERT_ERR(((cdc_mclk_mul << 16) & ~0xFFFF0000) == 0);
    ASSERT_ERR(((cdc_mclk_div << 0) & ~0x0000FFFF) == 0);
    CPR_RF_REG2_REG =  (cdc_mclk_mul << 16) | (cdc_mclk_div << 0);
}

__INLINE void cpr_rf_reg2_unpack(uint16_t* cdc_mclk_mul, uint16_t* cdc_mclk_div)
{
    uint32_t localVal = CPR_RF_REG2_REG;

    *cdc_mclk_mul = (localVal & 0xFFFF0000) >> 16;
    *cdc_mclk_div = (localVal & 0x0000FFFF) >> 0;
}

__INLINE uint16_t cpr_rf_reg2__cdc_mclk_mul__getf(void)
{
    uint32_t localVal = CPR_RF_REG2_REG;
    return ((localVal & 0xFFFF0000) >> 16);
}

__INLINE void cpr_rf_reg2__cdc_mclk_mul__setf(uint16_t cdc_mclk_mul)
{
    ASSERT_ERR(((cdc_mclk_mul << 16) & ~0xFFFF0000) == 0);
    CPR_RF_REG2_REG = (CPR_RF_REG2_REG & ~0xFFFF0000) | (cdc_mclk_mul << 16);
}

__INLINE uint16_t cpr_rf_reg2__cdc_mclk_div__getf(void)
{
    uint32_t localVal = CPR_RF_REG2_REG;
    return ((localVal & 0x0000FFFF) >> 0);
}

__INLINE void cpr_rf_reg2__cdc_mclk_div__setf(uint16_t cdc_mclk_div)
{
    ASSERT_ERR(((cdc_mclk_div << 0) & ~0x0000FFFF) == 0);
    CPR_RF_REG2_REG = (CPR_RF_REG2_REG & ~0x0000FFFF) | (cdc_mclk_div << 0);
}

/**
 * @brief CPR_OPA_CTRL_REG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     28             micgain2   0
 *  27:24                volr2   0x0
 *  23:19               resadj   0x0
 *  18:17             cmp_ctrl   0x0
 *  16:15              cmp_ibc   0x0
 *     14            bg5v_ctrl   0
 *     13       en_temp_sensor   0
 *     12               pdbias   0
 *  11:08                 volr   0x0
 *  07:05             opa_ctrl   0x0
 *     04                pdopa   0
 *  03:00              micgain   0x0
 * </pre>
 */
#define CPR_OPA_CTRL_REG_REG    (*(volatile uint32_t *)(0x400001BC))
#define CPR_OPA_CTRL_REG_ADDR   0x400001BC
#define CPR_OPA_CTRL_REG_OFFSET 0x000001BC

__INLINE uint32_t cpr_opa_ctrl_reg_get(void)
{
    return CPR_OPA_CTRL_REG_REG;
}

__INLINE void cpr_opa_ctrl_reg_set(uint32_t value)
{
    CPR_OPA_CTRL_REG_REG = value;
}

// field definitions
#define MICGAIN_2_BIT         0x10000000
#define MICGAIN_2_POS         28
#define VOLR_2_MASK           0x0F000000
#define VOLR_2_LSB            24
#define VOLR_2_WIDTH          0x00000004
#define RESADJ_MASK           0x00F80000
#define RESADJ_LSB            19
#define RESADJ_WIDTH          0x00000005
#define CMP_CTRL_MASK         0x00060000
#define CMP_CTRL_LSB          17
#define CMP_CTRL_WIDTH        0x00000002
#define CMP_IBC_MASK          0x00018000
#define CMP_IBC_LSB           15
#define CMP_IBC_WIDTH         0x00000002
#define BG_5V_CTRL_BIT        0x00004000
#define BG_5V_CTRL_POS        14
#define EN_TEMP_SENSOR_BIT    0x00002000
#define EN_TEMP_SENSOR_POS    13
#define PDBIAS_BIT            0x00001000
#define PDBIAS_POS            12
#define VOLR_MASK             0x00000F00
#define VOLR_LSB              8
#define VOLR_WIDTH            0x00000004
#define OPA_CTRL_MASK         0x000000E0
#define OPA_CTRL_LSB          5
#define OPA_CTRL_WIDTH        0x00000003
#define PDOPA_BIT             0x00000010
#define PDOPA_POS             4
#define MICGAIN_MASK          0x0000000F
#define MICGAIN_LSB           0
#define MICGAIN_WIDTH         0x00000004

#define MICGAIN_2_RST         0x0
#define VOLR_2_RST            0x0
#define RESADJ_RST            0x0
#define CMP_CTRL_RST          0x0
#define CMP_IBC_RST           0x0
#define BG_5V_CTRL_RST        0x0
#define EN_TEMP_SENSOR_RST    0x0
#define PDBIAS_RST            0x0
#define VOLR_RST              0x0
#define OPA_CTRL_RST          0x0
#define PDOPA_RST             0x0
#define MICGAIN_RST           0x0

__INLINE void cpr_opa_ctrl_reg_pack(uint8_t micgain2, uint8_t volr2, uint8_t resadj, uint8_t cmp_ctrl, uint8_t cmp_ibc, uint8_t bg5v_ctrl, uint8_t en_temp_sensor, uint8_t pdbias, uint8_t volr, uint8_t opa_ctrl, uint8_t pdopa, uint8_t micgain)
{
    ASSERT_ERR(((micgain2 << 28) & ~0x10000000) == 0);
    ASSERT_ERR(((volr2 << 24) & ~0x0F000000) == 0);
    ASSERT_ERR(((resadj << 19) & ~0x00F80000) == 0);
    ASSERT_ERR(((cmp_ctrl << 17) & ~0x00060000) == 0);
    ASSERT_ERR(((cmp_ibc << 15) & ~0x00018000) == 0);
    ASSERT_ERR(((bg5v_ctrl << 14) & ~0x00004000) == 0);
    ASSERT_ERR(((en_temp_sensor << 13) & ~0x00002000) == 0);
    ASSERT_ERR(((pdbias << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((volr << 8) & ~0x00000F00) == 0);
    ASSERT_ERR(((opa_ctrl << 5) & ~0x000000E0) == 0);
    ASSERT_ERR(((pdopa << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((micgain << 0) & ~0x0000000F) == 0);
    CPR_OPA_CTRL_REG_REG =  (micgain2 << 28) | (volr2 << 24) | (resadj << 19) | (cmp_ctrl << 17) | (cmp_ibc << 15) | (bg5v_ctrl << 14) | (en_temp_sensor << 13) | (pdbias << 12) | (volr << 8) | (opa_ctrl << 5) | (pdopa << 4) | (micgain << 0);
}

__INLINE void cpr_opa_ctrl_reg_unpack(uint8_t* micgain2, uint8_t* volr2, uint8_t* resadj, uint8_t* cmp_ctrl, uint8_t* cmp_ibc, uint8_t* bg5v_ctrl, uint8_t* en_temp_sensor, uint8_t* pdbias, uint8_t* volr, uint8_t* opa_ctrl, uint8_t* pdopa, uint8_t* micgain)
{
    uint32_t localVal = CPR_OPA_CTRL_REG_REG;

    *micgain2 = (localVal & 0x10000000) >> 28;
    *volr2 = (localVal & 0x0F000000) >> 24;
    *resadj = (localVal & 0x00F80000) >> 19;
    *cmp_ctrl = (localVal & 0x00060000) >> 17;
    *cmp_ibc = (localVal & 0x00018000) >> 15;
    *bg5v_ctrl = (localVal & 0x00004000) >> 14;
    *en_temp_sensor = (localVal & 0x00002000) >> 13;
    *pdbias = (localVal & 0x00001000) >> 12;
    *volr = (localVal & 0x00000F00) >> 8;
    *opa_ctrl = (localVal & 0x000000E0) >> 5;
    *pdopa = (localVal & 0x00000010) >> 4;
    *micgain = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cpr_opa_ctrl_reg__micgain_2__getf(void)
{
    uint32_t localVal = CPR_OPA_CTRL_REG_REG;
    return ((localVal & 0x10000000) >> 28);
}

__INLINE void cpr_opa_ctrl_reg__micgain_2__setf(uint8_t micgain2)
{
    ASSERT_ERR(((micgain2 << 28) & ~0x10000000) == 0);
    CPR_OPA_CTRL_REG_REG = (CPR_OPA_CTRL_REG_REG & ~0x10000000) | (micgain2 << 28);
}

__INLINE uint8_t cpr_opa_ctrl_reg__volr_2__getf(void)
{
    uint32_t localVal = CPR_OPA_CTRL_REG_REG;
    return ((localVal & 0x0F000000) >> 24);
}

__INLINE void cpr_opa_ctrl_reg__volr_2__setf(uint8_t volr2)
{
    ASSERT_ERR(((volr2 << 24) & ~0x0F000000) == 0);
    CPR_OPA_CTRL_REG_REG = (CPR_OPA_CTRL_REG_REG & ~0x0F000000) | (volr2 << 24);
}

__INLINE uint8_t cpr_opa_ctrl_reg__resadj__getf(void)
{
    uint32_t localVal = CPR_OPA_CTRL_REG_REG;
    return ((localVal & 0x00F80000) >> 19);
}

__INLINE void cpr_opa_ctrl_reg__resadj__setf(uint8_t resadj)
{
    ASSERT_ERR(((resadj << 19) & ~0x00F80000) == 0);
    CPR_OPA_CTRL_REG_REG = (CPR_OPA_CTRL_REG_REG & ~0x00F80000) | (resadj << 19);
}

__INLINE uint8_t cpr_opa_ctrl_reg__cmp_ctrl__getf(void)
{
    uint32_t localVal = CPR_OPA_CTRL_REG_REG;
    return ((localVal & 0x00060000) >> 17);
}

__INLINE void cpr_opa_ctrl_reg__cmp_ctrl__setf(uint8_t cmp_ctrl)
{
    ASSERT_ERR(((cmp_ctrl << 17) & ~0x00060000) == 0);
    CPR_OPA_CTRL_REG_REG = (CPR_OPA_CTRL_REG_REG & ~0x00060000) | (cmp_ctrl << 17);
}

__INLINE uint8_t cpr_opa_ctrl_reg__cmp_ibc__getf(void)
{
    uint32_t localVal = CPR_OPA_CTRL_REG_REG;
    return ((localVal & 0x00018000) >> 15);
}

__INLINE void cpr_opa_ctrl_reg__cmp_ibc__setf(uint8_t cmp_ibc)
{
    ASSERT_ERR(((cmp_ibc << 15) & ~0x00018000) == 0);
    CPR_OPA_CTRL_REG_REG = (CPR_OPA_CTRL_REG_REG & ~0x00018000) | (cmp_ibc << 15);
}

__INLINE uint8_t cpr_opa_ctrl_reg__bg_5v_ctrl__getf(void)
{
    uint32_t localVal = CPR_OPA_CTRL_REG_REG;
    return ((localVal & 0x00004000) >> 14);
}

__INLINE void cpr_opa_ctrl_reg__bg_5v_ctrl__setf(uint8_t bg5v_ctrl)
{
    ASSERT_ERR(((bg5v_ctrl << 14) & ~0x00004000) == 0);
    CPR_OPA_CTRL_REG_REG = (CPR_OPA_CTRL_REG_REG & ~0x00004000) | (bg5v_ctrl << 14);
}

__INLINE uint8_t cpr_opa_ctrl_reg__en_temp_sensor__getf(void)
{
    uint32_t localVal = CPR_OPA_CTRL_REG_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE void cpr_opa_ctrl_reg__en_temp_sensor__setf(uint8_t en_temp_sensor)
{
    ASSERT_ERR(((en_temp_sensor << 13) & ~0x00002000) == 0);
    CPR_OPA_CTRL_REG_REG = (CPR_OPA_CTRL_REG_REG & ~0x00002000) | (en_temp_sensor << 13);
}

__INLINE uint8_t cpr_opa_ctrl_reg__pdbias__getf(void)
{
    uint32_t localVal = CPR_OPA_CTRL_REG_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void cpr_opa_ctrl_reg__pdbias__setf(uint8_t pdbias)
{
    ASSERT_ERR(((pdbias << 12) & ~0x00001000) == 0);
    CPR_OPA_CTRL_REG_REG = (CPR_OPA_CTRL_REG_REG & ~0x00001000) | (pdbias << 12);
}

__INLINE uint8_t cpr_opa_ctrl_reg__volr__getf(void)
{
    uint32_t localVal = CPR_OPA_CTRL_REG_REG;
    return ((localVal & 0x00000F00) >> 8);
}

__INLINE void cpr_opa_ctrl_reg__volr__setf(uint8_t volr)
{
    ASSERT_ERR(((volr << 8) & ~0x00000F00) == 0);
    CPR_OPA_CTRL_REG_REG = (CPR_OPA_CTRL_REG_REG & ~0x00000F00) | (volr << 8);
}

__INLINE uint8_t cpr_opa_ctrl_reg__opa_ctrl__getf(void)
{
    uint32_t localVal = CPR_OPA_CTRL_REG_REG;
    return ((localVal & 0x000000E0) >> 5);
}

__INLINE void cpr_opa_ctrl_reg__opa_ctrl__setf(uint8_t opa_ctrl)
{
    ASSERT_ERR(((opa_ctrl << 5) & ~0x000000E0) == 0);
    CPR_OPA_CTRL_REG_REG = (CPR_OPA_CTRL_REG_REG & ~0x000000E0) | (opa_ctrl << 5);
}

__INLINE uint8_t cpr_opa_ctrl_reg__pdopa__getf(void)
{
    uint32_t localVal = CPR_OPA_CTRL_REG_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_opa_ctrl_reg__pdopa__setf(uint8_t pdopa)
{
    ASSERT_ERR(((pdopa << 4) & ~0x00000010) == 0);
    CPR_OPA_CTRL_REG_REG = (CPR_OPA_CTRL_REG_REG & ~0x00000010) | (pdopa << 4);
}

__INLINE uint8_t cpr_opa_ctrl_reg__micgain__getf(void)
{
    uint32_t localVal = CPR_OPA_CTRL_REG_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cpr_opa_ctrl_reg__micgain__setf(uint8_t micgain)
{
    ASSERT_ERR(((micgain << 0) & ~0x0000000F) == 0);
    CPR_OPA_CTRL_REG_REG = (CPR_OPA_CTRL_REG_REG & ~0x0000000F) | (micgain << 0);
}

/**
 * @brief CPR_UART2_CLK_GRCTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     05        UART2_PCLK_EN   0
 *     04     UART2_CLK_GR_UPD   0
 *  03:00         UART2_CLK_GR   0x0
 * </pre>
 */
#define CPR_UART2_CLK_GRCTL_REG    (*(volatile uint32_t *)(0x40000250))
#define CPR_UART2_CLK_GRCTL_ADDR   0x40000250
#define CPR_UART2_CLK_GRCTL_OFFSET 0x00000250

__INLINE uint32_t cpr_uart2_clk_grctl_get(void)
{
    return CPR_UART2_CLK_GRCTL_REG;
}

__INLINE void cpr_uart2_clk_grctl_set(uint32_t value)
{
    CPR_UART2_CLK_GRCTL_REG = (value | ((uint32_t)0xffff << 16));
}

// field definitions
#define UART2_PCLK_EN_BIT       0x00000020
#define UART2_PCLK_EN_POS       5
#define UART2_CLK_GR_UPD_BIT    0x00000010
#define UART2_CLK_GR_UPD_POS    4
#define UART2_CLK_GR_MASK       0x0000000F
#define UART2_CLK_GR_LSB        0
#define UART2_CLK_GR_WIDTH      0x00000004

#define UART2_PCLK_EN_RST       0x0
#define UART2_CLK_GR_UPD_RST    0x0
#define UART2_CLK_GR_RST        0x0

__INLINE void cpr_uart2_clk_grctl_pack(uint8_t uart2_pclk_en, uint8_t uart2_clk_gr_upd, uint8_t uart2_clk_gr)
{
    ASSERT_ERR(((uart2_pclk_en << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((uart2_clk_gr_upd << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((uart2_clk_gr << 0) & ~0x0000000F) == 0);
    CPR_UART2_CLK_GRCTL_REG =  ((uart2_pclk_en << 5) | ((uint32_t)0x20 << 16)) | ((uart2_clk_gr_upd << 4) | ((uint32_t)0x10 << 16)) | ((uart2_clk_gr << 0) | ((uint32_t)0xF << 16));
}

__INLINE void cpr_uart2_clk_grctl_unpack(uint8_t* uart2_pclk_en, uint8_t* uart2_clk_gr_upd, uint8_t* uart2_clk_gr)
{
    uint32_t localVal = CPR_UART2_CLK_GRCTL_REG;

    *uart2_pclk_en = (localVal & 0x00000020) >> 5;
    *uart2_clk_gr_upd = (localVal & 0x00000010) >> 4;
    *uart2_clk_gr = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cpr_uart2_clk_grctl__uart2_pclk_en__getf(void)
{
    uint32_t localVal = CPR_UART2_CLK_GRCTL_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void cpr_uart2_clk_grctl__uart2_pclk_en__setf(uint8_t uart2_pclk_en)
{
    ASSERT_ERR(((uart2_pclk_en << 5) & ~0x00000020) == 0);
    CPR_UART2_CLK_GRCTL_REG = (CPR_UART2_CLK_GRCTL_REG & ~0x00000020) | ((uart2_pclk_en << 5) | ((uint32_t)0x20 << 16));
}

__INLINE uint8_t cpr_uart2_clk_grctl__uart2_clk_gr_upd__getf(void)
{
    uint32_t localVal = CPR_UART2_CLK_GRCTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cpr_uart2_clk_grctl__uart2_clk_gr_upd__setf(uint8_t uart2_clk_gr_upd)
{
    ASSERT_ERR(((uart2_clk_gr_upd << 4) & ~0x00000010) == 0);
    CPR_UART2_CLK_GRCTL_REG = (CPR_UART2_CLK_GRCTL_REG & ~0x00000010) | ((uart2_clk_gr_upd << 4) | ((uint32_t)0x10 << 16));
}

__INLINE uint8_t cpr_uart2_clk_grctl__uart2_clk_gr__getf(void)
{
    uint32_t localVal = CPR_UART2_CLK_GRCTL_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cpr_uart2_clk_grctl__uart2_clk_gr__setf(uint8_t uart2_clk_gr)
{
    ASSERT_ERR(((uart2_clk_gr << 0) & ~0x0000000F) == 0);
    CPR_UART2_CLK_GRCTL_REG = (CPR_UART2_CLK_GRCTL_REG & ~0x0000000F) | ((uart2_clk_gr << 0) | ((uint32_t)0xF << 16));
}

/**
 * @brief CPR_UART2_CLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:16        UART2_CLK_MUL   0x0
 *  15:00        UART2_CLK_DIV   0x0
 * </pre>
 */
#define CPR_UART2_CLK_CTL_REG    (*(volatile uint32_t *)(0x40000254))
#define CPR_UART2_CLK_CTL_ADDR   0x40000254
#define CPR_UART2_CLK_CTL_OFFSET 0x00000254

__INLINE uint32_t cpr_uart2_clk_ctl_get(void)
{
    return CPR_UART2_CLK_CTL_REG;
}

__INLINE void cpr_uart2_clk_ctl_set(uint32_t value)
{
    CPR_UART2_CLK_CTL_REG = value;
}

// field definitions
#define UART2_CLK_MUL_MASK   0xFFFF0000
#define UART2_CLK_MUL_LSB    16
#define UART2_CLK_MUL_WIDTH  0x00000010
#define UART2_CLK_DIV_MASK   0x0000FFFF
#define UART2_CLK_DIV_LSB    0
#define UART2_CLK_DIV_WIDTH  0x00000010

#define UART2_CLK_MUL_RST    0x0
#define UART2_CLK_DIV_RST    0x0

__INLINE void cpr_uart2_clk_ctl_pack(uint16_t uart2_clk_mul, uint16_t uart2_clk_div)
{
    ASSERT_ERR(((uart2_clk_mul << 16) & ~0xFFFF0000) == 0);
    ASSERT_ERR(((uart2_clk_div << 0) & ~0x0000FFFF) == 0);
    CPR_UART2_CLK_CTL_REG =  (uart2_clk_mul << 16) | (uart2_clk_div << 0);
}

__INLINE void cpr_uart2_clk_ctl_unpack(uint16_t* uart2_clk_mul, uint16_t* uart2_clk_div)
{
    uint32_t localVal = CPR_UART2_CLK_CTL_REG;

    *uart2_clk_mul = (localVal & 0xFFFF0000) >> 16;
    *uart2_clk_div = (localVal & 0x0000FFFF) >> 0;
}

__INLINE uint16_t cpr_uart2_clk_ctl__uart2_clk_mul__getf(void)
{
    uint32_t localVal = CPR_UART2_CLK_CTL_REG;
    return ((localVal & 0xFFFF0000) >> 16);
}

__INLINE void cpr_uart2_clk_ctl__uart2_clk_mul__setf(uint16_t uart2_clk_mul)
{
    ASSERT_ERR(((uart2_clk_mul << 16) & ~0xFFFF0000) == 0);
    CPR_UART2_CLK_CTL_REG = (CPR_UART2_CLK_CTL_REG & ~0xFFFF0000) | (uart2_clk_mul << 16);
}

__INLINE uint16_t cpr_uart2_clk_ctl__uart2_clk_div__getf(void)
{
    uint32_t localVal = CPR_UART2_CLK_CTL_REG;
    return ((localVal & 0x0000FFFF) >> 0);
}

__INLINE void cpr_uart2_clk_ctl__uart2_clk_div__setf(uint16_t uart2_clk_div)
{
    ASSERT_ERR(((uart2_clk_div << 0) & ~0x0000FFFF) == 0);
    CPR_UART2_CLK_CTL_REG = (CPR_UART2_CLK_CTL_REG & ~0x0000FFFF) | (uart2_clk_div << 0);
}

/**
 * @brief CPR_I2S_CLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     13          i2s_pclk_en   0
 *     12          i2s_mclk_en   0
 *  11:00         i2s_mclk_div   0x0
 * </pre>
 */
#define CPR_I2S_CLK_CTL_REG    (*(volatile uint32_t *)(0x40000258))
#define CPR_I2S_CLK_CTL_ADDR   0x40000258
#define CPR_I2S_CLK_CTL_OFFSET 0x00000258

__INLINE uint32_t cpr_i2s_clk_ctl_get(void)
{
    return CPR_I2S_CLK_CTL_REG;
}

__INLINE void cpr_i2s_clk_ctl_set(uint32_t value)
{
    CPR_I2S_CLK_CTL_REG = value;
}

// field definitions
#define I_2S_PCLK_EN_BIT     0x00002000
#define I_2S_PCLK_EN_POS     13
#define I_2S_MCLK_EN_BIT     0x00001000
#define I_2S_MCLK_EN_POS     12
#define I_2S_MCLK_DIV_MASK   0x00000FFF
#define I_2S_MCLK_DIV_LSB    0
#define I_2S_MCLK_DIV_WIDTH  0x0000000C

#define I_2S_PCLK_EN_RST     0x0
#define I_2S_MCLK_EN_RST     0x0
#define I_2S_MCLK_DIV_RST    0x0

__INLINE void cpr_i2s_clk_ctl_pack(uint8_t i2s_pclk_en, uint8_t i2s_mclk_en, uint16_t i2s_mclk_div)
{
    ASSERT_ERR(((i2s_pclk_en << 13) & ~0x00002000) == 0);
    ASSERT_ERR(((i2s_mclk_en << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((i2s_mclk_div << 0) & ~0x00000FFF) == 0);
    CPR_I2S_CLK_CTL_REG =  (i2s_pclk_en << 13) | (i2s_mclk_en << 12) | (i2s_mclk_div << 0);
}

__INLINE void cpr_i2s_clk_ctl_unpack(uint8_t* i2s_pclk_en, uint8_t* i2s_mclk_en, uint16_t* i2s_mclk_div)
{
    uint32_t localVal = CPR_I2S_CLK_CTL_REG;

    *i2s_pclk_en = (localVal & 0x00002000) >> 13;
    *i2s_mclk_en = (localVal & 0x00001000) >> 12;
    *i2s_mclk_div = (localVal & 0x00000FFF) >> 0;
}

__INLINE uint8_t cpr_i2s_clk_ctl__i_2s_pclk_en__getf(void)
{
    uint32_t localVal = CPR_I2S_CLK_CTL_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE void cpr_i2s_clk_ctl__i_2s_pclk_en__setf(uint8_t i2s_pclk_en)
{
    ASSERT_ERR(((i2s_pclk_en << 13) & ~0x00002000) == 0);
    CPR_I2S_CLK_CTL_REG = (CPR_I2S_CLK_CTL_REG & ~0x00002000) | (i2s_pclk_en << 13);
}

__INLINE uint8_t cpr_i2s_clk_ctl__i_2s_mclk_en__getf(void)
{
    uint32_t localVal = CPR_I2S_CLK_CTL_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void cpr_i2s_clk_ctl__i_2s_mclk_en__setf(uint8_t i2s_mclk_en)
{
    ASSERT_ERR(((i2s_mclk_en << 12) & ~0x00001000) == 0);
    CPR_I2S_CLK_CTL_REG = (CPR_I2S_CLK_CTL_REG & ~0x00001000) | (i2s_mclk_en << 12);
}

__INLINE uint16_t cpr_i2s_clk_ctl__i_2s_mclk_div__getf(void)
{
    uint32_t localVal = CPR_I2S_CLK_CTL_REG;
    return ((localVal & 0x00000FFF) >> 0);
}

__INLINE void cpr_i2s_clk_ctl__i_2s_mclk_div__setf(uint16_t i2s_mclk_div)
{
    ASSERT_ERR(((i2s_mclk_div << 0) & ~0x00000FFF) == 0);
    CPR_I2S_CLK_CTL_REG = (CPR_I2S_CLK_CTL_REG & ~0x00000FFF) | (i2s_mclk_div << 0);
}

/**
 * @brief CPR_CAN_CLK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     13          can_pclk_en   0
 *     12          can_mclk_en   0
 *  11:00         can_mclk_div   0x0
 * </pre>
 */
#define CPR_CAN_CLK_CTL_REG    (*(volatile uint32_t *)(0x4000025C))
#define CPR_CAN_CLK_CTL_ADDR   0x4000025C
#define CPR_CAN_CLK_CTL_OFFSET 0x0000025C

__INLINE uint32_t cpr_can_clk_ctl_get(void)
{
    return CPR_CAN_CLK_CTL_REG;
}

__INLINE void cpr_can_clk_ctl_set(uint32_t value)
{
    CPR_CAN_CLK_CTL_REG = value;
}

// field definitions
#define CAN_PCLK_EN_BIT     0x00002000
#define CAN_PCLK_EN_POS     13
#define CAN_MCLK_EN_BIT     0x00001000
#define CAN_MCLK_EN_POS     12
#define CAN_MCLK_DIV_MASK   0x00000FFF
#define CAN_MCLK_DIV_LSB    0
#define CAN_MCLK_DIV_WIDTH  0x0000000C

#define CAN_PCLK_EN_RST     0x0
#define CAN_MCLK_EN_RST     0x0
#define CAN_MCLK_DIV_RST    0x0

__INLINE void cpr_can_clk_ctl_pack(uint8_t can_pclk_en, uint8_t can_mclk_en, uint16_t can_mclk_div)
{
    ASSERT_ERR(((can_pclk_en << 13) & ~0x00002000) == 0);
    ASSERT_ERR(((can_mclk_en << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((can_mclk_div << 0) & ~0x00000FFF) == 0);
    CPR_CAN_CLK_CTL_REG =  (can_pclk_en << 13) | (can_mclk_en << 12) | (can_mclk_div << 0);
}

__INLINE void cpr_can_clk_ctl_unpack(uint8_t* can_pclk_en, uint8_t* can_mclk_en, uint16_t* can_mclk_div)
{
    uint32_t localVal = CPR_CAN_CLK_CTL_REG;

    *can_pclk_en = (localVal & 0x00002000) >> 13;
    *can_mclk_en = (localVal & 0x00001000) >> 12;
    *can_mclk_div = (localVal & 0x00000FFF) >> 0;
}

__INLINE uint8_t cpr_can_clk_ctl__can_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CAN_CLK_CTL_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE void cpr_can_clk_ctl__can_pclk_en__setf(uint8_t can_pclk_en)
{
    ASSERT_ERR(((can_pclk_en << 13) & ~0x00002000) == 0);
    CPR_CAN_CLK_CTL_REG = (CPR_CAN_CLK_CTL_REG & ~0x00002000) | (can_pclk_en << 13);
}

__INLINE uint8_t cpr_can_clk_ctl__can_mclk_en__getf(void)
{
    uint32_t localVal = CPR_CAN_CLK_CTL_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void cpr_can_clk_ctl__can_mclk_en__setf(uint8_t can_mclk_en)
{
    ASSERT_ERR(((can_mclk_en << 12) & ~0x00001000) == 0);
    CPR_CAN_CLK_CTL_REG = (CPR_CAN_CLK_CTL_REG & ~0x00001000) | (can_mclk_en << 12);
}

__INLINE uint16_t cpr_can_clk_ctl__can_mclk_div__getf(void)
{
    uint32_t localVal = CPR_CAN_CLK_CTL_REG;
    return ((localVal & 0x00000FFF) >> 0);
}

__INLINE void cpr_can_clk_ctl__can_mclk_div__setf(uint16_t can_mclk_div)
{
    ASSERT_ERR(((can_mclk_div << 0) & ~0x00000FFF) == 0);
    CPR_CAN_CLK_CTL_REG = (CPR_CAN_CLK_CTL_REG & ~0x00000FFF) | (can_mclk_div << 0);
}

/**
 * @brief CPR_CMP_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31            clkout_en   0
 *     30          cmp_pclk_en   0
 *  29:20           clkout_div   0x0
 *     19             cmp_rstn   0
 *  18:16      cmp_debounce_en   0x0
 *  13:08         cmp_edge_sel   0x0
 *     07         cmp_vref_sel   0
 *  06:04           cmp_en_ana   0x0
 *  02:00               cmp_en   0x0
 * </pre>
 */
#define CPR_CMP_CTL_REG    (*(volatile uint32_t *)(0x40000260))
#define CPR_CMP_CTL_ADDR   0x40000260
#define CPR_CMP_CTL_OFFSET 0x00000260

__INLINE uint32_t cpr_cmp_ctl_get(void)
{
    return CPR_CMP_CTL_REG;
}

__INLINE void cpr_cmp_ctl_set(uint32_t value)
{
    CPR_CMP_CTL_REG = value;
}

// field definitions
#define CLKOUT_EN_BIT          0x80000000
#define CLKOUT_EN_POS          31
#define CMP_PCLK_EN_BIT        0x40000000
#define CMP_PCLK_EN_POS        30
#define CLKOUT_DIV_MASK        0x3FF00000
#define CLKOUT_DIV_LSB         20
#define CLKOUT_DIV_WIDTH       0x0000000A
#define CMP_RSTN_BIT           0x00080000
#define CMP_RSTN_POS           19
#define CMP_DEBOUNCE_EN_MASK   0x00070000
#define CMP_DEBOUNCE_EN_LSB    16
#define CMP_DEBOUNCE_EN_WIDTH  0x00000003
#define CMP_EDGE_SEL_MASK      0x00003F00
#define CMP_EDGE_SEL_LSB       8
#define CMP_EDGE_SEL_WIDTH     0x00000006
#define CMP_VREF_SEL_BIT       0x00000080
#define CMP_VREF_SEL_POS       7
#define CMP_EN_ANA_MASK        0x00000070
#define CMP_EN_ANA_LSB         4
#define CMP_EN_ANA_WIDTH       0x00000003
#define CMP_EN_MASK            0x00000007
#define CMP_EN_LSB             0
#define CMP_EN_WIDTH           0x00000003

#define CLKOUT_EN_RST          0x0
#define CMP_PCLK_EN_RST        0x0
#define CLKOUT_DIV_RST         0x0
#define CMP_RSTN_RST           0x0
#define CMP_DEBOUNCE_EN_RST    0x0
#define CMP_EDGE_SEL_RST       0x0
#define CMP_VREF_SEL_RST       0x0
#define CMP_EN_ANA_RST         0x0
#define CMP_EN_RST             0x0

__INLINE void cpr_cmp_ctl_pack(uint8_t clkout_en, uint8_t cmp_pclk_en, uint16_t clkout_div, uint8_t cmp_rstn, uint8_t cmp_debounce_en, uint8_t cmp_edge_sel, uint8_t cmp_vref_sel, uint8_t cmp_en_ana, uint8_t cmp_en)
{
    ASSERT_ERR(((clkout_en << 31) & ~0x80000000) == 0);
    ASSERT_ERR(((cmp_pclk_en << 30) & ~0x40000000) == 0);
    ASSERT_ERR(((clkout_div << 20) & ~0x3FF00000) == 0);
    ASSERT_ERR(((cmp_rstn << 19) & ~0x00080000) == 0);
    ASSERT_ERR(((cmp_debounce_en << 16) & ~0x00070000) == 0);
    ASSERT_ERR(((cmp_edge_sel << 8) & ~0x00003F00) == 0);
    ASSERT_ERR(((cmp_vref_sel << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((cmp_en_ana << 4) & ~0x00000070) == 0);
    ASSERT_ERR(((cmp_en << 0) & ~0x00000007) == 0);
    CPR_CMP_CTL_REG =  (clkout_en << 31) | (cmp_pclk_en << 30) | (clkout_div << 20) | (cmp_rstn << 19) | (cmp_debounce_en << 16) | (cmp_edge_sel << 8) | (cmp_vref_sel << 7) | (cmp_en_ana << 4) | (cmp_en << 0);
}

__INLINE void cpr_cmp_ctl_unpack(uint8_t* clkout_en, uint8_t* cmp_pclk_en, uint16_t* clkout_div, uint8_t* cmp_rstn, uint8_t* cmp_debounce_en, uint8_t* cmp_edge_sel, uint8_t* cmp_vref_sel, uint8_t* cmp_en_ana, uint8_t* cmp_en)
{
    uint32_t localVal = CPR_CMP_CTL_REG;

    *clkout_en = (localVal & 0x80000000) >> 31;
    *cmp_pclk_en = (localVal & 0x40000000) >> 30;
    *clkout_div = (localVal & 0x3FF00000) >> 20;
    *cmp_rstn = (localVal & 0x00080000) >> 19;
    *cmp_debounce_en = (localVal & 0x00070000) >> 16;
    *cmp_edge_sel = (localVal & 0x00003F00) >> 8;
    *cmp_vref_sel = (localVal & 0x00000080) >> 7;
    *cmp_en_ana = (localVal & 0x00000070) >> 4;
    *cmp_en = (localVal & 0x00000007) >> 0;
}

__INLINE uint8_t cpr_cmp_ctl__clkout_en__getf(void)
{
    uint32_t localVal = CPR_CMP_CTL_REG;
    return ((localVal & 0x80000000) >> 31);
}

__INLINE void cpr_cmp_ctl__clkout_en__setf(uint8_t clkout_en)
{
    ASSERT_ERR(((clkout_en << 31) & ~0x80000000) == 0);
    CPR_CMP_CTL_REG = (CPR_CMP_CTL_REG & ~0x80000000) | (clkout_en << 31);
}

__INLINE uint8_t cpr_cmp_ctl__cmp_pclk_en__getf(void)
{
    uint32_t localVal = CPR_CMP_CTL_REG;
    return ((localVal & 0x40000000) >> 30);
}

__INLINE void cpr_cmp_ctl__cmp_pclk_en__setf(uint8_t cmp_pclk_en)
{
    ASSERT_ERR(((cmp_pclk_en << 30) & ~0x40000000) == 0);
    CPR_CMP_CTL_REG = (CPR_CMP_CTL_REG & ~0x40000000) | (cmp_pclk_en << 30);
}

__INLINE uint16_t cpr_cmp_ctl__clkout_div__getf(void)
{
    uint32_t localVal = CPR_CMP_CTL_REG;
    return ((localVal & 0x3FF00000) >> 20);
}

__INLINE void cpr_cmp_ctl__clkout_div__setf(uint16_t clkout_div)
{
    ASSERT_ERR(((clkout_div << 20) & ~0x3FF00000) == 0);
    CPR_CMP_CTL_REG = (CPR_CMP_CTL_REG & ~0x3FF00000) | (clkout_div << 20);
}

__INLINE uint8_t cpr_cmp_ctl__cmp_rstn__getf(void)
{
    uint32_t localVal = CPR_CMP_CTL_REG;
    return ((localVal & 0x00080000) >> 19);
}

__INLINE void cpr_cmp_ctl__cmp_rstn__setf(uint8_t cmp_rstn)
{
    ASSERT_ERR(((cmp_rstn << 19) & ~0x00080000) == 0);
    CPR_CMP_CTL_REG = (CPR_CMP_CTL_REG & ~0x00080000) | (cmp_rstn << 19);
}

__INLINE uint8_t cpr_cmp_ctl__cmp_debounce_en__getf(void)
{
    uint32_t localVal = CPR_CMP_CTL_REG;
    return ((localVal & 0x00070000) >> 16);
}

__INLINE void cpr_cmp_ctl__cmp_debounce_en__setf(uint8_t cmp_debounce_en)
{
    ASSERT_ERR(((cmp_debounce_en << 16) & ~0x00070000) == 0);
    CPR_CMP_CTL_REG = (CPR_CMP_CTL_REG & ~0x00070000) | (cmp_debounce_en << 16);
}

__INLINE uint8_t cpr_cmp_ctl__cmp_edge_sel__getf(void)
{
    uint32_t localVal = CPR_CMP_CTL_REG;
    return ((localVal & 0x00003F00) >> 8);
}

__INLINE void cpr_cmp_ctl__cmp_edge_sel__setf(uint8_t cmp_edge_sel)
{
    ASSERT_ERR(((cmp_edge_sel << 8) & ~0x00003F00) == 0);
    CPR_CMP_CTL_REG = (CPR_CMP_CTL_REG & ~0x00003F00) | (cmp_edge_sel << 8);
}

__INLINE uint8_t cpr_cmp_ctl__cmp_vref_sel__getf(void)
{
    uint32_t localVal = CPR_CMP_CTL_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void cpr_cmp_ctl__cmp_vref_sel__setf(uint8_t cmp_vref_sel)
{
    ASSERT_ERR(((cmp_vref_sel << 7) & ~0x00000080) == 0);
    CPR_CMP_CTL_REG = (CPR_CMP_CTL_REG & ~0x00000080) | (cmp_vref_sel << 7);
}

__INLINE uint8_t cpr_cmp_ctl__cmp_en_ana__getf(void)
{
    uint32_t localVal = CPR_CMP_CTL_REG;
    return ((localVal & 0x00000070) >> 4);
}

__INLINE void cpr_cmp_ctl__cmp_en_ana__setf(uint8_t cmp_en_ana)
{
    ASSERT_ERR(((cmp_en_ana << 4) & ~0x00000070) == 0);
    CPR_CMP_CTL_REG = (CPR_CMP_CTL_REG & ~0x00000070) | (cmp_en_ana << 4);
}

__INLINE uint8_t cpr_cmp_ctl__cmp_en__getf(void)
{
    uint32_t localVal = CPR_CMP_CTL_REG;
    return ((localVal & 0x00000007) >> 0);
}

__INLINE void cpr_cmp_ctl__cmp_en__setf(uint8_t cmp_en)
{
    ASSERT_ERR(((cmp_en << 0) & ~0x00000007) == 0);
    CPR_CMP_CTL_REG = (CPR_CMP_CTL_REG & ~0x00000007) | (cmp_en << 0);
}

/**
 * @brief CPR_SCMP_INT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     02        cmp_out2_edge   0
 *     01        cmp_out1_edge   0
 *     00        cmp_out0_edge   0
 * </pre>
 */
#define CPR_SCMP_INT_REG    (*(volatile uint32_t *)(0x40000264))
#define CPR_SCMP_INT_ADDR   0x40000264
#define CPR_SCMP_INT_OFFSET 0x00000264

__INLINE uint32_t cpr_scmp_int_get(void)
{
    return CPR_SCMP_INT_REG;
}

__INLINE void cpr_scmp_int_set(uint32_t value)
{
    CPR_SCMP_INT_REG = value;
}

// field definitions
#define CMP_OUT_2_EDGE_BIT    0x00000004
#define CMP_OUT_2_EDGE_POS    2
#define CMP_OUT_1_EDGE_BIT    0x00000002
#define CMP_OUT_1_EDGE_POS    1
#define CMP_OUT_0_EDGE_BIT    0x00000001
#define CMP_OUT_0_EDGE_POS    0

#define CMP_OUT_2_EDGE_RST    0x0
#define CMP_OUT_1_EDGE_RST    0x0
#define CMP_OUT_0_EDGE_RST    0x0

__INLINE void cpr_scmp_int_pack(uint8_t cmp_out2_edge, uint8_t cmp_out1_edge, uint8_t cmp_out0_edge)
{
    ASSERT_ERR(((cmp_out2_edge << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((cmp_out1_edge << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((cmp_out0_edge << 0) & ~0x00000001) == 0);
    CPR_SCMP_INT_REG =  (cmp_out2_edge << 2) | (cmp_out1_edge << 1) | (cmp_out0_edge << 0);
}

__INLINE void cpr_scmp_int_unpack(uint8_t* cmp_out2_edge, uint8_t* cmp_out1_edge, uint8_t* cmp_out0_edge)
{
    uint32_t localVal = CPR_SCMP_INT_REG;

    *cmp_out2_edge = (localVal & 0x00000004) >> 2;
    *cmp_out1_edge = (localVal & 0x00000002) >> 1;
    *cmp_out0_edge = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cpr_scmp_int__cmp_out_2_edge__getf(void)
{
    uint32_t localVal = CPR_SCMP_INT_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cpr_scmp_int__cmp_out_2_edge__setf(uint8_t cmp_out2_edge)
{
    ASSERT_ERR(((cmp_out2_edge << 2) & ~0x00000004) == 0);
    CPR_SCMP_INT_REG = (CPR_SCMP_INT_REG & ~0x00000004) | (cmp_out2_edge << 2);
}

__INLINE uint8_t cpr_scmp_int__cmp_out_1_edge__getf(void)
{
    uint32_t localVal = CPR_SCMP_INT_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cpr_scmp_int__cmp_out_1_edge__setf(uint8_t cmp_out1_edge)
{
    ASSERT_ERR(((cmp_out1_edge << 1) & ~0x00000002) == 0);
    CPR_SCMP_INT_REG = (CPR_SCMP_INT_REG & ~0x00000002) | (cmp_out1_edge << 1);
}

__INLINE uint8_t cpr_scmp_int__cmp_out_0_edge__getf(void)
{
    uint32_t localVal = CPR_SCMP_INT_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_scmp_int__cmp_out_0_edge__setf(uint8_t cmp_out0_edge)
{
    ASSERT_ERR(((cmp_out0_edge << 0) & ~0x00000001) == 0);
    CPR_SCMP_INT_REG = (CPR_SCMP_INT_REG & ~0x00000001) | (cmp_out0_edge << 0);
}

/**
 * @brief CPR_CMP_INT_RAW register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     02    cmp_out2_edge_raw   0
 *     01    cmp_out1_edge_raw   0
 *     00    cmp_out0_edge_raw   0
 * </pre>
 */
#define CPR_CMP_INT_RAW_REG    (*(volatile uint32_t *)(0x40000268))
#define CPR_CMP_INT_RAW_ADDR   0x40000268
#define CPR_CMP_INT_RAW_OFFSET 0x00000268

__INLINE uint32_t cpr_cmp_int_raw_get(void)
{
    return CPR_CMP_INT_RAW_REG;
}

__INLINE void cpr_cmp_int_raw_set(uint32_t value)
{
    CPR_CMP_INT_RAW_REG = value;
}

// field definitions
#define CMP_OUT_2_EDGE_RAW_BIT    0x00000004
#define CMP_OUT_2_EDGE_RAW_POS    2
#define CMP_OUT_1_EDGE_RAW_BIT    0x00000002
#define CMP_OUT_1_EDGE_RAW_POS    1
#define CMP_OUT_0_EDGE_RAW_BIT    0x00000001
#define CMP_OUT_0_EDGE_RAW_POS    0

#define CMP_OUT_2_EDGE_RAW_RST    0x0
#define CMP_OUT_1_EDGE_RAW_RST    0x0
#define CMP_OUT_0_EDGE_RAW_RST    0x0

__INLINE void cpr_cmp_int_raw_unpack(uint8_t* cmp_out2_edge_raw, uint8_t* cmp_out1_edge_raw, uint8_t* cmp_out0_edge_raw)
{
    uint32_t localVal = CPR_CMP_INT_RAW_REG;

    *cmp_out2_edge_raw = (localVal & 0x00000004) >> 2;
    *cmp_out1_edge_raw = (localVal & 0x00000002) >> 1;
    *cmp_out0_edge_raw = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cpr_cmp_int_raw__cmp_out_2_edge_raw__getf(void)
{
    uint32_t localVal = CPR_CMP_INT_RAW_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE uint8_t cpr_cmp_int_raw__cmp_out_1_edge_raw__getf(void)
{
    uint32_t localVal = CPR_CMP_INT_RAW_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t cpr_cmp_int_raw__cmp_out_0_edge_raw__getf(void)
{
    uint32_t localVal = CPR_CMP_INT_RAW_REG;
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief CPR_CMP_INT_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     02     cmp_out2_edge_en   0
 *     01     cmp_out1_edge_en   0
 *     00     cmp_out0_edge_en   0
 * </pre>
 */
#define CPR_CMP_INT_EN_REG    (*(volatile uint32_t *)(0x4000026C))
#define CPR_CMP_INT_EN_ADDR   0x4000026C
#define CPR_CMP_INT_EN_OFFSET 0x0000026C

__INLINE uint32_t cpr_cmp_int_en_get(void)
{
    return CPR_CMP_INT_EN_REG;
}

__INLINE void cpr_cmp_int_en_set(uint32_t value)
{
    CPR_CMP_INT_EN_REG = value;
}

// field definitions
#define CMP_OUT_2_EDGE_EN_BIT    0x00000004
#define CMP_OUT_2_EDGE_EN_POS    2
#define CMP_OUT_1_EDGE_EN_BIT    0x00000002
#define CMP_OUT_1_EDGE_EN_POS    1
#define CMP_OUT_0_EDGE_EN_BIT    0x00000001
#define CMP_OUT_0_EDGE_EN_POS    0

#define CMP_OUT_2_EDGE_EN_RST    0x0
#define CMP_OUT_1_EDGE_EN_RST    0x0
#define CMP_OUT_0_EDGE_EN_RST    0x0

__INLINE void cpr_cmp_int_en_pack(uint8_t cmp_out2_edge_en, uint8_t cmp_out1_edge_en, uint8_t cmp_out0_edge_en)
{
    ASSERT_ERR(((cmp_out2_edge_en << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((cmp_out1_edge_en << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((cmp_out0_edge_en << 0) & ~0x00000001) == 0);
    CPR_CMP_INT_EN_REG =  (cmp_out2_edge_en << 2) | (cmp_out1_edge_en << 1) | (cmp_out0_edge_en << 0);
}

__INLINE void cpr_cmp_int_en_unpack(uint8_t* cmp_out2_edge_en, uint8_t* cmp_out1_edge_en, uint8_t* cmp_out0_edge_en)
{
    uint32_t localVal = CPR_CMP_INT_EN_REG;

    *cmp_out2_edge_en = (localVal & 0x00000004) >> 2;
    *cmp_out1_edge_en = (localVal & 0x00000002) >> 1;
    *cmp_out0_edge_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cpr_cmp_int_en__cmp_out_2_edge_en__getf(void)
{
    uint32_t localVal = CPR_CMP_INT_EN_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cpr_cmp_int_en__cmp_out_2_edge_en__setf(uint8_t cmp_out2_edge_en)
{
    ASSERT_ERR(((cmp_out2_edge_en << 2) & ~0x00000004) == 0);
    CPR_CMP_INT_EN_REG = (CPR_CMP_INT_EN_REG & ~0x00000004) | (cmp_out2_edge_en << 2);
}

__INLINE uint8_t cpr_cmp_int_en__cmp_out_1_edge_en__getf(void)
{
    uint32_t localVal = CPR_CMP_INT_EN_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cpr_cmp_int_en__cmp_out_1_edge_en__setf(uint8_t cmp_out1_edge_en)
{
    ASSERT_ERR(((cmp_out1_edge_en << 1) & ~0x00000002) == 0);
    CPR_CMP_INT_EN_REG = (CPR_CMP_INT_EN_REG & ~0x00000002) | (cmp_out1_edge_en << 1);
}

__INLINE uint8_t cpr_cmp_int_en__cmp_out_0_edge_en__getf(void)
{
    uint32_t localVal = CPR_CMP_INT_EN_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_cmp_int_en__cmp_out_0_edge_en__setf(uint8_t cmp_out0_edge_en)
{
    ASSERT_ERR(((cmp_out0_edge_en << 0) & ~0x00000001) == 0);
    CPR_CMP_INT_EN_REG = (CPR_CMP_INT_EN_REG & ~0x00000001) | (cmp_out0_edge_en << 0);
}

/**
 * @brief CPR_FMC_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     14          fmc_hmaster   0
 *     13       fmc_cache_rstn   0
 *     12         fmc_ssi_rstn   0
 *     11      fmc_xip_disable   0
 *     10          fmc_ss_in_n   0
 *     09            fmc_lp_en   0
 *     08            fmc_ret1n   0
 *  07:04         fmc_mclk_div   0x0
 *     02     fmc_mclk_src_sel   0
 *     01          fmc_mclk_en   0
 *     00          fmc_hclk_en   0
 * </pre>
 */
#define CPR_FMC_CTL_REG    (*(volatile uint32_t *)(0x40000270))
#define CPR_FMC_CTL_ADDR   0x40000270
#define CPR_FMC_CTL_OFFSET 0x00000270

__INLINE uint32_t cpr_fmc_ctl_get(void)
{
    return CPR_FMC_CTL_REG;
}

__INLINE void cpr_fmc_ctl_set(uint32_t value)
{
    CPR_FMC_CTL_REG = value;
}

// field definitions
#define FMC_HMASTER_BIT         0x00004000
#define FMC_HMASTER_POS         14
#define FMC_CACHE_RSTN_BIT      0x00002000
#define FMC_CACHE_RSTN_POS      13
#define FMC_SSI_RSTN_BIT        0x00001000
#define FMC_SSI_RSTN_POS        12
#define FMC_XIP_DISABLE_BIT     0x00000800
#define FMC_XIP_DISABLE_POS     11
#define FMC_SS_IN_N_BIT         0x00000400
#define FMC_SS_IN_N_POS         10
#define FMC_LP_EN_BIT           0x00000200
#define FMC_LP_EN_POS           9
#define FMC_RET_1N_BIT          0x00000100
#define FMC_RET_1N_POS          8
#define FMC_MCLK_DIV_MASK       0x000000F0
#define FMC_MCLK_DIV_LSB        4
#define FMC_MCLK_DIV_WIDTH      0x00000004
#define FMC_MCLK_SRC_SEL_BIT    0x00000004
#define FMC_MCLK_SRC_SEL_POS    2
#define FMC_MCLK_EN_BIT         0x00000002
#define FMC_MCLK_EN_POS         1
#define FMC_HCLK_EN_BIT         0x00000001
#define FMC_HCLK_EN_POS         0

#define FMC_HMASTER_RST         0x0
#define FMC_CACHE_RSTN_RST      0x0
#define FMC_SSI_RSTN_RST        0x0
#define FMC_XIP_DISABLE_RST     0x0
#define FMC_SS_IN_N_RST         0x0
#define FMC_LP_EN_RST           0x0
#define FMC_RET_1N_RST          0x0
#define FMC_MCLK_DIV_RST        0x0
#define FMC_MCLK_SRC_SEL_RST    0x0
#define FMC_MCLK_EN_RST         0x0
#define FMC_HCLK_EN_RST         0x0

__INLINE void cpr_fmc_ctl_pack(uint8_t fmc_hmaster, uint8_t fmc_cache_rstn, uint8_t fmc_ssi_rstn, uint8_t fmc_xip_disable, uint8_t fmc_ss_in_n, uint8_t fmc_lp_en, uint8_t fmc_ret1n, uint8_t fmc_mclk_div, uint8_t fmc_mclk_src_sel, uint8_t fmc_mclk_en, uint8_t fmc_hclk_en)
{
    ASSERT_ERR(((fmc_hmaster << 14) & ~0x00004000) == 0);
    ASSERT_ERR(((fmc_cache_rstn << 13) & ~0x00002000) == 0);
    ASSERT_ERR(((fmc_ssi_rstn << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((fmc_xip_disable << 11) & ~0x00000800) == 0);
    ASSERT_ERR(((fmc_ss_in_n << 10) & ~0x00000400) == 0);
    ASSERT_ERR(((fmc_lp_en << 9) & ~0x00000200) == 0);
    ASSERT_ERR(((fmc_ret1n << 8) & ~0x00000100) == 0);
    ASSERT_ERR(((fmc_mclk_div << 4) & ~0x000000F0) == 0);
    ASSERT_ERR(((fmc_mclk_src_sel << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((fmc_mclk_en << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((fmc_hclk_en << 0) & ~0x00000001) == 0);
    CPR_FMC_CTL_REG =  (fmc_hmaster << 14) | (fmc_cache_rstn << 13) | (fmc_ssi_rstn << 12) | (fmc_xip_disable << 11) | (fmc_ss_in_n << 10) | (fmc_lp_en << 9) | (fmc_ret1n << 8) | (fmc_mclk_div << 4) | (fmc_mclk_src_sel << 2) | (fmc_mclk_en << 1) | (fmc_hclk_en << 0);
}

__INLINE void cpr_fmc_ctl_unpack(uint8_t* fmc_hmaster, uint8_t* fmc_cache_rstn, uint8_t* fmc_ssi_rstn, uint8_t* fmc_xip_disable, uint8_t* fmc_ss_in_n, uint8_t* fmc_lp_en, uint8_t* fmc_ret1n, uint8_t* fmc_mclk_div, uint8_t* fmc_mclk_src_sel, uint8_t* fmc_mclk_en, uint8_t* fmc_hclk_en)
{
    uint32_t localVal = CPR_FMC_CTL_REG;

    *fmc_hmaster = (localVal & 0x00004000) >> 14;
    *fmc_cache_rstn = (localVal & 0x00002000) >> 13;
    *fmc_ssi_rstn = (localVal & 0x00001000) >> 12;
    *fmc_xip_disable = (localVal & 0x00000800) >> 11;
    *fmc_ss_in_n = (localVal & 0x00000400) >> 10;
    *fmc_lp_en = (localVal & 0x00000200) >> 9;
    *fmc_ret1n = (localVal & 0x00000100) >> 8;
    *fmc_mclk_div = (localVal & 0x000000F0) >> 4;
    *fmc_mclk_src_sel = (localVal & 0x00000004) >> 2;
    *fmc_mclk_en = (localVal & 0x00000002) >> 1;
    *fmc_hclk_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cpr_fmc_ctl__fmc_hmaster__getf(void)
{
    uint32_t localVal = CPR_FMC_CTL_REG;
    return ((localVal & 0x00004000) >> 14);
}

__INLINE void cpr_fmc_ctl__fmc_hmaster__setf(uint8_t fmc_hmaster)
{
    ASSERT_ERR(((fmc_hmaster << 14) & ~0x00004000) == 0);
    CPR_FMC_CTL_REG = (CPR_FMC_CTL_REG & ~0x00004000) | (fmc_hmaster << 14);
}

__INLINE uint8_t cpr_fmc_ctl__fmc_cache_rstn__getf(void)
{
    uint32_t localVal = CPR_FMC_CTL_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE void cpr_fmc_ctl__fmc_cache_rstn__setf(uint8_t fmc_cache_rstn)
{
    ASSERT_ERR(((fmc_cache_rstn << 13) & ~0x00002000) == 0);
    CPR_FMC_CTL_REG = (CPR_FMC_CTL_REG & ~0x00002000) | (fmc_cache_rstn << 13);
}

__INLINE uint8_t cpr_fmc_ctl__fmc_ssi_rstn__getf(void)
{
    uint32_t localVal = CPR_FMC_CTL_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void cpr_fmc_ctl__fmc_ssi_rstn__setf(uint8_t fmc_ssi_rstn)
{
    ASSERT_ERR(((fmc_ssi_rstn << 12) & ~0x00001000) == 0);
    CPR_FMC_CTL_REG = (CPR_FMC_CTL_REG & ~0x00001000) | (fmc_ssi_rstn << 12);
}

__INLINE uint8_t cpr_fmc_ctl__fmc_xip_disable__getf(void)
{
    uint32_t localVal = CPR_FMC_CTL_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE void cpr_fmc_ctl__fmc_xip_disable__setf(uint8_t fmc_xip_disable)
{
    ASSERT_ERR(((fmc_xip_disable << 11) & ~0x00000800) == 0);
    CPR_FMC_CTL_REG = (CPR_FMC_CTL_REG & ~0x00000800) | (fmc_xip_disable << 11);
}

__INLINE uint8_t cpr_fmc_ctl__fmc_ss_in_n__getf(void)
{
    uint32_t localVal = CPR_FMC_CTL_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE void cpr_fmc_ctl__fmc_ss_in_n__setf(uint8_t fmc_ss_in_n)
{
    ASSERT_ERR(((fmc_ss_in_n << 10) & ~0x00000400) == 0);
    CPR_FMC_CTL_REG = (CPR_FMC_CTL_REG & ~0x00000400) | (fmc_ss_in_n << 10);
}

__INLINE uint8_t cpr_fmc_ctl__fmc_lp_en__getf(void)
{
    uint32_t localVal = CPR_FMC_CTL_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE void cpr_fmc_ctl__fmc_lp_en__setf(uint8_t fmc_lp_en)
{
    ASSERT_ERR(((fmc_lp_en << 9) & ~0x00000200) == 0);
    CPR_FMC_CTL_REG = (CPR_FMC_CTL_REG & ~0x00000200) | (fmc_lp_en << 9);
}

__INLINE uint8_t cpr_fmc_ctl__fmc_ret_1n__getf(void)
{
    uint32_t localVal = CPR_FMC_CTL_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE void cpr_fmc_ctl__fmc_ret_1n__setf(uint8_t fmc_ret1n)
{
    ASSERT_ERR(((fmc_ret1n << 8) & ~0x00000100) == 0);
    CPR_FMC_CTL_REG = (CPR_FMC_CTL_REG & ~0x00000100) | (fmc_ret1n << 8);
}

__INLINE uint8_t cpr_fmc_ctl__fmc_mclk_div__getf(void)
{
    uint32_t localVal = CPR_FMC_CTL_REG;
    return ((localVal & 0x000000F0) >> 4);
}

__INLINE void cpr_fmc_ctl__fmc_mclk_div__setf(uint8_t fmc_mclk_div)
{
    ASSERT_ERR(((fmc_mclk_div << 4) & ~0x000000F0) == 0);
    CPR_FMC_CTL_REG = (CPR_FMC_CTL_REG & ~0x000000F0) | (fmc_mclk_div << 4);
}

__INLINE uint8_t cpr_fmc_ctl__fmc_mclk_src_sel__getf(void)
{
    uint32_t localVal = CPR_FMC_CTL_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cpr_fmc_ctl__fmc_mclk_src_sel__setf(uint8_t fmc_mclk_src_sel)
{
    ASSERT_ERR(((fmc_mclk_src_sel << 2) & ~0x00000004) == 0);
    CPR_FMC_CTL_REG = (CPR_FMC_CTL_REG & ~0x00000004) | (fmc_mclk_src_sel << 2);
}

__INLINE uint8_t cpr_fmc_ctl__fmc_mclk_en__getf(void)
{
    uint32_t localVal = CPR_FMC_CTL_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cpr_fmc_ctl__fmc_mclk_en__setf(uint8_t fmc_mclk_en)
{
    ASSERT_ERR(((fmc_mclk_en << 1) & ~0x00000002) == 0);
    CPR_FMC_CTL_REG = (CPR_FMC_CTL_REG & ~0x00000002) | (fmc_mclk_en << 1);
}

__INLINE uint8_t cpr_fmc_ctl__fmc_hclk_en__getf(void)
{
    uint32_t localVal = CPR_FMC_CTL_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_fmc_ctl__fmc_hclk_en__setf(uint8_t fmc_hclk_en)
{
    ASSERT_ERR(((fmc_hclk_en << 0) & ~0x00000001) == 0);
    CPR_FMC_CTL_REG = (CPR_FMC_CTL_REG & ~0x00000001) | (fmc_hclk_en << 0);
}

/**
 * @brief CPR_OTP_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     09       otp_div_bypass   0
 *     08             otp_rstn   0
 *  07:04         otp_gclk_div   0x0
 *     01         otp_gclk_upd   0
 *     00          otp_hclk_en   0
 * </pre>
 */
#define CPR_OTP_CTL_REG    (*(volatile uint32_t *)(0x40000274))
#define CPR_OTP_CTL_ADDR   0x40000274
#define CPR_OTP_CTL_OFFSET 0x00000274

__INLINE uint32_t cpr_otp_ctl_get(void)
{
    return CPR_OTP_CTL_REG;
}

__INLINE void cpr_otp_ctl_set(uint32_t value)
{
    CPR_OTP_CTL_REG = value;
}

// field definitions
#define OTP_DIV_BYPASS_BIT    0x00000200
#define OTP_DIV_BYPASS_POS    9
#define OTP_RSTN_BIT          0x00000100
#define OTP_RSTN_POS          8
#define OTP_GCLK_DIV_MASK     0x000000F0
#define OTP_GCLK_DIV_LSB      4
#define OTP_GCLK_DIV_WIDTH    0x00000004
#define OTP_GCLK_UPD_BIT      0x00000002
#define OTP_GCLK_UPD_POS      1
#define OTP_HCLK_EN_BIT       0x00000001
#define OTP_HCLK_EN_POS       0

#define OTP_DIV_BYPASS_RST    0x0
#define OTP_RSTN_RST          0x0
#define OTP_GCLK_DIV_RST      0x0
#define OTP_GCLK_UPD_RST      0x0
#define OTP_HCLK_EN_RST       0x0

__INLINE void cpr_otp_ctl_pack(uint8_t otp_div_bypass, uint8_t otp_rstn, uint8_t otp_gclk_div, uint8_t otp_gclk_upd, uint8_t otp_hclk_en)
{
    ASSERT_ERR(((otp_div_bypass << 9) & ~0x00000200) == 0);
    ASSERT_ERR(((otp_rstn << 8) & ~0x00000100) == 0);
    ASSERT_ERR(((otp_gclk_div << 4) & ~0x000000F0) == 0);
    ASSERT_ERR(((otp_gclk_upd << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((otp_hclk_en << 0) & ~0x00000001) == 0);
    CPR_OTP_CTL_REG =  (otp_div_bypass << 9) | (otp_rstn << 8) | (otp_gclk_div << 4) | (otp_gclk_upd << 1) | (otp_hclk_en << 0);
}

__INLINE void cpr_otp_ctl_unpack(uint8_t* otp_div_bypass, uint8_t* otp_rstn, uint8_t* otp_gclk_div, uint8_t* otp_gclk_upd, uint8_t* otp_hclk_en)
{
    uint32_t localVal = CPR_OTP_CTL_REG;

    *otp_div_bypass = (localVal & 0x00000200) >> 9;
    *otp_rstn = (localVal & 0x00000100) >> 8;
    *otp_gclk_div = (localVal & 0x000000F0) >> 4;
    *otp_gclk_upd = (localVal & 0x00000002) >> 1;
    *otp_hclk_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cpr_otp_ctl__otp_div_bypass__getf(void)
{
    uint32_t localVal = CPR_OTP_CTL_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE void cpr_otp_ctl__otp_div_bypass__setf(uint8_t otp_div_bypass)
{
    ASSERT_ERR(((otp_div_bypass << 9) & ~0x00000200) == 0);
    CPR_OTP_CTL_REG = (CPR_OTP_CTL_REG & ~0x00000200) | (otp_div_bypass << 9);
}

__INLINE uint8_t cpr_otp_ctl__otp_rstn__getf(void)
{
    uint32_t localVal = CPR_OTP_CTL_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE void cpr_otp_ctl__otp_rstn__setf(uint8_t otp_rstn)
{
    ASSERT_ERR(((otp_rstn << 8) & ~0x00000100) == 0);
    CPR_OTP_CTL_REG = (CPR_OTP_CTL_REG & ~0x00000100) | (otp_rstn << 8);
}

__INLINE uint8_t cpr_otp_ctl__otp_gclk_div__getf(void)
{
    uint32_t localVal = CPR_OTP_CTL_REG;
    return ((localVal & 0x000000F0) >> 4);
}

__INLINE void cpr_otp_ctl__otp_gclk_div__setf(uint8_t otp_gclk_div)
{
    ASSERT_ERR(((otp_gclk_div << 4) & ~0x000000F0) == 0);
    CPR_OTP_CTL_REG = (CPR_OTP_CTL_REG & ~0x000000F0) | (otp_gclk_div << 4);
}

__INLINE uint8_t cpr_otp_ctl__otp_gclk_upd__getf(void)
{
    uint32_t localVal = CPR_OTP_CTL_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cpr_otp_ctl__otp_gclk_upd__setf(uint8_t otp_gclk_upd)
{
    ASSERT_ERR(((otp_gclk_upd << 1) & ~0x00000002) == 0);
    CPR_OTP_CTL_REG = (CPR_OTP_CTL_REG & ~0x00000002) | (otp_gclk_upd << 1);
}

__INLINE uint8_t cpr_otp_ctl__otp_hclk_en__getf(void)
{
    uint32_t localVal = CPR_OTP_CTL_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cpr_otp_ctl__otp_hclk_en__setf(uint8_t otp_hclk_en)
{
    ASSERT_ERR(((otp_hclk_en << 0) & ~0x00000001) == 0);
    CPR_OTP_CTL_REG = (CPR_OTP_CTL_REG & ~0x00000001) | (otp_hclk_en << 0);
}


#endif // _xl_REG_CPR_H_

