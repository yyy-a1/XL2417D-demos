#ifndef _xl_REG_PWM_H_
#define _xl_REG_PWM_H_

#include <stdint.h>

#define xl_REG_PWM_BASE_ADDR 0x40017000

#define xl_REG_PWM_DECODING_MASK 0x0000003F

/**
 * @brief PWM_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     06           pwm_en_all   0
 *     05             sleep_en   0
 *     04           sleep_incr   0
 *     03               EN_SEL   0
 *  02:01                 MODE   0x0
 *     00                   EN   0
 * </pre>
 */
#define PWM_EN_REG(i)    (* ((volatile uint32_t *)(0x40017000 + pwm_offset[i])) )
#define PWM_EN_ADDR(i)   (0x40017000 + pwm_offset[i])
#define PWM_EN_OFFSET 0x00000000

__INLINE uint32_t pwm_en_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    return PWM_EN_REG(reg_idx);
}

__INLINE void pwm_en_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 5);
    PWM_EN_REG(reg_idx) = value;
}

// field definitions
#define PWM_EN_ALL_BIT    0x00000040
#define PWM_EN_ALL_POS    6
#define SLEEP_EN_BIT      0x00000020
#define SLEEP_EN_POS      5
#define SLEEP_INCR_BIT    0x00000010
#define SLEEP_INCR_POS    4
#define EN_SEL_BIT        0x00000008
#define EN_SEL_POS        3
#define MODE_MASK         0x00000006
#define MODE_LSB          1
#define MODE_WIDTH        0x00000002
#define EN_BIT            0x00000001
#define EN_POS            0

#define PWM_EN_ALL_RST    0x0
#define SLEEP_EN_RST      0x0
#define SLEEP_INCR_RST    0x0
#define EN_SEL_RST        0x0
#define MODE_RST          0x0
#define EN_RST            0x0

__INLINE void pwm_en_pack(uint32_t reg_idx, uint8_t pwm_en_all, uint8_t sleep_en, uint8_t sleep_incr, uint8_t en_sel, uint8_t mode, uint8_t en)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((pwm_en_all << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((sleep_en << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((sleep_incr << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((en_sel << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((mode << 1) & ~0x00000006) == 0);
    ASSERT_ERR(((en << 0) & ~0x00000001) == 0);
    PWM_EN_REG(reg_idx) =  (pwm_en_all << 6) | (sleep_en << 5) | (sleep_incr << 4) | (en_sel << 3) | (mode << 1) | (en << 0);
}

__INLINE void pwm_en_unpack(uint32_t reg_idx, uint8_t* pwm_en_all, uint8_t* sleep_en, uint8_t* sleep_incr, uint8_t* en_sel, uint8_t* mode, uint8_t* en)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_EN_REG(reg_idx);

    *pwm_en_all = (localVal & 0x00000040) >> 6;
    *sleep_en = (localVal & 0x00000020) >> 5;
    *sleep_incr = (localVal & 0x00000010) >> 4;
    *en_sel = (localVal & 0x00000008) >> 3;
    *mode = (localVal & 0x00000006) >> 1;
    *en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t pwm_en__pwm_en_all__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_EN_REG(reg_idx);
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void pwm_en__pwm_en_all__setf(uint32_t reg_idx, uint8_t pwm_en_all)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((pwm_en_all << 6) & ~0x00000040) == 0);
    PWM_EN_REG(reg_idx) = (PWM_EN_REG(reg_idx) & ~0x00000040) | (pwm_en_all << 6);
}

__INLINE uint8_t pwm_en__sleep_en__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_EN_REG(reg_idx);
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void pwm_en__sleep_en__setf(uint32_t reg_idx, uint8_t sleep_en)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((sleep_en << 5) & ~0x00000020) == 0);
    PWM_EN_REG(reg_idx) = (PWM_EN_REG(reg_idx) & ~0x00000020) | (sleep_en << 5);
}

__INLINE uint8_t pwm_en__sleep_incr__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_EN_REG(reg_idx);
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void pwm_en__sleep_incr__setf(uint32_t reg_idx, uint8_t sleep_incr)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((sleep_incr << 4) & ~0x00000010) == 0);
    PWM_EN_REG(reg_idx) = (PWM_EN_REG(reg_idx) & ~0x00000010) | (sleep_incr << 4);
}

__INLINE uint8_t pwm_en__en_sel__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_EN_REG(reg_idx);
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void pwm_en__en_sel__setf(uint32_t reg_idx, uint8_t en_sel)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((en_sel << 3) & ~0x00000008) == 0);
    PWM_EN_REG(reg_idx) = (PWM_EN_REG(reg_idx) & ~0x00000008) | (en_sel << 3);
}

