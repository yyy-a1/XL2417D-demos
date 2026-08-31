#ifndef _xl_REG_PWM_TIMER_H_
#define _xl_REG_PWM_TIMER_H_

#include <stdint.h>
#include "xl_reg_offset.h"

#define xl_REG_PWM_TIMER_BASE_ADDR 0x40017D00

#define xl_REG_PWM_TIMER_DECODING_MASK 0x000000FF

#define PWM_TIMER_REG_SIZE 0x14

#define PWM_LOAD_CNT2_REG_SIZE 0x04

/**
 * @brief PWM_TIMER_LOADCOUNT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00             TIMER_LC   0x0
 * </pre>
 */
#define PWM_TIMER_LOADCOUNT_REG(i)    (* ((volatile uint32_t *)(0x40017D00 + i*PWM_TIMER_REG_SIZE)) )
#define PWM_TIMER_LOADCOUNT_ADDR(i)   (0x40017D00 + i*PWM_TIMER_REG_SIZE)
#define PWM_TIMER_LOADCOUNT_OFFSET 0x00000000

__INLINE uint32_t pwm_timer_loadcount_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    return PWM_TIMER_LOADCOUNT_REG(reg_idx);
}

__INLINE void pwm_timer_loadcount_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 5);
    PWM_TIMER_LOADCOUNT_REG(reg_idx) = value;
}

// field definitions
#define TIMER_LC_MASK   0x0000FFFF
#define TIMER_LC_LSB    0
#define TIMER_LC_WIDTH  0x00000010

#define TIMER_LC_RST    0x0

__INLINE uint16_t pwm_timer_loadcount__timer_lc__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_TIMER_LOADCOUNT_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

__INLINE void pwm_timer_loadcount__timer_lc__setf(uint32_t reg_idx, uint16_t timer_lc)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((timer_lc << 0) & ~0x0000FFFF) == 0);
    PWM_TIMER_LOADCOUNT_REG(reg_idx) = timer_lc << 0;
}

/**
 * @brief PWM_TIMER_CURRENTVAL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00             TIMER_CV   0x0
 * </pre>
 */
#define PWM_TIMER_CURRENTVAL_REG(i)    (* ((volatile uint32_t *)(0x40017D04 + i*PWM_TIMER_REG_SIZE)) )
#define PWM_TIMER_CURRENTVAL_ADDR(i)   (0x40017D04 + i*PWM_TIMER_REG_SIZE)
#define PWM_TIMER_CURRENTVAL_OFFSET 0x00000004

__INLINE uint32_t pwm_timer_currentval_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    return PWM_TIMER_CURRENTVAL_REG(reg_idx);
}

// field definitions
#define TIMER_CV_MASK   0x0000FFFF
#define TIMER_CV_LSB    0
#define TIMER_CV_WIDTH  0x00000010

#define TIMER_CV_RST    0x0

__INLINE uint16_t pwm_timer_currentval__timer_cv__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_TIMER_CURRENTVAL_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

/**
 * @brief PWM_TIMER_CONTROLREG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04    TIMER_ON10OPWM_EN   0
 *     03            TIMER_PWM   0
 *     02       TIMER_INT_MASK   0
 *     01           TIMER_MODE   0
 *     00             TIMER_EN   0
 * </pre>
 */
#define PWM_TIMER_CONTROLREG_REG(i)    (* ((volatile uint32_t *)(0x40017D08 + i*PWM_TIMER_REG_SIZE)) )
#define PWM_TIMER_CONTROLREG_ADDR(i)   (0x40017D08 + i*PWM_TIMER_REG_SIZE)
#define PWM_TIMER_CONTROLREG_OFFSET 0x00000008

__INLINE uint32_t pwm_timer_controlreg_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    return PWM_TIMER_CONTROLREG_REG(reg_idx);
}

__INLINE void pwm_timer_controlreg_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 5);
    PWM_TIMER_CONTROLREG_REG(reg_idx) = value;
}

// field definitions
#define TIMER_ON10OPWM_EN_BIT    0x00000010
#define TIMER_ON10OPWM_EN_POS    4
#define TIMER_PWM_BIT            0x00000008
#define TIMER_PWM_POS            3
#define TIMER_INT_MASK_BIT       0x00000004
#define TIMER_INT_MASK_POS       2
#define TIMER_MODE_BIT           0x00000002
#define TIMER_MODE_POS           1
#define TIMER_EN_BIT             0x00000001
#define TIMER_EN_POS             0

#define TIMER_ON10OPWM_EN_RST    0x0
#define TIMER_PWM_RST            0x0
#define TIMER_INT_MASK_RST       0x0
#define TIMER_MODE_RST           0x0
#define TIMER_EN_RST             0x0

