#ifndef _xl_REG_WDT_H_
#define _xl_REG_WDT_H_

#include <stdint.h>

#define xl_REG_WDT_BASE_ADDR 0x40004000

#define xl_REG_WDT_DECODING_MASK 0x0000001F

/**
 * @brief WDT_CR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  04:02              WDT_RPL   0x0
 *     01             WDT_RMOD   0
 *     00               WDT_EN   0
 * </pre>
 */
#define WDT_CR_REG    (*(volatile uint32_t *)(0x40004000))
#define WDT_CR_ADDR   0x40004000
#define WDT_CR_OFFSET 0x00000000

__INLINE uint32_t wdt_cr_get(void)
{
    return WDT_CR_REG;
}

__INLINE void wdt_cr_set(uint32_t value)
{
    WDT_CR_REG = value;
}

// field definitions
#define WDT_RPL_MASK    0x0000001C
#define WDT_RPL_LSB     2
#define WDT_RPL_WIDTH   0x00000003
#define WDT_RMOD_BIT    0x00000002
#define WDT_RMOD_POS    1
#define WDT_EN_BIT      0x00000001
#define WDT_EN_POS      0

#define WDT_RPL_RST     0x0
#define WDT_RMOD_RST    0x0
#define WDT_EN_RST      0x0

__INLINE void wdt_cr_pack(uint8_t wdt_rpl, uint8_t wdt_rmod, uint8_t wdt_en)
{
    ASSERT_ERR(((wdt_rpl << 2) & ~0x0000001C) == 0);
    ASSERT_ERR(((wdt_rmod << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((wdt_en << 0) & ~0x00000001) == 0);
    WDT_CR_REG =  (wdt_rpl << 2) | (wdt_rmod << 1) | (wdt_en << 0);
}

__INLINE void wdt_cr_unpack(uint8_t* wdt_rpl, uint8_t* wdt_rmod, uint8_t* wdt_en)
{
    uint32_t localVal = WDT_CR_REG;

    *wdt_rpl = (localVal & 0x0000001C) >> 2;
    *wdt_rmod = (localVal & 0x00000002) >> 1;
    *wdt_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t wdt_cr__wdt_rpl__getf(void)
{
    uint32_t localVal = WDT_CR_REG;
    return ((localVal & 0x0000001C) >> 2);
}

__INLINE void wdt_cr__wdt_rpl__setf(uint8_t wdt_rpl)
{
    ASSERT_ERR(((wdt_rpl << 2) & ~0x0000001C) == 0);
    WDT_CR_REG = (WDT_CR_REG & ~0x0000001C) | (wdt_rpl << 2);
}

__INLINE uint8_t wdt_cr__wdt_rmod__getf(void)
{
    uint32_t localVal = WDT_CR_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void wdt_cr__wdt_rmod__setf(uint8_t wdt_rmod)
{
    ASSERT_ERR(((wdt_rmod << 1) & ~0x00000002) == 0);
    WDT_CR_REG = (WDT_CR_REG & ~0x00000002) | (wdt_rmod << 1);
}

__INLINE uint8_t wdt_cr__wdt_en__getf(void)
{
    uint32_t localVal = WDT_CR_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void wdt_cr__wdt_en__setf(uint8_t wdt_en)
{
    ASSERT_ERR(((wdt_en << 0) & ~0x00000001) == 0);
    WDT_CR_REG = (WDT_CR_REG & ~0x00000001) | (wdt_en << 0);
}

/**
 * @brief WDT_TORR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  03:00              WDT_TOP   0x0
 * </pre>
 */
#define WDT_TORR_REG    (*(volatile uint32_t *)(0x40004004))
#define WDT_TORR_ADDR   0x40004004
#define WDT_TORR_OFFSET 0x00000004

__INLINE uint32_t wdt_torr_get(void)
{
    return WDT_TORR_REG;
}

__INLINE void wdt_torr_set(uint32_t value)
{
    WDT_TORR_REG = value;
}

// field definitions
#define WDT_TOP_MASK   0x0000000F
#define WDT_TOP_LSB    0
#define WDT_TOP_WIDTH  0x00000004

#define WDT_TOP_RST    0x0

__INLINE uint8_t wdt_torr__wdt_top__getf(void)
{
    uint32_t localVal = WDT_TORR_REG;
    ASSERT_ERR((localVal & ~0x0000000F) == 0);
    return (localVal >> 0);
}

__INLINE void wdt_torr__wdt_top__setf(uint8_t wdt_top)
{
    ASSERT_ERR(((wdt_top << 0) & ~0x0000000F) == 0);
    WDT_TORR_REG = wdt_top << 0;
}

/**
 * @brief WDT_CCVR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00             WDT_CCVR   0x0
 * </pre>
 */
#define WDT_CCVR_REG    (*(volatile uint32_t *)(0x40004008))
#define WDT_CCVR_ADDR   0x40004008
#define WDT_CCVR_OFFSET 0x00000008

__INLINE uint32_t wdt_ccvr_get(void)
{
    return WDT_CCVR_REG;
}

__INLINE void wdt_ccvr_set(uint32_t value)
{
    WDT_CCVR_REG = value;
}

// field definitions
#define WDT_CCVR_MASK   0xFFFFFFFF
#define WDT_CCVR_LSB    0
#define WDT_CCVR_WIDTH  0x00000020

#define WDT_CCVR_RST    0x0

__INLINE uint32_t wdt_ccvr__getf(void)
{
    uint32_t localVal = WDT_CCVR_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

/**
 * @brief WDT_CRR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:00              WDT_CRR   0x0
 * </pre>
 */
#define WDT_CRR_REG    (*(volatile uint32_t *)(0x4000400C))
#define WDT_CRR_ADDR   0x4000400C
#define WDT_CRR_OFFSET 0x0000000C

__INLINE void wdt_crr_set(uint32_t value)
{
    WDT_CRR_REG = value;
}

// field definitions
#define WDT_CRR_MASK   0x000000FF
#define WDT_CRR_LSB    0
#define WDT_CRR_WIDTH  0x00000008

#define WDT_CRR_RST    0x0

__INLINE void wdt_crr__setf(uint8_t wdt_crr)
{
    ASSERT_ERR(((wdt_crr << 0) & ~0x000000FF) == 0);
    WDT_CRR_REG = wdt_crr << 0;
}

/**
 * @brief WDT_STAT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00             WDT_STAT   0
 * </pre>
 */
#define WDT_STAT_REG    (*(volatile uint32_t *)(0x40004010))
#define WDT_STAT_ADDR   0x40004010
#define WDT_STAT_OFFSET 0x00000010

__INLINE uint32_t wdt_stat_get(void)
{
    return WDT_STAT_REG;
}

// field definitions
#define WDT_STAT_BIT    0x00000001
#define WDT_STAT_POS    0

#define WDT_STAT_RST    0x0

__INLINE uint8_t wdt_stat__getf(void)
{
    uint32_t localVal = WDT_STAT_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief WDT_ICR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00              WDT_ICR   0
 * </pre>
 */
#define WDT_ICR_REG    (*(volatile uint32_t *)(0x40004014))
#define WDT_ICR_ADDR   0x40004014
#define WDT_ICR_OFFSET 0x00000014

__INLINE uint32_t wdt_icr_get(void)
{
    return WDT_ICR_REG;
}

// field definitions
#define WDT_ICR_BIT    0x00000001
#define WDT_ICR_POS    0

#define WDT_ICR_RST    0x0

__INLINE uint8_t wdt_icr__getf(void)
{
    uint32_t localVal = WDT_ICR_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}


#endif // _xl_REG_WDT_H_