__INLINE uint8_t pwm_en__mode__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_EN_REG(reg_idx);
    return ((localVal & 0x00000006) >> 1);
}

__INLINE void pwm_en__mode__setf(uint32_t reg_idx, uint8_t mode)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((mode << 1) & ~0x00000006) == 0);
    PWM_EN_REG(reg_idx) = (PWM_EN_REG(reg_idx) & ~0x00000006) | (mode << 1);
}

__INLINE uint8_t pwm_en__en__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_EN_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void pwm_en__en__setf(uint32_t reg_idx, uint8_t en)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((en << 0) & ~0x00000001) == 0);
    PWM_EN_REG(reg_idx) = (PWM_EN_REG(reg_idx) & ~0x00000001) | (en << 0);
}

/**
 * @brief PWM_UP register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00               UPDATE   0
 * </pre>
 */
#define PWM_UP_REG(i)    (* ((volatile uint32_t *)(0x40017004 + pwm_offset[i])) )
#define PWM_UP_ADDR(i)   (0x40017004 + pwm_offset[i])
#define PWM_UP_OFFSET 0x00000004

__INLINE uint32_t pwm_up_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    return PWM_UP_REG(reg_idx);
}

__INLINE void pwm_up_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 5);
    PWM_UP_REG(reg_idx) = value;
}

// field definitions
#define UPDATE_BIT    0x00000001
#define UPDATE_POS    0

#define UPDATE_RST    0x0

__INLINE uint8_t pwm_up__update__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_UP_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void pwm_up__update__setf(uint32_t reg_idx, uint8_t update)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((update << 0) & ~0x00000001) == 0);
    PWM_UP_REG(reg_idx) = update << 0;
}

/**
 * @brief PWM_RST register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00                RESET   0
 * </pre>
 */
#define PWM_RST_REG(i)    (* ((volatile uint32_t *)(0x40017008 + pwm_offset[i])) )
#define PWM_RST_ADDR(i)   (0x40017008 + pwm_offset[i])
#define PWM_RST_OFFSET 0x00000008

__INLINE uint32_t pwm_rst_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    return PWM_RST_REG(reg_idx);
}

__INLINE void pwm_rst_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 5);
    PWM_RST_REG(reg_idx) = value;
}

// field definitions
#define RESET_BIT    0x00000001
#define RESET_POS    0

#define RESET_RST    0x0

__INLINE uint8_t pwm_rst__reset__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_RST_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void pwm_rst__reset__setf(uint32_t reg_idx, uint8_t reset)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((reset << 0) & ~0x00000001) == 0);
    PWM_RST_REG(reg_idx) = reset << 0;
}

/**
 * @brief PWM_PERIOD register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:00               PERIOD   0x0
 * </pre>
 */
#define PWM_PERIOD_REG(i)    (* ((volatile uint32_t *)(0x4001700C + pwm_offset[i])) )
#define PWM_PERIOD_ADDR(i)   (0x4001700C + pwm_offset[i])
#define PWM_PERIOD_OFFSET 0x0000000C

__INLINE uint32_t pwm_period_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    return PWM_PERIOD_REG(reg_idx);
}

__INLINE void pwm_period_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 5);
    PWM_PERIOD_REG(reg_idx) = value;
}

// field definitions
#define PERIOD_MASK   0x000000FF
#define PERIOD_LSB    0
#define PERIOD_WIDTH  0x00000008

#define PERIOD_RST    0x0

__INLINE uint8_t pwm_period__period__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_PERIOD_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x000000FF) == 0);
    return (localVal >> 0);
}

__INLINE void pwm_period__period__setf(uint32_t reg_idx, uint8_t period)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((period << 0) & ~0x000000FF) == 0);
    PWM_PERIOD_REG(reg_idx) = period << 0;
}

/**
 * @brief PWM_OCPY register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:16    OCPY_RATIO_CONFIG   0x0
 *  15:00           OCPY_RATIO   0x0
 * </pre>
 */
#define PWM_OCPY_REG(i)    (* ((volatile uint32_t *)(0x40017010 + pwm_offset[i])) )
#define PWM_OCPY_ADDR(i)   (0x40017010 + pwm_offset[i])
#define PWM_OCPY_OFFSET 0x00000010

__INLINE uint32_t pwm_ocpy_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    return PWM_OCPY_REG(reg_idx);
}