__INLINE void pwm_timer_controlreg_pack(uint32_t reg_idx, uint8_t timer_int_mask, uint8_t timer_mode, uint8_t timer_en)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((timer_int_mask << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((timer_mode << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((timer_en << 0) & ~0x00000001) == 0);
    PWM_TIMER_CONTROLREG_REG(reg_idx) =  (timer_int_mask << 2) | (timer_mode << 1) | (timer_en << 0);
}

__INLINE void pwm_timer_controlreg_unpack(uint32_t reg_idx, uint8_t* timer_on10opwm_en, uint8_t* timer_pwm, uint8_t* timer_int_mask, uint8_t* timer_mode, uint8_t* timer_en)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_TIMER_CONTROLREG_REG(reg_idx);

    *timer_on10opwm_en = (localVal & 0x00000010) >> 4;
    *timer_pwm = (localVal & 0x00000008) >> 3;
    *timer_int_mask = (localVal & 0x00000004) >> 2;
    *timer_mode = (localVal & 0x00000002) >> 1;
    *timer_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t pwm_timer_controlreg__timer_on10opwm_en__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_TIMER_CONTROLREG_REG(reg_idx);
    return ((localVal & 0x00000010) >> 4);
}

__INLINE uint8_t pwm_timer_controlreg__timer_pwm__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_TIMER_CONTROLREG_REG(reg_idx);
    return ((localVal & 0x00000008) >> 3);
}

__INLINE uint8_t pwm_timer_controlreg__timer_int_mask__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_TIMER_CONTROLREG_REG(reg_idx);
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void pwm_timer_controlreg__timer_int_mask__setf(uint32_t reg_idx, uint8_t timer_int_mask)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((timer_int_mask << 2) & ~0x00000004) == 0);
    PWM_TIMER_CONTROLREG_REG(reg_idx) = (PWM_TIMER_CONTROLREG_REG(reg_idx) & ~0x00000004) | (timer_int_mask << 2);
}

__INLINE uint8_t pwm_timer_controlreg__timer_mode__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_TIMER_CONTROLREG_REG(reg_idx);
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void pwm_timer_controlreg__timer_mode__setf(uint32_t reg_idx, uint8_t timer_mode)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((timer_mode << 1) & ~0x00000002) == 0);
    PWM_TIMER_CONTROLREG_REG(reg_idx) = (PWM_TIMER_CONTROLREG_REG(reg_idx) & ~0x00000002) | (timer_mode << 1);
}

__INLINE uint8_t pwm_timer_controlreg__timer_en__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_TIMER_CONTROLREG_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void pwm_timer_controlreg__timer_en__setf(uint32_t reg_idx, uint8_t timer_en)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((timer_en << 0) & ~0x00000001) == 0);
    PWM_TIMER_CONTROLREG_REG(reg_idx) = (PWM_TIMER_CONTROLREG_REG(reg_idx) & ~0x00000001) | (timer_en << 0);
}

/**
 * @brief PWM_TIMER_EOI register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00            Timer_EOI   0
 * </pre>
 */
#define PWM_TIMER_EOI_REG(i)    (* ((volatile uint32_t *)(0x40017D0C + i*PWM_TIMER_REG_SIZE)) )
#define PWM_TIMER_EOI_ADDR(i)   (0x40017D0C + i*PWM_TIMER_REG_SIZE)
#define PWM_TIMER_EOI_OFFSET 0x0000000C

__INLINE uint32_t pwm_timer_eoi_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    return PWM_TIMER_EOI_REG(reg_idx);
}

// field definitions
#define TIMER_EOI_BIT    0x00000001
#define TIMER_EOI_POS    0

#define TIMER_EOI_RST    0x0

__INLINE uint8_t pwm_timer_eoi__timer_eoi__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_TIMER_EOI_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief PWM_TIMER_INTSTAT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00             Timer_IS   0
 * </pre>
 */
#define PWM_TIMER_INTSTAT_REG(i)    (* ((volatile uint32_t *)(0x40017D10 + i*PWM_TIMER_REG_SIZE)) )
#define PWM_TIMER_INTSTAT_ADDR(i)   (0x40017D10 + i*PWM_TIMER_REG_SIZE)
#define PWM_TIMER_INTSTAT_OFFSET 0x00000010

__INLINE uint32_t pwm_timer_intstat_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    return PWM_TIMER_INTSTAT_REG(reg_idx);
}

// field definitions
#define TIMER_IS_BIT    0x00000001
#define TIMER_IS_POS    0

#define TIMER_IS_RST    0x0

__INLINE uint8_t pwm_timer_intstat__timer_is__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_TIMER_INTSTAT_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief PWM_TIMER_A_TIS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  05:00            Timers_IS   0x0
 * </pre>
 */
#define PWM_TIMER_A_TIS_REG    (*(volatile uint32_t *)(0x40017DA0))
#define PWM_TIMER_A_TIS_ADDR   0x40017DA0
#define PWM_TIMER_A_TIS_OFFSET 0x000000A0

__INLINE uint32_t pwm_timer_a_tis_get(void)
{
    return PWM_TIMER_A_TIS_REG;
}

// field definitions
#define TIMERS_IS_MASK   0x0000003F
#define TIMERS_IS_LSB    0
#define TIMERS_IS_WIDTH  0x00000006

#define TIMERS_IS_RST    0x0

