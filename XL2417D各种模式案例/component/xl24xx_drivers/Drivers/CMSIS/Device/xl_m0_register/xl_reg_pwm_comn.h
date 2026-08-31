#ifndef _xl_REG_PWM_COMN_H_
#define _xl_REG_PWM_COMN_H_

#include <stdint.h>

#define xl_REG_PWM_COMN_BASE_ADDR 0x40017C00

#define xl_REG_PWM_COMN_DECODING_MASK 0x0000003F

#define PWM_COMMON_REG_SIZE 0x04

/**
 * @brief CAP_TIM_VAL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00        CAPTURE_VALUE   0x0
 * </pre>
 */
#define CAP_TIM_VAL_REG(i)    (* ((volatile uint32_t *)(0x40017C00 + i*PWM_COMMON_REG_SIZE)) )
#define CAP_TIM_VAL_ADDR(i)   (0x40017C00 + i*PWM_COMMON_REG_SIZE)
#define CAP_TIM_VAL_OFFSET 0x00000000

__INLINE uint32_t cap_tim_val_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return CAP_TIM_VAL_REG(reg_idx);
}

// field definitions
#define CAPTURE_VALUE_MASK   0x0000FFFF
#define CAPTURE_VALUE_LSB    0
#define CAPTURE_VALUE_WIDTH  0x00000010

#define CAPTURE_VALUE_RST    0x0

__INLINE uint16_t cap_tim_val__capture_value__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = CAP_TIM_VAL_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

/**
 * @brief PWM_CAP_TIM_INT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     02         CAPTURE_UPD2   0
 *     01         CAPTURE_UPD1   0
 *     00         CAPTURE_UPD0   0
 * </pre>
 */
#define PWM_CAP_TIM_INT_REG    (*(volatile uint32_t *)(0x40017C0C))
#define PWM_CAP_TIM_INT_ADDR   0x40017C0C
#define PWM_CAP_TIM_INT_OFFSET 0x0000000C

__INLINE uint32_t pwm_cap_tim_int_get(void)
{
    return PWM_CAP_TIM_INT_REG;
}

__INLINE void pwm_cap_tim_int_set(uint32_t value)
{
    PWM_CAP_TIM_INT_REG = value;
}

// field definitions
#define CAPTURE_UPD2_BIT    0x00000004
#define CAPTURE_UPD2_POS    2
#define CAPTURE_UPD1_BIT    0x00000002
#define CAPTURE_UPD1_POS    1
#define CAPTURE_UPD0_BIT    0x00000001
#define CAPTURE_UPD0_POS    0

#define CAPTURE_UPD2_RST    0x0
#define CAPTURE_UPD1_RST    0x0
#define CAPTURE_UPD0_RST    0x0

