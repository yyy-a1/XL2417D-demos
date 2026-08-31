#ifndef _xl_REG_TIMER_H_
#define _xl_REG_TIMER_H_

#include <stdint.h>

#define xl_REG_TIMER_BASE_ADDR 0x40003000

#define xl_REG_TIMER_DECODING_MASK 0x0000001F

/**
 * @brief TIMER_TLC register definition
 */
#define TIMER_TLC_REG(i)    (*(volatile uint32_t *)(0x40003000 + timer_offset[i]))
#define TIMER_TLC_ADDR(i)   (0x40003000 + timer_offset[i])
#define TIMER_TLC_OFFSET 0x00000000

__INLINE uint32_t timer_tlc_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    return TIMER_TLC_REG(reg_idx);
}

__INLINE void timer_tlc_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 3);
    TIMER_TLC_REG(reg_idx) = value;
}

/**
 * @brief TIMER_TCV register definition
 */
#define TIMER_TCV_REG(i)    (*(volatile uint32_t *)(0x40003004 + timer_offset[i]))
#define TIMER_TCV_ADDR(i)   (0x40003004 + timer_offset[i])
#define TIMER_TCV_OFFSET 0x00000004

__INLINE uint32_t timer_tcv_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    return TIMER_TCV_REG(reg_idx);
}

/**
 * @brief TIMER_TCR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     02                  TIM   0
 *     01                  TMS   0
 *     00                  TES   0
 * </pre>
 */
#define TIMER_TCR_REG(i)    (*(volatile uint32_t *)(0x40003008 + timer_offset[i]))
#define TIMER_TCR_ADDR(i)   (0x40003008 + timer_offset[i])
#define TIMER_TCR_OFFSET 0x00000008

__INLINE uint32_t timer_tcr_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    return TIMER_TCR_REG(reg_idx);
}

__INLINE void timer_tcr_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 3);
    TIMER_TCR_REG(reg_idx) = value;
}

// field definitions
#define TIM_BIT    0x00000004
#define TIM_POS    2
#define TMS_BIT    0x00000002
#define TMS_POS    1
#define TES_BIT    0x00000001
#define TES_POS    0

#define TIM_RST    0x0
#define TMS_RST    0x0
#define TES_RST    0x0

__INLINE void timer_tcr_pack(uint32_t reg_idx, uint8_t tim, uint8_t tms, uint8_t tes)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((tim << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((tms << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((tes << 0) & ~0x00000001) == 0);
    TIMER_TCR_REG(reg_idx) =  (tim << 2) | (tms << 1) | (tes << 0);
}

__INLINE void timer_tcr_unpack(uint32_t reg_idx, uint8_t* tim, uint8_t* tms, uint8_t* tes)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = TIMER_TCR_REG(reg_idx);

    *tim = (localVal & 0x00000004) >> 2;
    *tms = (localVal & 0x00000002) >> 1;
    *tes = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t timer_tcr__tim__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = TIMER_TCR_REG(reg_idx);
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void timer_tcr__tim__setf(uint32_t reg_idx, uint8_t tim)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((tim << 2) & ~0x00000004) == 0);
    TIMER_TCR_REG(reg_idx) = (TIMER_TCR_REG(reg_idx) & ~0x00000004) | (tim << 2);
}

__INLINE uint8_t timer_tcr__tms__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = TIMER_TCR_REG(reg_idx);
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void timer_tcr__tms__setf(uint32_t reg_idx, uint8_t tms)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((tms << 1) & ~0x00000002) == 0);
    TIMER_TCR_REG(reg_idx) = (TIMER_TCR_REG(reg_idx) & ~0x00000002) | (tms << 1);
}

__INLINE uint8_t timer_tcr__tes__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = TIMER_TCR_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void timer_tcr__tes__setf(uint32_t reg_idx, uint8_t tes)
{
    ASSERT_ERR(reg_idx <= 3);
    ASSERT_ERR(((tes << 0) & ~0x00000001) == 0);
    TIMER_TCR_REG(reg_idx) = (TIMER_TCR_REG(reg_idx) & ~0x00000001) | (tes << 0);
}

/**
 * @brief TIMER_TIC register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00                 INTR   0
 * </pre>
 */
#define TIMER_TIC_REG(i)    (*(volatile uint32_t *)(0x4000300C + timer_offset[i]))
#define TIMER_TIC_ADDR(i)   (0x4000300C + timer_offset[i])
#define TIMER_TIC_OFFSET 0x0000000C

__INLINE uint32_t timer_tic_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    return TIMER_TIC_REG(reg_idx);
}

// field definitions
#define INTR_BIT    0x00000001
#define INTR_POS    0

#define INTR_RST    0x0

__INLINE uint8_t timer_tic__intr__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = TIMER_TIC_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief TIMER_TIS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00                 STAT   0
 * </pre>
 */
#define TIMER_TIS_REG(i)    (*(volatile uint32_t *)(0x40003010 + timer_offset[i]))
#define TIMER_TIS_ADDR(i)   (0x40003010 + timer_offset[i])
#define TIMER_TIS_OFFSET 0x00000010

__INLINE uint32_t timer_tis_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    return TIMER_TIS_REG(reg_idx);
}

// field definitions
#define STAT_BIT    0x00000001
#define STAT_POS    0

#define STAT_RST    0x0

__INLINE uint8_t timer_tis__stat__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 3);
    uint32_t localVal = TIMER_TIS_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}


#endif // _xl_REG_TIMER_H_