__INLINE uint8_t pwm_timer_a_tis__timers_is__getf(void)
{
    uint32_t localVal = PWM_TIMER_A_TIS_REG;
    ASSERT_ERR((localVal & ~0x0000003F) == 0);
    return (localVal >> 0);
}

/**
 * @brief PWM_TIMER_A_TEOI register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  05:00           TIMERS_EOI   0x0
 * </pre>
 */
#define PWM_TIMER_A_TEOI_REG    (*(volatile uint32_t *)(0x40017DA4))
#define PWM_TIMER_A_TEOI_ADDR   0x40017DA4
#define PWM_TIMER_A_TEOI_OFFSET 0x000000A4

__INLINE uint32_t pwm_timer_a_teoi_get(void)
{
    return PWM_TIMER_A_TEOI_REG;
}

// field definitions
#define TIMERS_EOI_MASK   0x0000003F
#define TIMERS_EOI_LSB    0
#define TIMERS_EOI_WIDTH  0x00000006

#define TIMERS_EOI_RST    0x0

__INLINE uint8_t pwm_timer_a_teoi__timers_eoi__getf(void)
{
    uint32_t localVal = PWM_TIMER_A_TEOI_REG;
    ASSERT_ERR((localVal & ~0x0000003F) == 0);
    return (localVal >> 0);
}

/**
 * @brief PWM_TIMER_A_TRIS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  05:00           TIMERS_RIS   0x0
 * </pre>
 */
#define PWM_TIMER_A_TRIS_REG    (*(volatile uint32_t *)(0x40017DA8))
#define PWM_TIMER_A_TRIS_ADDR   0x40017DA8
#define PWM_TIMER_A_TRIS_OFFSET 0x000000A8

__INLINE uint32_t pwm_timer_a_tris_get(void)
{
    return PWM_TIMER_A_TRIS_REG;
}

// field definitions
#define TIMERS_RIS_MASK   0x0000003F
#define TIMERS_RIS_LSB    0
#define TIMERS_RIS_WIDTH  0x00000006

#define TIMERS_RIS_RST    0x0

__INLINE uint8_t pwm_timer_a_tris__timers_ris__getf(void)
{
    uint32_t localVal = PWM_TIMER_A_TRIS_REG;
    ASSERT_ERR((localVal & ~0x0000003F) == 0);
    return (localVal >> 0);
}

/**
 * @brief PWM_TIMER_TCOMP register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00          TIMERS_COMP   0x0
 * </pre>
 */
#define PWM_TIMER_TCOMP_REG    (*(volatile uint32_t *)(0x40017DAC))
#define PWM_TIMER_TCOMP_ADDR   0x40017DAC
#define PWM_TIMER_TCOMP_OFFSET 0x000000AC

__INLINE uint32_t pwm_timer_tcomp_get(void)
{
    return PWM_TIMER_TCOMP_REG;
}

// field definitions
#define TIMERS_COMP_MASK   0xFFFFFFFF
#define TIMERS_COMP_LSB    0
#define TIMERS_COMP_WIDTH  0x00000020

#define TIMERS_COMP_RST    0x0

__INLINE uint32_t pwm_timer_tcomp__timers_comp__getf(void)
{
    uint32_t localVal = PWM_TIMER_TCOMP_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

/**
 * @brief PWM_TIMER_LOADCOUNT2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  11:00            TIMER_LC2   0x0
 * </pre>
 */
#define PWM_TIMER_LOADCOUNT2_REG(i)    (* ((volatile uint32_t *)(0x40017DB0 + i*PWM_LOAD_CNT2_REG_SIZE)) )
#define PWM_TIMER_LOADCOUNT2_ADDR(i)   (0x40017DB0 + i*PWM_LOAD_CNT2_REG_SIZE)
#define PWM_TIMER_LOADCOUNT2_OFFSET 0x000000B0

__INLINE uint32_t pwm_timer_loadcount2_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    return PWM_TIMER_LOADCOUNT2_REG(reg_idx);
}

__INLINE void pwm_timer_loadcount2_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 5);
    PWM_TIMER_LOADCOUNT2_REG(reg_idx) = value;
}

// field definitions
#define TIMER_LC2_MASK   0x00000FFF
#define TIMER_LC2_LSB    0
#define TIMER_LC2_WIDTH  0x0000000C

#define TIMER_LC2_RST    0x0

__INLINE uint16_t pwm_timer_loadcount2__timer_lc2__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 5);
    uint32_t localVal = PWM_TIMER_LOADCOUNT2_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000FFF) == 0);
    return (localVal >> 0);
}

__INLINE void pwm_timer_loadcount2__timer_lc2__setf(uint32_t reg_idx, uint16_t timer_lc2)
{
    ASSERT_ERR(reg_idx <= 5);
    ASSERT_ERR(((timer_lc2 << 0) & ~0x00000FFF) == 0);
    PWM_TIMER_LOADCOUNT2_REG(reg_idx) = timer_lc2 << 0;
}


#endif // _xl_REG_PWM_TIMER_H_