__INLINE void pwm_ocpy_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 5);
    PWM_OCPY_REG(reg_idx) = value;
}

// field definitions
#define OCPY_RATIO_CONFIG_MASK   0xFFFF0000
#define OCPY_RATIO_CONFIG_LSB    16
#define OCPY_RATIO_CONFIG_WIDTH  0x00000010
#define OCPY_RATIO_MASK          0x0000FFFF
#define OCPY_RATIO_LSB           0
#define OCPY_RATIO_WIDTH         0x00000010

#define OCPY_RATIO_CONFIG_RST    0x0
#define OCPY_RATIO_RST           0x0

__INLINE void pwm_ocpy_pack(uint32_t reg_idx, uint16_t ocpy_ratio_config, uint16_t ocpy_ratio)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((ocpy_ratio_config << 16) & ~0xFFFF0000) == 0);
    ASSERT_ERR(((ocpy_ratio << 0) & ~0x0000FFFF) == 0);
    PWM_OCPY_REG(reg_idx) =  (ocpy_ratio_config << 16) | (ocpy_ratio << 0);
}

__INLINE void pwm_ocpy_unpack(uint32_t reg_idx, uint16_t* ocpy_ratio_config, uint16_t* ocpy_ratio)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_OCPY_REG(reg_idx);

    *ocpy_ratio_config = (localVal & 0xFFFF0000) >> 16;
    *ocpy_ratio = (localVal & 0x0000FFFF) >> 0;
}

__INLINE uint16_t pwm_ocpy__ocpy_ratio_config__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_OCPY_REG(reg_idx);
    return ((localVal & 0xFFFF0000) >> 16);
}

__INLINE void pwm_ocpy__ocpy_ratio_config__setf(uint32_t reg_idx, uint16_t ocpy_ratio_config)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((ocpy_ratio_config << 16) & ~0xFFFF0000) == 0);
    PWM_OCPY_REG(reg_idx) = (PWM_OCPY_REG(reg_idx) & ~0xFFFF0000) | (ocpy_ratio_config << 16);
}

__INLINE uint16_t pwm_ocpy__ocpy_ratio__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_OCPY_REG(reg_idx);
    return ((localVal & 0x0000FFFF) >> 0);
}

__INLINE void pwm_ocpy__ocpy_ratio__setf(uint32_t reg_idx, uint16_t ocpy_ratio)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((ocpy_ratio << 0) & ~0x0000FFFF) == 0);
    PWM_OCPY_REG(reg_idx) = (PWM_OCPY_REG(reg_idx) & ~0x0000FFFF) | (ocpy_ratio << 0);
}

/**
 * @brief PWM_COMPEN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00            PWMCOMPEN   0
 * </pre>
 */
#define PWM_COMPEN_REG(i)    (* ((volatile uint32_t *)(0x40017014 + pwm_offset[i])) )
#define PWM_COMPEN_ADDR(i)   (0x40017014 + pwm_offset[i])
#define PWM_COMPEN_OFFSET 0x00000014

__INLINE uint32_t pwm_compen_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    return PWM_COMPEN_REG(reg_idx);
}

__INLINE void pwm_compen_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 5);
    PWM_COMPEN_REG(reg_idx) = value;
}

// field definitions
#define PWMCOMPEN_BIT    0x00000001
#define PWMCOMPEN_POS    0

#define PWMCOMPEN_RST    0x0

__INLINE uint8_t pwm_compen__pwmcompen__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_COMPEN_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void pwm_compen__pwmcompen__setf(uint32_t reg_idx, uint8_t pwmcompen)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((pwmcompen << 0) & ~0x00000001) == 0);
    PWM_COMPEN_REG(reg_idx) = pwmcompen << 0;
}

/**
 * @brief PWM_COMPTIME register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  02:00             COMPTIME   0x0
 * </pre>
 */
#define PWM_COMPTIME_REG(i)    (* ((volatile uint32_t *)(0x40017018 + pwm_offset[i])) )
#define PWM_COMPTIME_ADDR(i)   (0x40017018 + pwm_offset[i])
#define PWM_COMPTIME_OFFSET 0x00000018

__INLINE uint32_t pwm_comptime_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    return PWM_COMPTIME_REG(reg_idx);
}

__INLINE void pwm_comptime_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 5);
    PWM_COMPTIME_REG(reg_idx) = value;
}

// field definitions
#define COMPTIME_MASK   0x00000007
#define COMPTIME_LSB    0
#define COMPTIME_WIDTH  0x00000003

#define COMPTIME_RST    0x0