__INLINE void pwm_cap_tim_int_pack(uint8_t capture_upd2, uint8_t capture_upd1, uint8_t capture_upd0)
{
    ASSERT_ERR(((capture_upd2 << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((capture_upd1 << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((capture_upd0 << 0) & ~0x00000001) == 0);
    PWM_CAP_TIM_INT_REG =  (capture_upd2 << 2) | (capture_upd1 << 1) | (capture_upd0 << 0);
}

__INLINE void pwm_cap_tim_int_unpack(uint8_t* capture_upd2, uint8_t* capture_upd1, uint8_t* capture_upd0)
{
    uint32_t localVal = PWM_CAP_TIM_INT_REG;

    *capture_upd2 = (localVal & 0x00000004) >> 2;
    *capture_upd1 = (localVal & 0x00000002) >> 1;
    *capture_upd0 = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t pwm_cap_tim_int__capture_upd2__getf(void)
{
    uint32_t localVal = PWM_CAP_TIM_INT_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void pwm_cap_tim_int__capture_upd2__setf(uint8_t capture_upd2)
{
    ASSERT_ERR(((capture_upd2 << 2) & ~0x00000004) == 0);
    PWM_CAP_TIM_INT_REG = (PWM_CAP_TIM_INT_REG & ~0x00000004) | (capture_upd2 << 2);
}

__INLINE uint8_t pwm_cap_tim_int__capture_upd1__getf(void)
{
    uint32_t localVal = PWM_CAP_TIM_INT_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void pwm_cap_tim_int__capture_upd1__setf(uint8_t capture_upd1)
{
    ASSERT_ERR(((capture_upd1 << 1) & ~0x00000002) == 0);
    PWM_CAP_TIM_INT_REG = (PWM_CAP_TIM_INT_REG & ~0x00000002) | (capture_upd1 << 1);
}

__INLINE uint8_t pwm_cap_tim_int__capture_upd0__getf(void)
{
    uint32_t localVal = PWM_CAP_TIM_INT_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void pwm_cap_tim_int__capture_upd0__setf(uint8_t capture_upd0)
{
    ASSERT_ERR(((capture_upd0 << 0) & ~0x00000001) == 0);
    PWM_CAP_TIM_INT_REG = (PWM_CAP_TIM_INT_REG & ~0x00000001) | (capture_upd0 << 0);
}

/**
 * @brief PWM_CAP_TIM_INT_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     02      capture_upd2_en   0
 *     01      capture_upd1_en   0
 *     00      capture_upd0_en   0
 * </pre>
 */
#define PWM_CAP_TIM_INT_EN_REG    (*(volatile uint32_t *)(0x40017C10))
#define PWM_CAP_TIM_INT_EN_ADDR   0x40017C10
#define PWM_CAP_TIM_INT_EN_OFFSET 0x00000010

__INLINE uint32_t pwm_cap_tim_int_en_get(void)
{
    return PWM_CAP_TIM_INT_EN_REG;
}

__INLINE void pwm_cap_tim_int_en_set(uint32_t value)
{
    PWM_CAP_TIM_INT_EN_REG = value;
}

// field definitions
#define CAPTURE_UPD_2_EN_BIT    0x00000004
#define CAPTURE_UPD_2_EN_POS    2
#define CAPTURE_UPD_1_EN_BIT    0x00000002
#define CAPTURE_UPD_1_EN_POS    1
#define CAPTURE_UPD_0_EN_BIT    0x00000001
#define CAPTURE_UPD_0_EN_POS    0

#define CAPTURE_UPD_2_EN_RST    0x0
#define CAPTURE_UPD_1_EN_RST    0x0
#define CAPTURE_UPD_0_EN_RST    0x0

__INLINE void pwm_cap_tim_int_en_pack(uint8_t capture_upd2_en, uint8_t capture_upd1_en, uint8_t capture_upd0_en)
{
    ASSERT_ERR(((capture_upd2_en << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((capture_upd1_en << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((capture_upd0_en << 0) & ~0x00000001) == 0);
    PWM_CAP_TIM_INT_EN_REG =  (capture_upd2_en << 2) | (capture_upd1_en << 1) | (capture_upd0_en << 0);
}

__INLINE void pwm_cap_tim_int_en_unpack(uint8_t* capture_upd2_en, uint8_t* capture_upd1_en, uint8_t* capture_upd0_en)
{
    uint32_t localVal = PWM_CAP_TIM_INT_EN_REG;

    *capture_upd2_en = (localVal & 0x00000004) >> 2;
    *capture_upd1_en = (localVal & 0x00000002) >> 1;
    *capture_upd0_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t pwm_cap_tim_int_en__capture_upd_2_en__getf(void)
{
    uint32_t localVal = PWM_CAP_TIM_INT_EN_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void pwm_cap_tim_int_en__capture_upd_2_en__setf(uint8_t capture_upd2_en)
{
    ASSERT_ERR(((capture_upd2_en << 2) & ~0x00000004) == 0);
    PWM_CAP_TIM_INT_EN_REG = (PWM_CAP_TIM_INT_EN_REG & ~0x00000004) | (capture_upd2_en << 2);
}

__INLINE uint8_t pwm_cap_tim_int_en__capture_upd_1_en__getf(void)
{
    uint32_t localVal = PWM_CAP_TIM_INT_EN_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void pwm_cap_tim_int_en__capture_upd_1_en__setf(uint8_t capture_upd1_en)
{
    ASSERT_ERR(((capture_upd1_en << 1) & ~0x00000002) == 0);
    PWM_CAP_TIM_INT_EN_REG = (PWM_CAP_TIM_INT_EN_REG & ~0x00000002) | (capture_upd1_en << 1);
}

__INLINE uint8_t pwm_cap_tim_int_en__capture_upd_0_en__getf(void)
{
    uint32_t localVal = PWM_CAP_TIM_INT_EN_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void pwm_cap_tim_int_en__capture_upd_0_en__setf(uint8_t capture_upd0_en)
{
    ASSERT_ERR(((capture_upd0_en << 0) & ~0x00000001) == 0);
    PWM_CAP_TIM_INT_EN_REG = (PWM_CAP_TIM_INT_EN_REG & ~0x00000001) | (capture_upd0_en << 0);
}

/**
 * @brief PWM_CAP_TIM_INT_RAW register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     02     capture_upd2_raw   0
 *     01     capture_upd1_raw   0
 *     00     capture_upd0_raw   0
 * </pre>
 */
#define PWM_CAP_TIM_INT_RAW_REG    (*(volatile uint32_t *)(0x40017C14))
#define PWM_CAP_TIM_INT_RAW_ADDR   0x40017C14
#define PWM_CAP_TIM_INT_RAW_OFFSET 0x00000014

__INLINE uint32_t pwm_cap_tim_int_raw_get(void)
{
    return PWM_CAP_TIM_INT_RAW_REG;
}

// field definitions
#define CAPTURE_UPD_2_RAW_BIT    0x00000004
#define CAPTURE_UPD_2_RAW_POS    2
#define CAPTURE_UPD_1_RAW_BIT    0x00000002
#define CAPTURE_UPD_1_RAW_POS    1
#define CAPTURE_UPD_0_RAW_BIT    0x00000001
#define CAPTURE_UPD_0_RAW_POS    0

#define CAPTURE_UPD_2_RAW_RST    0x0
#define CAPTURE_UPD_1_RAW_RST    0x0
#define CAPTURE_UPD_0_RAW_RST    0x0

__INLINE void pwm_cap_tim_int_raw_unpack(uint8_t* capture_upd2_raw, uint8_t* capture_upd1_raw, uint8_t* capture_upd0_raw)
{
    uint32_t localVal = PWM_CAP_TIM_INT_RAW_REG;

    *capture_upd2_raw = (localVal & 0x00000004) >> 2;
    *capture_upd1_raw = (localVal & 0x00000002) >> 1;
    *capture_upd0_raw = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t pwm_cap_tim_int_raw__capture_upd_2_raw__getf(void)
{
    uint32_t localVal = PWM_CAP_TIM_INT_RAW_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE uint8_t pwm_cap_tim_int_raw__capture_upd_1_raw__getf(void)
{
    uint32_t localVal = PWM_CAP_TIM_INT_RAW_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t pwm_cap_tim_int_raw__capture_upd_0_raw__getf(void)
{
    uint32_t localVal = PWM_CAP_TIM_INT_RAW_REG;
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief CAP_TIM_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  23:19          CLK_DIV_VAL   0x0
 *  18:16      CAPTURE_SIG_SEL   0x0
 *     14               DBC_EN   0
 *  13:08             DBC_STEP   0x0
 *  05:04         CAPTURE_MODE   0x0
 *  03:02          CAPTURE_PSC   0x0
 *     01       capture_enable   0
 *     00    COMMON_CNT_ENABLE   0
 * </pre>
 */
#define CAP_TIM_CTL_REG(i)    (* ((volatile uint32_t *)(0x40017C18 + i*PWM_COMMON_REG_SIZE)) )
#define CAP_TIM_CTL_ADDR(i)   (0x40017C18 + i*PWM_COMMON_REG_SIZE)
#define CAP_TIM_CTL_OFFSET 0x00000018

__INLINE uint32_t cap_tim_ctl_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    return CAP_TIM_CTL_REG(reg_idx);
}

__INLINE void cap_tim_ctl_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 2);
    CAP_TIM_CTL_REG(reg_idx) = value;
}

// field definitions
#define CLK_DIV_VAL_MASK         0x00F80000
#define CLK_DIV_VAL_LSB          19
#define CLK_DIV_VAL_WIDTH        0x00000005
#define CAPTURE_SIG_SEL_MASK     0x00070000
#define CAPTURE_SIG_SEL_LSB      16
#define CAPTURE_SIG_SEL_WIDTH    0x00000003
#define DBC_EN_BIT               0x00004000
#define DBC_EN_POS               14
#define DBC_STEP_MASK            0x00003F00
#define DBC_STEP_LSB             8
#define DBC_STEP_WIDTH           0x00000006
#define CAPTURE_MODE_MASK        0x00000030
#define CAPTURE_MODE_LSB         4
#define CAPTURE_MODE_WIDTH       0x00000002
#define CAPTURE_PSC_MASK         0x0000000C
#define CAPTURE_PSC_LSB          2
#define CAPTURE_PSC_WIDTH        0x00000002
#define CAPTURE_ENABLE_BIT       0x00000002
#define CAPTURE_ENABLE_POS       1
#define COMMON_CNT_ENABLE_BIT    0x00000001
#define COMMON_CNT_ENABLE_POS    0

#define CLK_DIV_VAL_RST          0x0
#define CAPTURE_SIG_SEL_RST      0x0
#define DBC_EN_RST               0x0
#define DBC_STEP_RST             0x0
#define CAPTURE_MODE_RST         0x0
#define CAPTURE_PSC_RST          0x0
#define CAPTURE_ENABLE_RST       0x0
#define COMMON_CNT_ENABLE_RST    0x0

__INLINE void cap_tim_ctl_pack(uint32_t reg_idx, uint8_t clk_div_val, uint8_t capture_sig_sel, uint8_t dbc_en, uint8_t dbc_step, uint8_t capture_mode, uint8_t capture_psc, uint8_t capture_enable, uint8_t common_cnt_enable)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((clk_div_val << 19) & ~0x00F80000) == 0);
    ASSERT_ERR(((capture_sig_sel << 16) & ~0x00070000) == 0);
    ASSERT_ERR(((dbc_en << 14) & ~0x00004000) == 0);
    ASSERT_ERR(((dbc_step << 8) & ~0x00003F00) == 0);
    ASSERT_ERR(((capture_mode << 4) & ~0x00000030) == 0);
    ASSERT_ERR(((capture_psc << 2) & ~0x0000000C) == 0);
    ASSERT_ERR(((capture_enable << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((common_cnt_enable << 0) & ~0x00000001) == 0);
    CAP_TIM_CTL_REG(reg_idx) =  (clk_div_val << 19) | (capture_sig_sel << 16) | (dbc_en << 14) | (dbc_step << 8) | (capture_mode << 4) | (capture_psc << 2) | (capture_enable << 1) | (common_cnt_enable << 0);
}

__INLINE void cap_tim_ctl_unpack(uint32_t reg_idx, uint8_t* clk_div_val, uint8_t* capture_sig_sel, uint8_t* dbc_en, uint8_t* dbc_step, uint8_t* capture_mode, uint8_t* capture_psc, uint8_t* capture_enable, uint8_t* common_cnt_enable)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = CAP_TIM_CTL_REG(reg_idx);

    *clk_div_val = (localVal & 0x00F80000) >> 19;
    *capture_sig_sel = (localVal & 0x00070000) >> 16;
    *dbc_en = (localVal & 0x00004000) >> 14;
    *dbc_step = (localVal & 0x00003F00) >> 8;
    *capture_mode = (localVal & 0x00000030) >> 4;
    *capture_psc = (localVal & 0x0000000C) >> 2;
    *capture_enable = (localVal & 0x00000002) >> 1;
    *common_cnt_enable = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cap_tim_ctl__clk_div_val__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = CAP_TIM_CTL_REG(reg_idx);
    return ((localVal & 0x00F80000) >> 19);
}

__INLINE void cap_tim_ctl__clk_div_val__setf(uint32_t reg_idx, uint8_t clk_div_val)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((clk_div_val << 19) & ~0x00F80000) == 0);
    CAP_TIM_CTL_REG(reg_idx) = (CAP_TIM_CTL_REG(reg_idx) & ~0x00F80000) | (clk_div_val << 19);
}

__INLINE uint8_t cap_tim_ctl__capture_sig_sel__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = CAP_TIM_CTL_REG(reg_idx);
    return ((localVal & 0x00070000) >> 16);
}

__INLINE void cap_tim_ctl__capture_sig_sel__setf(uint32_t reg_idx, uint8_t capture_sig_sel)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((capture_sig_sel << 16) & ~0x00070000) == 0);
    CAP_TIM_CTL_REG(reg_idx) = (CAP_TIM_CTL_REG(reg_idx) & ~0x00070000) | (capture_sig_sel << 16);
}

__INLINE uint8_t cap_tim_ctl__dbc_en__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = CAP_TIM_CTL_REG(reg_idx);
    return ((localVal & 0x00004000) >> 14);
}

__INLINE void cap_tim_ctl__dbc_en__setf(uint32_t reg_idx, uint8_t dbc_en)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((dbc_en << 14) & ~0x00004000) == 0);
    CAP_TIM_CTL_REG(reg_idx) = (CAP_TIM_CTL_REG(reg_idx) & ~0x00004000) | (dbc_en << 14);
}

__INLINE uint8_t cap_tim_ctl__dbc_step__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = CAP_TIM_CTL_REG(reg_idx);
    return ((localVal & 0x00003F00) >> 8);
}

__INLINE void cap_tim_ctl__dbc_step__setf(uint32_t reg_idx, uint8_t dbc_step)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((dbc_step << 8) & ~0x00003F00) == 0);
    CAP_TIM_CTL_REG(reg_idx) = (CAP_TIM_CTL_REG(reg_idx) & ~0x00003F00) | (dbc_step << 8);
}

__INLINE uint8_t cap_tim_ctl__capture_mode__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = CAP_TIM_CTL_REG(reg_idx);
    return ((localVal & 0x00000030) >> 4);
}

__INLINE void cap_tim_ctl__capture_mode__setf(uint32_t reg_idx, uint8_t capture_mode)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((capture_mode << 4) & ~0x00000030) == 0);
    CAP_TIM_CTL_REG(reg_idx) = (CAP_TIM_CTL_REG(reg_idx) & ~0x00000030) | (capture_mode << 4);
}

__INLINE uint8_t cap_tim_ctl__capture_psc__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = CAP_TIM_CTL_REG(reg_idx);
    return ((localVal & 0x0000000C) >> 2);
}

__INLINE void cap_tim_ctl__capture_psc__setf(uint32_t reg_idx, uint8_t capture_psc)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((capture_psc << 2) & ~0x0000000C) == 0);
    CAP_TIM_CTL_REG(reg_idx) = (CAP_TIM_CTL_REG(reg_idx) & ~0x0000000C) | (capture_psc << 2);
}

__INLINE uint8_t cap_tim_ctl__capture_enable__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = CAP_TIM_CTL_REG(reg_idx);
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cap_tim_ctl__capture_enable__setf(uint32_t reg_idx, uint8_t capture_enable)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((capture_enable << 1) & ~0x00000002) == 0);
    CAP_TIM_CTL_REG(reg_idx) = (CAP_TIM_CTL_REG(reg_idx) & ~0x00000002) | (capture_enable << 1);
}

__INLINE uint8_t cap_tim_ctl__common_cnt_enable__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 2);
    uint32_t localVal = CAP_TIM_CTL_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cap_tim_ctl__common_cnt_enable__setf(uint32_t reg_idx, uint8_t common_cnt_enable)
{
    ASSERT_ERR(reg_idx <= 2);
    ASSERT_ERR(((common_cnt_enable << 0) & ~0x00000001) == 0);
    CAP_TIM_CTL_REG(reg_idx) = (CAP_TIM_CTL_REG(reg_idx) & ~0x00000001) | (common_cnt_enable << 0);
}


#endif // _xl_REG_PWM_COMN_H_

