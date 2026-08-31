#ifndef _xl_REG_AOTIMER_H_
#define _xl_REG_AOTIMER_H_

#include <stdint.h>
#include "XL24xx.h"

#define xl_REG_AOTIMER_BASE_ADDR 0x40002800

#define xl_REG_AOTIMER_DECODING_MASK 0x0000001F

/**
 * @brief AOTIMER_TLC register definition
 */
#define AOTIMER_TLC_REG(i)    (*(volatile uint32_t *)(0x40002800 + aotimer_offset[i]))
#define AOTIMER_TLC_ADDR(i)   (0x40002800 + aotimer_offset[i])
#define AOTIMER_TLC_OFFSET 0x00000000

__INLINE uint32_t aotimer_tlc_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    return AOTIMER_TLC_REG(reg_idx);
}

__INLINE void aotimer_tlc_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 1);
    AOTIMER_TLC_REG(reg_idx) = value;
}

/**
 * @brief AOTIMER_TCV register definition
 */
#define AOTIMER_TCV_REG(i)    (*(volatile uint32_t *)(0x40002804 + aotimer_offset[i]))
#define AOTIMER_TCV_ADDR(i)   (0x40002804 + aotimer_offset[i])
#define AOTIMER_TCV_OFFSET 0x00000004

__INLINE uint32_t aotimer_tcv_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    return AOTIMER_TCV_REG(reg_idx);
}

/**
 * @brief AOTIMER_TCR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     02                  TIM   0
 *     01                  TMS   0
 *     00                  TES   0
 * </pre>
 */
#define AOTIMER_TCR_REG(i)    (*(volatile uint32_t *)(0x40002808 + aotimer_offset[i]))
#define AOTIMER_TCR_ADDR(i)   (0x40002808 + aotimer_offset[i])
#define AOTIMER_TCR_OFFSET 0x00000008

__INLINE uint32_t aotimer_tcr_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    return AOTIMER_TCR_REG(reg_idx);
}

__INLINE void aotimer_tcr_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 1);
    AOTIMER_TCR_REG(reg_idx) = value;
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

__INLINE void aotimer_tcr_pack(uint32_t reg_idx, uint8_t tim, uint8_t tms, uint8_t tes)
{
    ASSERT_ERR(reg_idx <= 1);
    ASSERT_ERR(((tim << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((tms << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((tes << 0) & ~0x00000001) == 0);
    AOTIMER_TCR_REG(reg_idx) =  (tim << 2) | (tms << 1) | (tes << 0);
}

__INLINE void aotimer_tcr_unpack(uint32_t reg_idx, uint8_t* tim, uint8_t* tms, uint8_t* tes)
{
    ASSERT_ERR(reg_idx <= 1);
    uint32_t localVal = AOTIMER_TCR_REG(reg_idx);

    *tim = (localVal & 0x00000004) >> 2;
    *tms = (localVal & 0x00000002) >> 1;
    *tes = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t aotimer_tcr__tim__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    uint32_t localVal = AOTIMER_TCR_REG(reg_idx);
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void aotimer_tcr__tim__setf(uint32_t reg_idx, uint8_t tim)
{
    ASSERT_ERR(reg_idx <= 1);
    ASSERT_ERR(((tim << 2) & ~0x00000004) == 0);
    AOTIMER_TCR_REG(reg_idx) = (AOTIMER_TCR_REG(reg_idx) & ~0x00000004) | (tim << 2);
}

__INLINE uint8_t aotimer_tcr__tms__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    uint32_t localVal = AOTIMER_TCR_REG(reg_idx);
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void aotimer_tcr__tms__setf(uint32_t reg_idx, uint8_t tms)
{
    ASSERT_ERR(reg_idx <= 1);
    ASSERT_ERR(((tms << 1) & ~0x00000002) == 0);
    AOTIMER_TCR_REG(reg_idx) = (AOTIMER_TCR_REG(reg_idx) & ~0x00000002) | (tms << 1);
}

__INLINE uint8_t aotimer_tcr__tes__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    uint32_t localVal = AOTIMER_TCR_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void aotimer_tcr__tes__setf(uint32_t reg_idx, uint8_t tes)
{
    ASSERT_ERR(reg_idx <= 1);
    ASSERT_ERR(((tes << 0) & ~0x00000001) == 0);
    AOTIMER_TCR_REG(reg_idx) = (AOTIMER_TCR_REG(reg_idx) & ~0x00000001) | (tes << 0);
}

/**
 * @brief AOTIMER_TIC register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00                  TIC   0
 * </pre>
 */
#define AOTIMER_TIC_REG(i)    (*(volatile uint32_t *)(0x4000280C + aotimer_offset[i]))
#define AOTIMER_TIC_ADDR(i)   (0x4000280C + aotimer_offset[i])
#define AOTIMER_TIC_OFFSET 0x0000000C

__INLINE uint32_t aotimer_tic_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    return AOTIMER_TIC_REG(reg_idx);
}

// field definitions
#define TIC_BIT    0x00000001
#define TIC_POS    0

#define TIC_RST    0x0

__INLINE uint8_t aotimer_tic__tic__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    uint32_t localVal = AOTIMER_TIC_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief AOTIMER_TIS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00                  TIS   0
 * </pre>
 */
#define AOTIMER_TIS_REG(i)    (*(volatile uint32_t *)(0x40002810 + aotimer_offset[i]))
#define AOTIMER_TIS_ADDR(i)   (0x40002810 + aotimer_offset[i])
#define AOTIMER_TIS_OFFSET 0x00000010

__INLINE uint32_t aotimer_tis_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    return AOTIMER_TIS_REG(reg_idx);
}

// field definitions
#define TIS_BIT    0x00000001
#define TIS_POS    0

#define TIS_RST    0x0

__INLINE uint8_t aotimer_tis__tis__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    uint32_t localVal = AOTIMER_TIS_REG(reg_idx);
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}


#endif // _xl_REG_AOTIMER_H_