__INLINE uint8_t pwm_comptime__comptime__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_COMPTIME_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x0000003F) == 0);
    return (localVal >> 0);
}

__INLINE void pwm_comptime__comptime__setf(uint32_t reg_idx, uint8_t comptime)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((comptime << 0) & ~0x0000003F) == 0);
    PWM_COMPTIME_REG(reg_idx) = comptime << 0;
}

/**
 * @brief PWM_BREAK_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  19:17       PWM_BRK_ENABLE   0x0
 *     16         PWM_BRK_SYNC   0
 *  14:12         PWM_BRK_MASK   0x0
 *  11:09          PWM_BRK_INV   0x0
 *     08             BRK_MODE   0
 *     07           BRK_DBC_EN   0
 *  06:01         BRK_DBC_STEP   0x0
 *     00                CLEAR   0
 * </pre>
 */
#define PWM_BREAK_CTL_REG(i)    (* ((volatile uint32_t *)(0x40017020 + pwm_offset[i])) )
#define PWM_BREAK_CTL_ADDR(i)   (0x40017020 + pwm_offset[i])
#define PWM_BREAK_CTL_OFFSET 0x00000020

__INLINE uint32_t pwm_break_ctl_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    return PWM_BREAK_CTL_REG(reg_idx);
}

__INLINE void pwm_break_ctl_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 5);
    PWM_BREAK_CTL_REG(reg_idx) = value;
}

// field definitions
#define PWM_BRK_ENABLE_MASK   0x000E0000
#define PWM_BRK_ENABLE_LSB    17
#define PWM_BRK_ENABLE_WIDTH  0x00000003
#define PWM_BRK_SYNC_BIT      0x00010000
#define PWM_BRK_SYNC_POS      16
#define PWM_BRK_MASK_MASK     0x00007000
#define PWM_BRK_MASK_LSB      12
#define PWM_BRK_MASK_WIDTH    0x00000003
#define PWM_BRK_INV_MASK      0x00000E00
#define PWM_BRK_INV_LSB       9
#define PWM_BRK_INV_WIDTH     0x00000003
#define BRK_MODE_BIT          0x00000100
#define BRK_MODE_POS          8
#define BRK_DBC_EN_BIT        0x00000080
#define BRK_DBC_EN_POS        7
#define BRK_DBC_STEP_MASK     0x0000007E
#define BRK_DBC_STEP_LSB      1
#define BRK_DBC_STEP_WIDTH    0x00000006
#define BRK_CLEAR_BIT         0x00000001
#define BRK_CLEAR_POS         0

#define PWM_BRK_ENABLE_RST    0x0
#define PWM_BRK_SYNC_RST      0x0
#define PWM_BRK_MASK_RST      0x0
#define PWM_BRK_INV_RST       0x0
#define BRK_MODE_RST          0x0
#define BRK_DBC_EN_RST        0x0
#define BRK_DBC_STEP_RST      0x0
#define CLEAR_RST             0x0

__INLINE void pwm_break_ctl_pack(uint32_t reg_idx, uint8_t pwm_brk_enable, uint8_t pwm_brk_mask, uint8_t pwm_brk_inv, uint8_t brk_mode, uint8_t brk_dbc_en, uint8_t brk_dbc_step, uint8_t clear)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((pwm_brk_enable << 17) & ~0x000E0000) == 0);
    ASSERT_ERR(((pwm_brk_mask << 12) & ~0x00007000) == 0);
    ASSERT_ERR(((pwm_brk_inv << 9) & ~0x00000E00) == 0);
    ASSERT_ERR(((brk_mode << 8) & ~0x00000100) == 0);
    ASSERT_ERR(((brk_dbc_en << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((brk_dbc_step << 1) & ~0x0000007E) == 0);
    ASSERT_ERR(((clear << 0) & ~0x00000001) == 0);
    PWM_BREAK_CTL_REG(reg_idx) =  (pwm_brk_enable << 17) | (pwm_brk_mask << 12) | (pwm_brk_inv << 9) | (brk_mode << 8) | (brk_dbc_en << 7) | (brk_dbc_step << 1) | (clear << 0);
}

__INLINE void pwm_break_ctl_unpack(uint32_t reg_idx, uint8_t* pwm_brk_enable, uint8_t* pwm_brk_sync, uint8_t* pwm_brk_mask, uint8_t* pwm_brk_inv, uint8_t* brk_mode, uint8_t* brk_dbc_en, uint8_t* brk_dbc_step, uint8_t* clear)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_BREAK_CTL_REG(reg_idx);

    *pwm_brk_enable = (localVal & 0x000E0000) >> 17;
    *pwm_brk_sync = (localVal & 0x00010000) >> 16;
    *pwm_brk_mask = (localVal & 0x00007000) >> 12;
    *pwm_brk_inv = (localVal & 0x00000E00) >> 9;
    *brk_mode = (localVal & 0x00000100) >> 8;
    *brk_dbc_en = (localVal & 0x00000080) >> 7;
    *brk_dbc_step = (localVal & 0x0000007E) >> 1;
    *clear = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t pwm_break_ctl__pwm_brk_enable__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_BREAK_CTL_REG(reg_idx);
    return ((localVal & 0x000E0000) >> 17);
}

__INLINE void pwm_break_ctl__pwm_brk_enable__setf(uint32_t reg_idx, uint8_t pwm_brk_enable)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((pwm_brk_enable << 17) & ~0x000E0000) == 0);
    PWM_BREAK_CTL_REG(reg_idx) = (PWM_BREAK_CTL_REG(reg_idx) & ~0x000E0000) | (pwm_brk_enable << 17);
}

__INLINE uint8_t pwm_break_ctl__pwm_brk_sync__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_BREAK_CTL_REG(reg_idx);
    return ((localVal & 0x00010000) >> 16);
}

__INLINE uint8_t pwm_break_ctl__pwm_brk_mask__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_BREAK_CTL_REG(reg_idx);
    return ((localVal & 0x00007000) >> 12);
}

__INLINE void pwm_break_ctl__pwm_brk_mask__setf(uint32_t reg_idx, uint8_t pwm_brk_mask)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((pwm_brk_mask << 12) & ~0x00007000) == 0);
    PWM_BREAK_CTL_REG(reg_idx) = (PWM_BREAK_CTL_REG(reg_idx) & ~0x00007000) | (pwm_brk_mask << 12);
}

__INLINE uint8_t pwm_break_ctl__pwm_brk_inv__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_BREAK_CTL_REG(reg_idx);
    return ((localVal & 0x00000E00) >> 9);
}

__INLINE void pwm_break_ctl__pwm_brk_inv__setf(uint32_t reg_idx, uint8_t pwm_brk_inv)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((pwm_brk_inv << 9) & ~0x00000E00) == 0);
    PWM_BREAK_CTL_REG(reg_idx) = (PWM_BREAK_CTL_REG(reg_idx) & ~0x00000E00) | (pwm_brk_inv << 9);
}

__INLINE uint8_t pwm_break_ctl__brk_mode__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_BREAK_CTL_REG(reg_idx);
    return ((localVal & 0x00000100) >> 8);
}

__INLINE void pwm_break_ctl__brk_mode__setf(uint32_t reg_idx, uint8_t brk_mode)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((brk_mode << 8) & ~0x00000100) == 0);
    PWM_BREAK_CTL_REG(reg_idx) = (PWM_BREAK_CTL_REG(reg_idx) & ~0x00000100) | (brk_mode << 8);
}

__INLINE uint8_t pwm_break_ctl__brk_dbc_en__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_BREAK_CTL_REG(reg_idx);
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void pwm_break_ctl__brk_dbc_en__setf(uint32_t reg_idx, uint8_t brk_dbc_en)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((brk_dbc_en << 7) & ~0x00000080) == 0);
    PWM_BREAK_CTL_REG(reg_idx) = (PWM_BREAK_CTL_REG(reg_idx) & ~0x00000080) | (brk_dbc_en << 7);
}

__INLINE uint8_t pwm_break_ctl__brk_dbc_step__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_BREAK_CTL_REG(reg_idx);
    return ((localVal & 0x0000007E) >> 1);
}

__INLINE void pwm_break_ctl__brk_dbc_step__setf(uint32_t reg_idx, uint8_t brk_dbc_step)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((brk_dbc_step << 1) & ~0x0000007E) == 0);
    PWM_BREAK_CTL_REG(reg_idx) = (PWM_BREAK_CTL_REG(reg_idx) & ~0x0000007E) | (brk_dbc_step << 1);
}

__INLINE uint8_t pwm_break_ctl__clear__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_BREAK_CTL_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void pwm_break_ctl__clear__setf(uint32_t reg_idx, uint8_t clear)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((clear << 0) & ~0x00000001) == 0);
    PWM_BREAK_CTL_REG(reg_idx) = (PWM_BREAK_CTL_REG(reg_idx) & ~0x00000001) | (clear << 0);
}


#endif // _xl_REG_PWM_H_

