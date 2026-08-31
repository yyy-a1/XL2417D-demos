#ifndef _xl_REG_RTC_H_
#define _xl_REG_RTC_H_

#include <stdint.h>
#include <core_cm0.h>

#define xl_REG_RTC_BASE_ADDR 0x40002000

#define xl_REG_RTC_DECODING_MASK 0x000000FF

/**
 * @brief RTC_CCVR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:17         RTC_CCVR_DAY   0x0
 *  16:12        RTC_CCVR_HOUR   0x0
 *  11:06         RTC_CCVR_MIN   0x0
 *  05:00         RTC_CCVR_SEC   0x0
 * </pre>
 */
#define RTC_CCVR_REG    (*(volatile uint32_t *)(0x40002000))
#define RTC_CCVR_ADDR   0x40002000
#define RTC_CCVR_OFFSET 0x00000000

__INLINE uint32_t rtc_ccvr_get(void)
{
    return RTC_CCVR_REG;
}

// field definitions
#define RTC_CCVR_DAY_MASK    0xFFFE0000
#define RTC_CCVR_DAY_LSB     17
#define RTC_CCVR_DAY_WIDTH   0x0000000F
#define RTC_CCVR_HOUR_MASK   0x0001F000
#define RTC_CCVR_HOUR_LSB    12
#define RTC_CCVR_HOUR_WIDTH  0x00000005
#define RTC_CCVR_MIN_MASK    0x00000FC0
#define RTC_CCVR_MIN_LSB     6
#define RTC_CCVR_MIN_WIDTH   0x00000006
#define RTC_CCVR_SEC_MASK    0x0000003F
#define RTC_CCVR_SEC_LSB     0
#define RTC_CCVR_SEC_WIDTH   0x00000006

#define RTC_CCVR_DAY_RST     0x0
#define RTC_CCVR_HOUR_RST    0x0
#define RTC_CCVR_MIN_RST     0x0
#define RTC_CCVR_SEC_RST     0x0

__INLINE void rtc_ccvr_unpack(uint16_t* rtc_ccvr_day, uint8_t* rtc_ccvr_hour, uint8_t* rtc_ccvr_min, uint8_t* rtc_ccvr_sec)
{
    uint32_t localVal = RTC_CCVR_REG;

    *rtc_ccvr_day = (localVal & 0xFFFE0000) >> 17;
    *rtc_ccvr_hour = (localVal & 0x0001F000) >> 12;
    *rtc_ccvr_min = (localVal & 0x00000FC0) >> 6;
    *rtc_ccvr_sec = (localVal & 0x0000003F) >> 0;
}

__INLINE uint16_t rtc_ccvr__rtc_ccvr_day__getf(void)
{
    uint32_t localVal = RTC_CCVR_REG;
    return ((localVal & 0xFFFE0000) >> 17);
}

__INLINE uint8_t rtc_ccvr__rtc_ccvr_hour__getf(void)
{
    uint32_t localVal = RTC_CCVR_REG;
    return ((localVal & 0x0001F000) >> 12);
}

__INLINE uint8_t rtc_ccvr__rtc_ccvr_min__getf(void)
{
    uint32_t localVal = RTC_CCVR_REG;
    return ((localVal & 0x00000FC0) >> 6);
}

__INLINE uint8_t rtc_ccvr__rtc_ccvr_sec__getf(void)
{
    uint32_t localVal = RTC_CCVR_REG;
    return ((localVal & 0x0000003F) >> 0);
}

/**
 * @brief RTC_CLR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:17          RTC_CLR_DAY   0x0
 *  16:12         RTC_CLR_HOUR   0x0
 *  11:06          RTC_CLR_MIN   0x0
 *  05:00          RTC_CLR_SEC   0x0
 * </pre>
 */
#define RTC_CLR_REG    (*(volatile uint32_t *)(0x40002004))
#define RTC_CLR_ADDR   0x40002004
#define RTC_CLR_OFFSET 0x00000004

__INLINE uint32_t rtc_clr_get(void)
{
    return RTC_CLR_REG;
}

__INLINE void rtc_clr_set(uint32_t value)
{
    RTC_CLR_REG = value;
}

// field definitions
#define RTC_CLR_DAY_MASK    0xFFFE0000
#define RTC_CLR_DAY_LSB     17
#define RTC_CLR_DAY_WIDTH   0x0000000F
#define RTC_CLR_HOUR_MASK   0x0001F000
#define RTC_CLR_HOUR_LSB    12
#define RTC_CLR_HOUR_WIDTH  0x00000005
#define RTC_CLR_MIN_MASK    0x00000FC0
#define RTC_CLR_MIN_LSB     6
#define RTC_CLR_MIN_WIDTH   0x00000006
#define RTC_CLR_SEC_MASK    0x0000003F
#define RTC_CLR_SEC_LSB     0
#define RTC_CLR_SEC_WIDTH   0x00000006

#define RTC_CLR_DAY_RST     0x0
#define RTC_CLR_HOUR_RST    0x0
#define RTC_CLR_MIN_RST     0x0
#define RTC_CLR_SEC_RST     0x0

__INLINE void rtc_clr_pack(uint16_t rtc_clr_day, uint8_t rtc_clr_hour, uint8_t rtc_clr_min, uint8_t rtc_clr_sec)
{
    ASSERT_ERR(((rtc_clr_day << 17) & ~0xFFFE0000) == 0);
    ASSERT_ERR(((rtc_clr_hour << 12) & ~0x0001F000) == 0);
    ASSERT_ERR(((rtc_clr_min << 6) & ~0x00000FC0) == 0);
    ASSERT_ERR(((rtc_clr_sec << 0) & ~0x0000003F) == 0);
    RTC_CLR_REG =  (rtc_clr_day << 17) | (rtc_clr_hour << 12) | (rtc_clr_min << 6) | (rtc_clr_sec << 0);
}

__INLINE void rtc_clr_unpack(uint16_t* rtc_clr_day, uint8_t* rtc_clr_hour, uint8_t* rtc_clr_min, uint8_t* rtc_clr_sec)
{
    uint32_t localVal = RTC_CLR_REG;

    *rtc_clr_day = (localVal & 0xFFFE0000) >> 17;
    *rtc_clr_hour = (localVal & 0x0001F000) >> 12;
    *rtc_clr_min = (localVal & 0x00000FC0) >> 6;
    *rtc_clr_sec = (localVal & 0x0000003F) >> 0;
}

__INLINE uint16_t rtc_clr__rtc_clr_day__getf(void)
{
    uint32_t localVal = RTC_CLR_REG;
    return ((localVal & 0xFFFE0000) >> 17);
}

__INLINE void rtc_clr__rtc_clr_day__setf(uint16_t rtc_clr_day)
{
    ASSERT_ERR(((rtc_clr_day << 17) & ~0xFFFE0000) == 0);
    RTC_CLR_REG = (RTC_CLR_REG & ~0xFFFE0000) | (rtc_clr_day << 17);
}

__INLINE uint8_t rtc_clr__rtc_clr_hour__getf(void)
{
    uint32_t localVal = RTC_CLR_REG;
    return ((localVal & 0x0001F000) >> 12);
}

__INLINE void rtc_clr__rtc_clr_hour__setf(uint8_t rtc_clr_hour)
{
    ASSERT_ERR(((rtc_clr_hour << 12) & ~0x0001F000) == 0);
    RTC_CLR_REG = (RTC_CLR_REG & ~0x0001F000) | (rtc_clr_hour << 12);
}

__INLINE uint8_t rtc_clr__rtc_clr_min__getf(void)
{
    uint32_t localVal = RTC_CLR_REG;
    return ((localVal & 0x00000FC0) >> 6);
}

__INLINE void rtc_clr__rtc_clr_min__setf(uint8_t rtc_clr_min)
{
    ASSERT_ERR(((rtc_clr_min << 6) & ~0x00000FC0) == 0);
    RTC_CLR_REG = (RTC_CLR_REG & ~0x00000FC0) | (rtc_clr_min << 6);
}

__INLINE uint8_t rtc_clr__rtc_clr_sec__getf(void)
{
    uint32_t localVal = RTC_CLR_REG;
    return ((localVal & 0x0000003F) >> 0);
}

__INLINE void rtc_clr__rtc_clr_sec__setf(uint8_t rtc_clr_sec)
{
    ASSERT_ERR(((rtc_clr_sec << 0) & ~0x0000003F) == 0);
    RTC_CLR_REG = (RTC_CLR_REG & ~0x0000003F) | (rtc_clr_sec << 0);
}

/**
 * @brief RTC_CMR_ONE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  23:17   RTC_CMR_WEEK_MATCH1   0x0
 *  16:12   RTC_CMR_HOUR_MATCH1   0x0
 *  11:06   RTC_CMR_MINUTE_MATCH1   0x0
 *  05:00   RTC_CMR_SECOND_MATCH1   0x0
 * </pre>
 */
#define RTC_CMR_ONE_REG    (*(volatile uint32_t *)(0x40002008))
#define RTC_CMR_ONE_ADDR   0x40002008
#define RTC_CMR_ONE_OFFSET 0x00000008

__INLINE uint32_t rtc_cmr_one_get(void)
{
    return RTC_CMR_ONE_REG;
}

__INLINE void rtc_cmr_one_set(uint32_t value)
{
    RTC_CMR_ONE_REG = value;
}

// field definitions
#define RTC_CMR_WEEK_MATCH1_MASK     0x00FE0000
#define RTC_CMR_WEEK_MATCH1_LSB      17
#define RTC_CMR_WEEK_MATCH1_WIDTH    0x00000007
#define RTC_CMR_HOUR_MATCH1_MASK     0x0001F000
#define RTC_CMR_HOUR_MATCH1_LSB      12
#define RTC_CMR_HOUR_MATCH1_WIDTH    0x00000005
#define RTC_CMR_MINUTE_MATCH1_MASK   0x00000FC0
#define RTC_CMR_MINUTE_MATCH1_LSB    6
#define RTC_CMR_MINUTE_MATCH1_WIDTH  0x00000006
#define RTC_CMR_SECOND_MATCH1_MASK   0x0000003F
#define RTC_CMR_SECOND_MATCH1_LSB    0
#define RTC_CMR_SECOND_MATCH1_WIDTH  0x00000006

#define RTC_CMR_WEEK_MATCH1_RST      0x0
#define RTC_CMR_HOUR_MATCH1_RST      0x0
#define RTC_CMR_MINUTE_MATCH1_RST    0x0
#define RTC_CMR_SECOND_MATCH1_RST    0x0

__INLINE void rtc_cmr_one_pack(uint8_t rtc_cmr_week_match1, uint8_t rtc_cmr_hour_match1, uint8_t rtc_cmr_minute_match1, uint8_t rtc_cmr_second_match1)
{
    ASSERT_ERR(((rtc_cmr_week_match1 << 17) & ~0x00FE0000) == 0);
    ASSERT_ERR(((rtc_cmr_hour_match1 << 12) & ~0x0001F000) == 0);
    ASSERT_ERR(((rtc_cmr_minute_match1 << 6) & ~0x00000FC0) == 0);
    ASSERT_ERR(((rtc_cmr_second_match1 << 0) & ~0x0000003F) == 0);
    RTC_CMR_ONE_REG =  (rtc_cmr_week_match1 << 17) | (rtc_cmr_hour_match1 << 12) | (rtc_cmr_minute_match1 << 6) | (rtc_cmr_second_match1 << 0);
}

__INLINE void rtc_cmr_one_unpack(uint8_t* rtc_cmr_week_match1, uint8_t* rtc_cmr_hour_match1, uint8_t* rtc_cmr_minute_match1, uint8_t* rtc_cmr_second_match1)
{
    uint32_t localVal = RTC_CMR_ONE_REG;

    *rtc_cmr_week_match1 = (localVal & 0x00FE0000) >> 17;
    *rtc_cmr_hour_match1 = (localVal & 0x0001F000) >> 12;
    *rtc_cmr_minute_match1 = (localVal & 0x00000FC0) >> 6;
    *rtc_cmr_second_match1 = (localVal & 0x0000003F) >> 0;
}

__INLINE uint8_t rtc_cmr_one__rtc_cmr_week_match1__getf(void)
{
    uint32_t localVal = RTC_CMR_ONE_REG;
    return ((localVal & 0x00FE0000) >> 17);
}

__INLINE void rtc_cmr_one__rtc_cmr_week_match1__setf(uint8_t rtc_cmr_week_match1)
{
    ASSERT_ERR(((rtc_cmr_week_match1 << 17) & ~0x00FE0000) == 0);
    RTC_CMR_ONE_REG = (RTC_CMR_ONE_REG & ~0x00FE0000) | (rtc_cmr_week_match1 << 17);
}

__INLINE uint8_t rtc_cmr_one__rtc_cmr_hour_match1__getf(void)
{
    uint32_t localVal = RTC_CMR_ONE_REG;
    return ((localVal & 0x0001F000) >> 12);
}

__INLINE void rtc_cmr_one__rtc_cmr_hour_match1__setf(uint8_t rtc_cmr_hour_match1)
{
    ASSERT_ERR(((rtc_cmr_hour_match1 << 12) & ~0x0001F000) == 0);
    RTC_CMR_ONE_REG = (RTC_CMR_ONE_REG & ~0x0001F000) | (rtc_cmr_hour_match1 << 12);
}

__INLINE uint8_t rtc_cmr_one__rtc_cmr_minute_match1__getf(void)
{
    uint32_t localVal = RTC_CMR_ONE_REG;
    return ((localVal & 0x00000FC0) >> 6);
}

__INLINE void rtc_cmr_one__rtc_cmr_minute_match1__setf(uint8_t rtc_cmr_minute_match1)
{
    ASSERT_ERR(((rtc_cmr_minute_match1 << 6) & ~0x00000FC0) == 0);
    RTC_CMR_ONE_REG = (RTC_CMR_ONE_REG & ~0x00000FC0) | (rtc_cmr_minute_match1 << 6);
}

__INLINE uint8_t rtc_cmr_one__rtc_cmr_second_match1__getf(void)
{
    uint32_t localVal = RTC_CMR_ONE_REG;
    return ((localVal & 0x0000003F) >> 0);
}

__INLINE void rtc_cmr_one__rtc_cmr_second_match1__setf(uint8_t rtc_cmr_second_match1)
{
    ASSERT_ERR(((rtc_cmr_second_match1 << 0) & ~0x0000003F) == 0);
    RTC_CMR_ONE_REG = (RTC_CMR_ONE_REG & ~0x0000003F) | (rtc_cmr_second_match1 << 0);
}

/**
 * @brief RTC_CMR_TWO register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  23:17   RTC_CMR_WEEK_MATCH2   0x0
 *  16:12   RTC_CMR_HOUR_MATCH2   0x0
 *  11:06   RTC_CMR_MINUTE_MATCH2   0x0
 *  05:00   RTC_CMR_SECOND_MATCH2   0x0
 * </pre>
 */
#define RTC_CMR_TWO_REG    (*(volatile uint32_t *)(0x4000200C))
#define RTC_CMR_TWO_ADDR   0x4000200C
#define RTC_CMR_TWO_OFFSET 0x0000000C

__INLINE uint32_t rtc_cmr_two_get(void)
{
    return RTC_CMR_TWO_REG;
}

__INLINE void rtc_cmr_two_set(uint32_t value)
{
    RTC_CMR_TWO_REG = value;
}

// field definitions
#define RTC_CMR_WEEK_MATCH2_MASK     0x00FE0000
#define RTC_CMR_WEEK_MATCH2_LSB      17
#define RTC_CMR_WEEK_MATCH2_WIDTH    0x00000007
#define RTC_CMR_HOUR_MATCH2_MASK     0x0001F000
#define RTC_CMR_HOUR_MATCH2_LSB      12
#define RTC_CMR_HOUR_MATCH2_WIDTH    0x00000005
#define RTC_CMR_MINUTE_MATCH2_MASK   0x00000FC0
#define RTC_CMR_MINUTE_MATCH2_LSB    6
#define RTC_CMR_MINUTE_MATCH2_WIDTH  0x00000006
#define RTC_CMR_SECOND_MATCH2_MASK   0x0000003F
#define RTC_CMR_SECOND_MATCH2_LSB    0
#define RTC_CMR_SECOND_MATCH2_WIDTH  0x00000006

#define RTC_CMR_WEEK_MATCH2_RST      0x0
#define RTC_CMR_HOUR_MATCH2_RST      0x0
#define RTC_CMR_MINUTE_MATCH2_RST    0x0
#define RTC_CMR_SECOND_MATCH2_RST    0x0

__INLINE void rtc_cmr_two_pack(uint8_t rtc_cmr_week_match2, uint8_t rtc_cmr_hour_match2, uint8_t rtc_cmr_minute_match2, uint8_t rtc_cmr_second_match2)
{
    ASSERT_ERR(((rtc_cmr_week_match2 << 17) & ~0x00FE0000) == 0);
    ASSERT_ERR(((rtc_cmr_hour_match2 << 12) & ~0x0001F000) == 0);
    ASSERT_ERR(((rtc_cmr_minute_match2 << 6) & ~0x00000FC0) == 0);
    ASSERT_ERR(((rtc_cmr_second_match2 << 0) & ~0x0000003F) == 0);
    RTC_CMR_TWO_REG =  (rtc_cmr_week_match2 << 17) | (rtc_cmr_hour_match2 << 12) | (rtc_cmr_minute_match2 << 6) | (rtc_cmr_second_match2 << 0);
}

__INLINE void rtc_cmr_two_unpack(uint8_t* rtc_cmr_week_match2, uint8_t* rtc_cmr_hour_match2, uint8_t* rtc_cmr_minute_match2, uint8_t* rtc_cmr_second_match2)
{
    uint32_t localVal = RTC_CMR_TWO_REG;

    *rtc_cmr_week_match2 = (localVal & 0x00FE0000) >> 17;
    *rtc_cmr_hour_match2 = (localVal & 0x0001F000) >> 12;
    *rtc_cmr_minute_match2 = (localVal & 0x00000FC0) >> 6;
    *rtc_cmr_second_match2 = (localVal & 0x0000003F) >> 0;
}

__INLINE uint8_t rtc_cmr_two__rtc_cmr_week_match2__getf(void)
{
    uint32_t localVal = RTC_CMR_TWO_REG;
    return ((localVal & 0x00FE0000) >> 17);
}

__INLINE void rtc_cmr_two__rtc_cmr_week_match2__setf(uint8_t rtc_cmr_week_match2)
{
    ASSERT_ERR(((rtc_cmr_week_match2 << 17) & ~0x00FE0000) == 0);
    RTC_CMR_TWO_REG = (RTC_CMR_TWO_REG & ~0x00FE0000) | (rtc_cmr_week_match2 << 17);
}

__INLINE uint8_t rtc_cmr_two__rtc_cmr_hour_match2__getf(void)
{
    uint32_t localVal = RTC_CMR_TWO_REG;
    return ((localVal & 0x0001F000) >> 12);
}

__INLINE void rtc_cmr_two__rtc_cmr_hour_match2__setf(uint8_t rtc_cmr_hour_match2)
{
    ASSERT_ERR(((rtc_cmr_hour_match2 << 12) & ~0x0001F000) == 0);
    RTC_CMR_TWO_REG = (RTC_CMR_TWO_REG & ~0x0001F000) | (rtc_cmr_hour_match2 << 12);
}

__INLINE uint8_t rtc_cmr_two__rtc_cmr_minute_match2__getf(void)
{
    uint32_t localVal = RTC_CMR_TWO_REG;
    return ((localVal & 0x00000FC0) >> 6);
}

__INLINE void rtc_cmr_two__rtc_cmr_minute_match2__setf(uint8_t rtc_cmr_minute_match2)
{
    ASSERT_ERR(((rtc_cmr_minute_match2 << 6) & ~0x00000FC0) == 0);
    RTC_CMR_TWO_REG = (RTC_CMR_TWO_REG & ~0x00000FC0) | (rtc_cmr_minute_match2 << 6);
}

__INLINE uint8_t rtc_cmr_two__rtc_cmr_second_match2__getf(void)
{
    uint32_t localVal = RTC_CMR_TWO_REG;
    return ((localVal & 0x0000003F) >> 0);
}

__INLINE void rtc_cmr_two__rtc_cmr_second_match2__setf(uint8_t rtc_cmr_second_match2)
{
    ASSERT_ERR(((rtc_cmr_second_match2 << 0) & ~0x0000003F) == 0);
    RTC_CMR_TWO_REG = (RTC_CMR_TWO_REG & ~0x0000003F) | (rtc_cmr_second_match2 << 0);
}

/**
 * @brief RTC_CMR_THREE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  23:17   RTC_CMR_WEEK_MATCH3   0x0
 *  16:12   RTC_CMR_HOUR_MATCH3   0x0
 *  11:06   RTC_CMR_MINUTE_MATCH3   0x0
 *  05:00   RTC_CMR_SECOND_MATCH3   0x0
 * </pre>
 */
#define RTC_CMR_THREE_REG    (*(volatile uint32_t *)(0x40002010))
#define RTC_CMR_THREE_ADDR   0x40002010
#define RTC_CMR_THREE_OFFSET 0x00000010

__INLINE uint32_t rtc_cmr_three_get(void)
{
    return RTC_CMR_THREE_REG;
}

__INLINE void rtc_cmr_three_set(uint32_t value)
{
    RTC_CMR_THREE_REG = value;
}

// field definitions
#define RTC_CMR_WEEK_MATCH3_MASK     0x00FE0000
#define RTC_CMR_WEEK_MATCH3_LSB      17
#define RTC_CMR_WEEK_MATCH3_WIDTH    0x00000007
#define RTC_CMR_HOUR_MATCH3_MASK     0x0001F000
#define RTC_CMR_HOUR_MATCH3_LSB      12
#define RTC_CMR_HOUR_MATCH3_WIDTH    0x00000005
#define RTC_CMR_MINUTE_MATCH3_MASK   0x00000FC0
#define RTC_CMR_MINUTE_MATCH3_LSB    6
#define RTC_CMR_MINUTE_MATCH3_WIDTH  0x00000006
#define RTC_CMR_SECOND_MATCH3_MASK   0x0000003F
#define RTC_CMR_SECOND_MATCH3_LSB    0
#define RTC_CMR_SECOND_MATCH3_WIDTH  0x00000006

#define RTC_CMR_WEEK_MATCH3_RST      0x0
#define RTC_CMR_HOUR_MATCH3_RST      0x0
#define RTC_CMR_MINUTE_MATCH3_RST    0x0
#define RTC_CMR_SECOND_MATCH3_RST    0x0

__INLINE void rtc_cmr_three_pack(uint8_t rtc_cmr_week_match3, uint8_t rtc_cmr_hour_match3, uint8_t rtc_cmr_minute_match3, uint8_t rtc_cmr_second_match3)
{
    ASSERT_ERR(((rtc_cmr_week_match3 << 17) & ~0x00FE0000) == 0);
    ASSERT_ERR(((rtc_cmr_hour_match3 << 12) & ~0x0001F000) == 0);
    ASSERT_ERR(((rtc_cmr_minute_match3 << 6) & ~0x00000FC0) == 0);
    ASSERT_ERR(((rtc_cmr_second_match3 << 0) & ~0x0000003F) == 0);
    RTC_CMR_THREE_REG =  (rtc_cmr_week_match3 << 17) | (rtc_cmr_hour_match3 << 12) | (rtc_cmr_minute_match3 << 6) | (rtc_cmr_second_match3 << 0);
}

__INLINE void rtc_cmr_three_unpack(uint8_t* rtc_cmr_week_match3, uint8_t* rtc_cmr_hour_match3, uint8_t* rtc_cmr_minute_match3, uint8_t* rtc_cmr_second_match3)
{
    uint32_t localVal = RTC_CMR_THREE_REG;

    *rtc_cmr_week_match3 = (localVal & 0x00FE0000) >> 17;
    *rtc_cmr_hour_match3 = (localVal & 0x0001F000) >> 12;
    *rtc_cmr_minute_match3 = (localVal & 0x00000FC0) >> 6;
    *rtc_cmr_second_match3 = (localVal & 0x0000003F) >> 0;
}

__INLINE uint8_t rtc_cmr_three__rtc_cmr_week_match3__getf(void)
{
    uint32_t localVal = RTC_CMR_THREE_REG;
    return ((localVal & 0x00FE0000) >> 17);
}

__INLINE void rtc_cmr_three__rtc_cmr_week_match3__setf(uint8_t rtc_cmr_week_match3)
{
    ASSERT_ERR(((rtc_cmr_week_match3 << 17) & ~0x00FE0000) == 0);
    RTC_CMR_THREE_REG = (RTC_CMR_THREE_REG & ~0x00FE0000) | (rtc_cmr_week_match3 << 17);
}

__INLINE uint8_t rtc_cmr_three__rtc_cmr_hour_match3__getf(void)
{
    uint32_t localVal = RTC_CMR_THREE_REG;
    return ((localVal & 0x0001F000) >> 12);
}

__INLINE void rtc_cmr_three__rtc_cmr_hour_match3__setf(uint8_t rtc_cmr_hour_match3)
{
    ASSERT_ERR(((rtc_cmr_hour_match3 << 12) & ~0x0001F000) == 0);
    RTC_CMR_THREE_REG = (RTC_CMR_THREE_REG & ~0x0001F000) | (rtc_cmr_hour_match3 << 12);
}

__INLINE uint8_t rtc_cmr_three__rtc_cmr_minute_match3__getf(void)
{
    uint32_t localVal = RTC_CMR_THREE_REG;
    return ((localVal & 0x00000FC0) >> 6);
}

__INLINE void rtc_cmr_three__rtc_cmr_minute_match3__setf(uint8_t rtc_cmr_minute_match3)
{
    ASSERT_ERR(((rtc_cmr_minute_match3 << 6) & ~0x00000FC0) == 0);
    RTC_CMR_THREE_REG = (RTC_CMR_THREE_REG & ~0x00000FC0) | (rtc_cmr_minute_match3 << 6);
}

__INLINE uint8_t rtc_cmr_three__rtc_cmr_second_match3__getf(void)
{
    uint32_t localVal = RTC_CMR_THREE_REG;
    return ((localVal & 0x0000003F) >> 0);
}

__INLINE void rtc_cmr_three__rtc_cmr_second_match3__setf(uint8_t rtc_cmr_second_match3)
{
    ASSERT_ERR(((rtc_cmr_second_match3 << 0) & ~0x0000003F) == 0);
    RTC_CMR_THREE_REG = (RTC_CMR_THREE_REG & ~0x0000003F) | (rtc_cmr_second_match3 << 0);
}

/**
 * @brief RTC_ICR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     08             RTC_CntE   0
 *     07             RTC_MASK   0
 *     06              RTC_T3E   0
 *     05              RTC_T1E   0
 *     04              RTC_T2E   0
 *     03              RTC_SeE   0
 *     02              RTC_MiE   0
 *     01              RTC_HoE   0
 *     00              RTC_DaE   0
 * </pre>
 */
#define RTC_ICR_REG    (*(volatile uint32_t *)(0x40002014))
#define RTC_ICR_ADDR   0x40002014
#define RTC_ICR_OFFSET 0x00000014

__INLINE uint32_t rtc_icr_get(void)
{
    return RTC_ICR_REG;
}

__INLINE void rtc_icr_set(uint32_t value)
{
    RTC_ICR_REG = value;
}

// field definitions
#define RTC__CNT_E_BIT    0x00000100
#define RTC__CNT_E_POS    8
#define RTC_MASK_BIT      0x00000080
#define RTC_MASK_POS      7
#define RTC_T3E_BIT       0x00000040
#define RTC_T3E_POS       6
#define RTC_T1E_BIT       0x00000020
#define RTC_T1E_POS       5
#define RTC_T2E_BIT       0x00000010
#define RTC_T2E_POS       4
#define RTC__SE_E_BIT     0x00000008
#define RTC__SE_E_POS     3
#define RTC__MI_E_BIT     0x00000004
#define RTC__MI_E_POS     2
#define RTC__HO_E_BIT     0x00000002
#define RTC__HO_E_POS     1
#define RTC__DA_E_BIT     0x00000001
#define RTC__DA_E_POS     0

#define RTC__CNT_E_RST    0x0
#define RTC_MASK_RST      0x0
#define RTC_T3E_RST       0x0
#define RTC_T1E_RST       0x0
#define RTC_T2E_RST       0x0
#define RTC__SE_E_RST     0x0
#define RTC__MI_E_RST     0x0
#define RTC__HO_E_RST     0x0
#define RTC__DA_E_RST     0x0

__INLINE void rtc_icr_pack(uint8_t rtc_cnte, uint8_t rtc_mask, uint8_t rtc_t3e, uint8_t rtc_t1e, uint8_t rtc_t2e, uint8_t rtc_see, uint8_t rtc_mie, uint8_t rtc_hoe, uint8_t rtc_dae)
{
    ASSERT_ERR(((rtc_cnte << 8) & ~0x00000100) == 0);
    ASSERT_ERR(((rtc_mask << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((rtc_t3e << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((rtc_t1e << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((rtc_t2e << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((rtc_see << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((rtc_mie << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((rtc_hoe << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((rtc_dae << 0) & ~0x00000001) == 0);
    RTC_ICR_REG =  (rtc_cnte << 8) | (rtc_mask << 7) | (rtc_t3e << 6) | (rtc_t1e << 5) | (rtc_t2e << 4) | (rtc_see << 3) | (rtc_mie << 2) | (rtc_hoe << 1) | (rtc_dae << 0);
}

__INLINE void rtc_icr_unpack(uint8_t* rtc_cnte, uint8_t* rtc_mask, uint8_t* rtc_t3e, uint8_t* rtc_t1e, uint8_t* rtc_t2e, uint8_t* rtc_see, uint8_t* rtc_mie, uint8_t* rtc_hoe, uint8_t* rtc_dae)
{
    uint32_t localVal = RTC_ICR_REG;

    *rtc_cnte = (localVal & 0x00000100) >> 8;
    *rtc_mask = (localVal & 0x00000080) >> 7;
    *rtc_t3e = (localVal & 0x00000040) >> 6;
    *rtc_t1e = (localVal & 0x00000020) >> 5;
    *rtc_t2e = (localVal & 0x00000010) >> 4;
    *rtc_see = (localVal & 0x00000008) >> 3;
    *rtc_mie = (localVal & 0x00000004) >> 2;
    *rtc_hoe = (localVal & 0x00000002) >> 1;
    *rtc_dae = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t rtc_icr__rtc__cnt_e__getf(void)
{
    uint32_t localVal = RTC_ICR_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE void rtc_icr__rtc__cnt_e__setf(uint8_t rtc_cnte)
{
    ASSERT_ERR(((rtc_cnte << 8) & ~0x00000100) == 0);
    RTC_ICR_REG = (RTC_ICR_REG & ~0x00000100) | (rtc_cnte << 8);
}

__INLINE uint8_t rtc_icr__rtc_mask__getf(void)
{
    uint32_t localVal = RTC_ICR_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void rtc_icr__rtc_mask__setf(uint8_t rtc_mask)
{
    ASSERT_ERR(((rtc_mask << 7) & ~0x00000080) == 0);
    RTC_ICR_REG = (RTC_ICR_REG & ~0x00000080) | (rtc_mask << 7);
}

__INLINE uint8_t rtc_icr__rtc_t3e__getf(void)
{
    uint32_t localVal = RTC_ICR_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void rtc_icr__rtc_t3e__setf(uint8_t rtc_t3e)
{
    ASSERT_ERR(((rtc_t3e << 6) & ~0x00000040) == 0);
    RTC_ICR_REG = (RTC_ICR_REG & ~0x00000040) | (rtc_t3e << 6);
}

__INLINE uint8_t rtc_icr__rtc_t1e__getf(void)
{
    uint32_t localVal = RTC_ICR_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void rtc_icr__rtc_t1e__setf(uint8_t rtc_t1e)
{
    ASSERT_ERR(((rtc_t1e << 5) & ~0x00000020) == 0);
    RTC_ICR_REG = (RTC_ICR_REG & ~0x00000020) | (rtc_t1e << 5);
}

__INLINE uint8_t rtc_icr__rtc_t2e__getf(void)
{
    uint32_t localVal = RTC_ICR_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void rtc_icr__rtc_t2e__setf(uint8_t rtc_t2e)
{
    ASSERT_ERR(((rtc_t2e << 4) & ~0x00000010) == 0);
    RTC_ICR_REG = (RTC_ICR_REG & ~0x00000010) | (rtc_t2e << 4);
}

__INLINE uint8_t rtc_icr__rtc__se_e__getf(void)
{
    uint32_t localVal = RTC_ICR_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void rtc_icr__rtc__se_e__setf(uint8_t rtc_see)
{
    ASSERT_ERR(((rtc_see << 3) & ~0x00000008) == 0);
    RTC_ICR_REG = (RTC_ICR_REG & ~0x00000008) | (rtc_see << 3);
}

__INLINE uint8_t rtc_icr__rtc__mi_e__getf(void)
{
    uint32_t localVal = RTC_ICR_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void rtc_icr__rtc__mi_e__setf(uint8_t rtc_mie)
{
    ASSERT_ERR(((rtc_mie << 2) & ~0x00000004) == 0);
    RTC_ICR_REG = (RTC_ICR_REG & ~0x00000004) | (rtc_mie << 2);
}

__INLINE uint8_t rtc_icr__rtc__ho_e__getf(void)
{
    uint32_t localVal = RTC_ICR_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void rtc_icr__rtc__ho_e__setf(uint8_t rtc_hoe)
{
    ASSERT_ERR(((rtc_hoe << 1) & ~0x00000002) == 0);
    RTC_ICR_REG = (RTC_ICR_REG & ~0x00000002) | (rtc_hoe << 1);
}

__INLINE uint8_t rtc_icr__rtc__da_e__getf(void)
{
    uint32_t localVal = RTC_ICR_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void rtc_icr__rtc__da_e__setf(uint8_t rtc_dae)
{
    ASSERT_ERR(((rtc_dae << 0) & ~0x00000001) == 0);
    RTC_ICR_REG = (RTC_ICR_REG & ~0x00000001) | (rtc_dae << 0);
}

/**
 * @brief RTC_ISR_EOI register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     06               EOI_T3   0
 *     05               EOI_T1   0
 *     04               EOI_T2   0
 *     03               EOI_se   0
 *     02               EOI_mi   0
 *     01               EOI_ho   0
 *     00               EOI_da   0
 * </pre>
 */
#define RTC_ISR_EOI_REG    (*(volatile uint32_t *)(0x40002018))
#define RTC_ISR_EOI_ADDR   0x40002018
#define RTC_ISR_EOI_OFFSET 0x00000018

__INLINE uint32_t rtc_isr_eoi_get(void)
{
    return RTC_ISR_EOI_REG;
}

__INLINE void rtc_isr_eoi_set(uint32_t value)
{
    RTC_ISR_EOI_REG = value;
}

// field definitions
#define EOI_T3_BIT    0x00000040
#define EOI_T3_POS    6
#define EOI_T1_BIT    0x00000020
#define EOI_T1_POS    5
#define EOI_T2_BIT    0x00000010
#define EOI_T2_POS    4
#define EOI_SE_BIT    0x00000008
#define EOI_SE_POS    3
#define EOI_MI_BIT    0x00000004
#define EOI_MI_POS    2
#define EOI_HO_BIT    0x00000002
#define EOI_HO_POS    1
#define EOI_DA_BIT    0x00000001
#define EOI_DA_POS    0

#define EOI_T3_RST    0x0
#define EOI_T1_RST    0x0
#define EOI_T2_RST    0x0
#define EOI_SE_RST    0x0
#define EOI_MI_RST    0x0
#define EOI_HO_RST    0x0
#define EOI_DA_RST    0x0

__INLINE void rtc_isr_eoi_pack(uint8_t eoi_t3, uint8_t eoi_t1, uint8_t eoi_t2, uint8_t eoi_se, uint8_t eoi_mi, uint8_t eoi_ho, uint8_t eoi_da)
{
    ASSERT_ERR(((eoi_t3 << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((eoi_t1 << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((eoi_t2 << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((eoi_se << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((eoi_mi << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((eoi_ho << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((eoi_da << 0) & ~0x00000001) == 0);
    RTC_ISR_EOI_REG =  (eoi_t3 << 6) | (eoi_t1 << 5) | (eoi_t2 << 4) | (eoi_se << 3) | (eoi_mi << 2) | (eoi_ho << 1) | (eoi_da << 0);
}

__INLINE void rtc_isr_eoi_unpack(uint8_t* eoi_t3, uint8_t* eoi_t1, uint8_t* eoi_t2, uint8_t* eoi_se, uint8_t* eoi_mi, uint8_t* eoi_ho, uint8_t* eoi_da)
{
    uint32_t localVal = RTC_ISR_EOI_REG;

    *eoi_t3 = (localVal & 0x00000040) >> 6;
    *eoi_t1 = (localVal & 0x00000020) >> 5;
    *eoi_t2 = (localVal & 0x00000010) >> 4;
    *eoi_se = (localVal & 0x00000008) >> 3;
    *eoi_mi = (localVal & 0x00000004) >> 2;
    *eoi_ho = (localVal & 0x00000002) >> 1;
    *eoi_da = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t rtc_isr_eoi__eoi_t3__getf(void)
{
    uint32_t localVal = RTC_ISR_EOI_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void rtc_isr_eoi__eoi_t3__setf(uint8_t eoi_t3)
{
    ASSERT_ERR(((eoi_t3 << 6) & ~0x00000040) == 0);
    RTC_ISR_EOI_REG = (RTC_ISR_EOI_REG & ~0x00000040) | (eoi_t3 << 6);
}

__INLINE uint8_t rtc_isr_eoi__eoi_t1__getf(void)
{
    uint32_t localVal = RTC_ISR_EOI_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void rtc_isr_eoi__eoi_t1__setf(uint8_t eoi_t1)
{
    ASSERT_ERR(((eoi_t1 << 5) & ~0x00000020) == 0);
    RTC_ISR_EOI_REG = (RTC_ISR_EOI_REG & ~0x00000020) | (eoi_t1 << 5);
}

__INLINE uint8_t rtc_isr_eoi__eoi_t2__getf(void)
{
    uint32_t localVal = RTC_ISR_EOI_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void rtc_isr_eoi__eoi_t2__setf(uint8_t eoi_t2)
{
    ASSERT_ERR(((eoi_t2 << 4) & ~0x00000010) == 0);
    RTC_ISR_EOI_REG = (RTC_ISR_EOI_REG & ~0x00000010) | (eoi_t2 << 4);
}

__INLINE uint8_t rtc_isr_eoi__eoi_se__getf(void)
{
    uint32_t localVal = RTC_ISR_EOI_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void rtc_isr_eoi__eoi_se__setf(uint8_t eoi_se)
{
    ASSERT_ERR(((eoi_se << 3) & ~0x00000008) == 0);
    RTC_ISR_EOI_REG = (RTC_ISR_EOI_REG & ~0x00000008) | (eoi_se << 3);
}

__INLINE uint8_t rtc_isr_eoi__eoi_mi__getf(void)
{
    uint32_t localVal = RTC_ISR_EOI_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void rtc_isr_eoi__eoi_mi__setf(uint8_t eoi_mi)
{
    ASSERT_ERR(((eoi_mi << 2) & ~0x00000004) == 0);
    RTC_ISR_EOI_REG = (RTC_ISR_EOI_REG & ~0x00000004) | (eoi_mi << 2);
}

__INLINE uint8_t rtc_isr_eoi__eoi_ho__getf(void)
{
    uint32_t localVal = RTC_ISR_EOI_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void rtc_isr_eoi__eoi_ho__setf(uint8_t eoi_ho)
{
    ASSERT_ERR(((eoi_ho << 1) & ~0x00000002) == 0);
    RTC_ISR_EOI_REG = (RTC_ISR_EOI_REG & ~0x00000002) | (eoi_ho << 1);
}

__INLINE uint8_t rtc_isr_eoi__eoi_da__getf(void)
{
    uint32_t localVal = RTC_ISR_EOI_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void rtc_isr_eoi__eoi_da__setf(uint8_t eoi_da)
{
    ASSERT_ERR(((eoi_da << 0) & ~0x00000001) == 0);
    RTC_ISR_EOI_REG = (RTC_ISR_EOI_REG & ~0x00000001) | (eoi_da << 0);
}

/**
 * @brief RTC_WVR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  02:00              RTC_WVR   0x0
 * </pre>
 */
#define RTC_WVR_REG    (*(volatile uint32_t *)(0x4000201C))
#define RTC_WVR_ADDR   0x4000201C
#define RTC_WVR_OFFSET 0x0000001C

__INLINE uint32_t rtc_wvr_get(void)
{
    return RTC_WVR_REG;
}

// field definitions
#define RTC_WVR_MASK   0x00000007
#define RTC_WVR_LSB    0
#define RTC_WVR_WIDTH  0x00000003

#define RTC_WVR_RST    0x0

__INLINE uint8_t rtc_wvr__getf(void)
{
    uint32_t localVal = RTC_WVR_REG;
    ASSERT_ERR((localVal & ~0x00000007) == 0);
    return (localVal >> 0);
}

/**
 * @brief RTC_WLR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  02:00              RTC_WLR   0x0
 * </pre>
 */
#define RTC_WLR_REG    (*(volatile uint32_t *)(0x40002020))
#define RTC_WLR_ADDR   0x40002020
#define RTC_WLR_OFFSET 0x00000020

__INLINE uint32_t rtc_wlr_get(void)
{
    return RTC_WLR_REG;
}

__INLINE void rtc_wlr_set(uint32_t value)
{
    RTC_WLR_REG = value;
}

// field definitions
#define RTC_WLR_MASK   0x00000007
#define RTC_WLR_LSB    0
#define RTC_WLR_WIDTH  0x00000003

#define RTC_WLR_RST    0x0

__INLINE uint8_t rtc_wlr__getf(void)
{
    uint32_t localVal = RTC_WLR_REG;
    ASSERT_ERR((localVal & ~0x00000007) == 0);
    return (localVal >> 0);
}

__INLINE void rtc_wlr__setf(uint8_t rtc_wlr)
{
    ASSERT_ERR(((rtc_wlr << 0) & ~0x00000007) == 0);
    RTC_WLR_REG = rtc_wlr << 0;
}

/**
 * @brief RTC_RAW_LIMIT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00        RTC_RAW_LIMIT   0x0
 * </pre>
 */
#define RTC_RAW_LIMIT_REG    (*(volatile uint32_t *)(0x40002024))
#define RTC_RAW_LIMIT_ADDR   0x40002024
#define RTC_RAW_LIMIT_OFFSET 0x00000024

__INLINE uint32_t rtc_raw_limit_get(void)
{
    return RTC_RAW_LIMIT_REG;
}

__INLINE void rtc_raw_limit_set(uint32_t value)
{
    RTC_RAW_LIMIT_REG = value;
}

// field definitions
#define RTC_RAW_LIMIT_MASK   0x0000FFFF
#define RTC_RAW_LIMIT_LSB    0
#define RTC_RAW_LIMIT_WIDTH  0x00000010

#define RTC_RAW_LIMIT_RST    0x0

__INLINE uint16_t rtc_raw_limit__getf(void)
{
    uint32_t localVal = RTC_RAW_LIMIT_REG;
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

__INLINE void rtc_raw_limit__setf(uint16_t rtc_raw_limit)
{
    ASSERT_ERR(((rtc_raw_limit << 0) & ~0x0000FFFF) == 0);
    RTC_RAW_LIMIT_REG = rtc_raw_limit << 0;
}

/**
 * @brief RTC_SECOND_LIMIT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  05:00     RTC_SECOND_LIMIT   0x0
 * </pre>
 */
#define RTC_SECOND_LIMIT_REG    (*(volatile uint32_t *)(0x40002028))
#define RTC_SECOND_LIMIT_ADDR   0x40002028
#define RTC_SECOND_LIMIT_OFFSET 0x00000028

__INLINE uint32_t rtc_second_limit_get(void)
{
    return RTC_SECOND_LIMIT_REG;
}

__INLINE void rtc_second_limit_set(uint32_t value)
{
    RTC_SECOND_LIMIT_REG = value;
}

// field definitions
#define RTC_SECOND_LIMIT_MASK   0x0000003F
#define RTC_SECOND_LIMIT_LSB    0
#define RTC_SECOND_LIMIT_WIDTH  0x00000006

#define RTC_SECOND_LIMIT_RST    0x0

__INLINE uint8_t rtc_second_limit__getf(void)
{
    uint32_t localVal = RTC_SECOND_LIMIT_REG;
    ASSERT_ERR((localVal & ~0x0000003F) == 0);
    return (localVal >> 0);
}

__INLINE void rtc_second_limit__setf(uint8_t rtc_second_limit)
{
    ASSERT_ERR(((rtc_second_limit << 0) & ~0x0000003F) == 0);
    RTC_SECOND_LIMIT_REG = rtc_second_limit << 0;
}

/**
 * @brief RTC_MINUTE_LIMIT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  05:00     RTC_MINUTE_LIMIT   0x0
 * </pre>
 */
#define RTC_MINUTE_LIMIT_REG    (*(volatile uint32_t *)(0x4000202C))
#define RTC_MINUTE_LIMIT_ADDR   0x4000202C
#define RTC_MINUTE_LIMIT_OFFSET 0x0000002C

__INLINE uint32_t rtc_minute_limit_get(void)
{
    return RTC_MINUTE_LIMIT_REG;
}

__INLINE void rtc_minute_limit_set(uint32_t value)
{
    RTC_MINUTE_LIMIT_REG = value;
}

// field definitions
#define RTC_MINUTE_LIMIT_MASK   0x0000003F
#define RTC_MINUTE_LIMIT_LSB    0
#define RTC_MINUTE_LIMIT_WIDTH  0x00000006

#define RTC_MINUTE_LIMIT_RST    0x0

__INLINE uint8_t rtc_minute_limit__getf(void)
{
    uint32_t localVal = RTC_MINUTE_LIMIT_REG;
    ASSERT_ERR((localVal & ~0x0000003F) == 0);
    return (localVal >> 0);
}

__INLINE void rtc_minute_limit__setf(uint8_t rtc_minute_limit)
{
    ASSERT_ERR(((rtc_minute_limit << 0) & ~0x0000003F) == 0);
    RTC_MINUTE_LIMIT_REG = rtc_minute_limit << 0;
}

/**
 * @brief RTC_HOUR_LIMIT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  04:00       RTC_HOUR_LIMIT   0x0
 * </pre>
 */
#define RTC_HOUR_LIMIT_REG    (*(volatile uint32_t *)(0x40002030))
#define RTC_HOUR_LIMIT_ADDR   0x40002030
#define RTC_HOUR_LIMIT_OFFSET 0x00000030

__INLINE uint32_t rtc_hour_limit_get(void)
{
    return RTC_HOUR_LIMIT_REG;
}

__INLINE void rtc_hour_limit_set(uint32_t value)
{
    RTC_HOUR_LIMIT_REG = value;
}

// field definitions
#define RTC_HOUR_LIMIT_MASK   0x0000001F
#define RTC_HOUR_LIMIT_LSB    0
#define RTC_HOUR_LIMIT_WIDTH  0x00000005

#define RTC_HOUR_LIMIT_RST    0x0

__INLINE uint8_t rtc_hour_limit__getf(void)
{
    uint32_t localVal = RTC_HOUR_LIMIT_REG;
    ASSERT_ERR((localVal & ~0x0000001F) == 0);
    return (localVal >> 0);
}

__INLINE void rtc_hour_limit__setf(uint8_t rtc_hour_limit)
{
    ASSERT_ERR(((rtc_hour_limit << 0) & ~0x0000001F) == 0);
    RTC_HOUR_LIMIT_REG = rtc_hour_limit << 0;
}

/**
 * @brief RTC_ISR_RAW register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     06          RTC_T3F_raw   0
 *     05          RTC_T1F_raw   0
 *     04          RTC_T2F_raw   0
 *     03          RTC_SeF_raw   0
 *     02          RTC_MiF_raw   0
 *     01          RTC_HoF_raw   0
 *     00          RTC_DaF_raw   0
 * </pre>
 */
#define RTC_ISR_RAW_REG    (*(volatile uint32_t *)(0x40002034))
#define RTC_ISR_RAW_ADDR   0x40002034
#define RTC_ISR_RAW_OFFSET 0x00000034

__INLINE uint32_t rtc_isr_raw_get(void)
{
    return RTC_ISR_RAW_REG;
}

// field definitions
#define RTC_T_3F_RAW_BIT     0x00000040
#define RTC_T_3F_RAW_POS     6
#define RTC_T_1F_RAW_BIT     0x00000020
#define RTC_T_1F_RAW_POS     5
#define RTC_T_2F_RAW_BIT     0x00000010
#define RTC_T_2F_RAW_POS     4
#define RTC__SE_F_RAW_BIT    0x00000008
#define RTC__SE_F_RAW_POS    3
#define RTC__MI_F_RAW_BIT    0x00000004
#define RTC__MI_F_RAW_POS    2
#define RTC__HO_F_RAW_BIT    0x00000002
#define RTC__HO_F_RAW_POS    1
#define RTC__DA_F_RAW_BIT    0x00000001
#define RTC__DA_F_RAW_POS    0

#define RTC_T_3F_RAW_RST     0x0
#define RTC_T_1F_RAW_RST     0x0
#define RTC_T_2F_RAW_RST     0x0
#define RTC__SE_F_RAW_RST    0x0
#define RTC__MI_F_RAW_RST    0x0
#define RTC__HO_F_RAW_RST    0x0
#define RTC__DA_F_RAW_RST    0x0

__INLINE void rtc_isr_raw_unpack(uint8_t* rtc_t3f_raw, uint8_t* rtc_t1f_raw, uint8_t* rtc_t2f_raw, uint8_t* rtc_sef_raw, uint8_t* rtc_mif_raw, uint8_t* rtc_hof_raw, uint8_t* rtc_daf_raw)
{
    uint32_t localVal = RTC_ISR_RAW_REG;

    *rtc_t3f_raw = (localVal & 0x00000040) >> 6;
    *rtc_t1f_raw = (localVal & 0x00000020) >> 5;
    *rtc_t2f_raw = (localVal & 0x00000010) >> 4;
    *rtc_sef_raw = (localVal & 0x00000008) >> 3;
    *rtc_mif_raw = (localVal & 0x00000004) >> 2;
    *rtc_hof_raw = (localVal & 0x00000002) >> 1;
    *rtc_daf_raw = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t rtc_isr_raw__rtc_t_3f_raw__getf(void)
{
    uint32_t localVal = RTC_ISR_RAW_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE uint8_t rtc_isr_raw__rtc_t_1f_raw__getf(void)
{
    uint32_t localVal = RTC_ISR_RAW_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE uint8_t rtc_isr_raw__rtc_t_2f_raw__getf(void)
{
    uint32_t localVal = RTC_ISR_RAW_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE uint8_t rtc_isr_raw__rtc__se_f_raw__getf(void)
{
    uint32_t localVal = RTC_ISR_RAW_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE uint8_t rtc_isr_raw__rtc__mi_f_raw__getf(void)
{
    uint32_t localVal = RTC_ISR_RAW_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE uint8_t rtc_isr_raw__rtc__ho_f_raw__getf(void)
{
    uint32_t localVal = RTC_ISR_RAW_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t rtc_isr_raw__rtc__da_f_raw__getf(void)
{
    uint32_t localVal = RTC_ISR_RAW_REG;
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief RTC_RVR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00              RTC_RVR   0x0
 * </pre>
 */
#define RTC_RVR_REG    (*(volatile uint32_t *)(0x40002038))
#define RTC_RVR_ADDR   0x40002038
#define RTC_RVR_OFFSET 0x00000038

__INLINE uint32_t rtc_rvr_get(void)
{
    return RTC_RVR_REG;
}

// field definitions
#define RTC_RVR_MASK   0x0000FFFF
#define RTC_RVR_LSB    0
#define RTC_RVR_WIDTH  0x00000010

#define RTC_RVR_RST    0x0

__INLINE uint16_t rtc_rvr__getf(void)
{
    uint32_t localVal = RTC_RVR_REG;
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

/**
 * @brief RTC_AO_TIMER_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     18    RTC_FREQ_TIMER_EN   0
 *     17      RTC_AO_TIMER_EN   0
 *     16     RTC_AO_TIMER_CLR   0
 *  15:00   RTC_AO_TIMER_VALUE   0x0
 * </pre>
 */
#define RTC_AO_TIMER_CTL_REG    (*(volatile uint32_t *)(0x40002040))
#define RTC_AO_TIMER_CTL_ADDR   0x40002040
#define RTC_AO_TIMER_CTL_OFFSET 0x00000040

__INLINE uint32_t rtc_ao_timer_ctl_get(void)
{
    return RTC_AO_TIMER_CTL_REG;
}

__INLINE void rtc_ao_timer_ctl_set(uint32_t value)
{
    RTC_AO_TIMER_CTL_REG = value;
}

// field definitions
#define RTC_FREQ_TIMER_EN_BIT     0x00040000
#define RTC_FREQ_TIMER_EN_POS     18
#define RTC_AO_TIMER_EN_BIT       0x00020000
#define RTC_AO_TIMER_EN_POS       17
#define RTC_AO_TIMER_CLR_BIT      0x00010000
#define RTC_AO_TIMER_CLR_POS      16
#define RTC_AO_TIMER_VALUE_MASK   0x0000FFFF
#define RTC_AO_TIMER_VALUE_LSB    0
#define RTC_AO_TIMER_VALUE_WIDTH  0x00000010

#define RTC_FREQ_TIMER_EN_RST     0x0
#define RTC_AO_TIMER_EN_RST       0x0
#define RTC_AO_TIMER_CLR_RST      0x0
#define RTC_AO_TIMER_VALUE_RST    0x0

__INLINE void rtc_ao_timer_ctl_pack(uint8_t rtc_freq_timer_en, uint8_t rtc_ao_timer_en, uint8_t rtc_ao_timer_clr, uint16_t rtc_ao_timer_value)
{
    ASSERT_ERR(((rtc_freq_timer_en << 18) & ~0x00040000) == 0);
    ASSERT_ERR(((rtc_ao_timer_en << 17) & ~0x00020000) == 0);
    ASSERT_ERR(((rtc_ao_timer_clr << 16) & ~0x00010000) == 0);
    ASSERT_ERR(((rtc_ao_timer_value << 0) & ~0x0000FFFF) == 0);
    RTC_AO_TIMER_CTL_REG =  (rtc_freq_timer_en << 18) | (rtc_ao_timer_en << 17) | (rtc_ao_timer_clr << 16) | (rtc_ao_timer_value << 0);
}

__INLINE void rtc_ao_timer_ctl_unpack(uint8_t* rtc_freq_timer_en, uint8_t* rtc_ao_timer_en, uint8_t* rtc_ao_timer_clr, uint16_t* rtc_ao_timer_value)
{
    uint32_t localVal = RTC_AO_TIMER_CTL_REG;

    *rtc_freq_timer_en = (localVal & 0x00040000) >> 18;
    *rtc_ao_timer_en = (localVal & 0x00020000) >> 17;
    *rtc_ao_timer_clr = (localVal & 0x00010000) >> 16;
    *rtc_ao_timer_value = (localVal & 0x0000FFFF) >> 0;
}

__INLINE uint8_t rtc_ao_timer_ctl__rtc_freq_timer_en__getf(void)
{
    uint32_t localVal = RTC_AO_TIMER_CTL_REG;
    return ((localVal & 0x00040000) >> 18);
}

__INLINE void rtc_ao_timer_ctl__rtc_freq_timer_en__setf(uint8_t rtc_freq_timer_en)
{
    ASSERT_ERR(((rtc_freq_timer_en << 18) & ~0x00040000) == 0);
    RTC_AO_TIMER_CTL_REG = (RTC_AO_TIMER_CTL_REG & ~0x00040000) | (rtc_freq_timer_en << 18);
}

__INLINE uint8_t rtc_ao_timer_ctl__rtc_ao_timer_en__getf(void)
{
    uint32_t localVal = RTC_AO_TIMER_CTL_REG;
    return ((localVal & 0x00020000) >> 17);
}

__INLINE void rtc_ao_timer_ctl__rtc_ao_timer_en__setf(uint8_t rtc_ao_timer_en)
{
    ASSERT_ERR(((rtc_ao_timer_en << 17) & ~0x00020000) == 0);
    RTC_AO_TIMER_CTL_REG = (RTC_AO_TIMER_CTL_REG & ~0x00020000) | (rtc_ao_timer_en << 17);
}

__INLINE uint8_t rtc_ao_timer_ctl__rtc_ao_timer_clr__getf(void)
{
    uint32_t localVal = RTC_AO_TIMER_CTL_REG;
    return ((localVal & 0x00010000) >> 16);
}

__INLINE void rtc_ao_timer_ctl__rtc_ao_timer_clr__setf(uint8_t rtc_ao_timer_clr)
{
    ASSERT_ERR(((rtc_ao_timer_clr << 16) & ~0x00010000) == 0);
    RTC_AO_TIMER_CTL_REG = (RTC_AO_TIMER_CTL_REG & ~0x00010000) | (rtc_ao_timer_clr << 16);
}

__INLINE uint16_t rtc_ao_timer_ctl__rtc_ao_timer_value__getf(void)
{
    uint32_t localVal = RTC_AO_TIMER_CTL_REG;
    return ((localVal & 0x0000FFFF) >> 0);
}

__INLINE void rtc_ao_timer_ctl__rtc_ao_timer_value__setf(uint16_t rtc_ao_timer_value)
{
    ASSERT_ERR(((rtc_ao_timer_value << 0) & ~0x0000FFFF) == 0);
    RTC_AO_TIMER_CTL_REG = (RTC_AO_TIMER_CTL_REG & ~0x0000FFFF) | (rtc_ao_timer_value << 0);
}

/**
 * @brief RTC_AO_GPIO_MODE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     19   AOGPIO_DEBOUNCE_EN4   0
 *  18:16    AOGPIO_INTR_MODE4   0x0
 *     15   AOGPIO_DEBOUNCE_EN3   0
 *  14:12    AOGPIO_INTR_MODE3   0x0
 *     11   AOGPIO_DEBOUNCE_EN2   0
 *  10:08    AOGPIO_INTR_MODE2   0x0
 *     07   AOGPIO_DEBOUNCE_EN1   0
 *  06:04    AOGPIO_INTR_MODE1   0x0
 *     03      RTC_AOGPIO_INTR   0
 *  02:00    AOGPIO_INTR_MODE0   0x0
 * </pre>
 */
#define RTC_AO_GPIO_MODE_REG    (*(volatile uint32_t *)(0x40002044))
#define RTC_AO_GPIO_MODE_ADDR   0x40002044
#define RTC_AO_GPIO_MODE_OFFSET 0x00000044

__INLINE uint32_t rtc_ao_gpio_mode_get(void)
{
    return RTC_AO_GPIO_MODE_REG;
}

__INLINE void rtc_ao_gpio_mode_set(uint32_t value)
{
    RTC_AO_GPIO_MODE_REG = value;
}

// field definitions
#define AOGPIO_DEBOUNCE_EN4_BIT    0x00080000
#define AOGPIO_DEBOUNCE_EN4_POS    19
#define AOGPIO_INTR_MODE4_MASK     0x00070000
#define AOGPIO_INTR_MODE4_LSB      16
#define AOGPIO_INTR_MODE4_WIDTH    0x00000003
#define AOGPIO_DEBOUNCE_EN3_BIT    0x00008000
#define AOGPIO_DEBOUNCE_EN3_POS    15
#define AOGPIO_INTR_MODE3_MASK     0x00007000
#define AOGPIO_INTR_MODE3_LSB      12
#define AOGPIO_INTR_MODE3_WIDTH    0x00000003
#define AOGPIO_DEBOUNCE_EN2_BIT    0x00000800
#define AOGPIO_DEBOUNCE_EN2_POS    11
#define AOGPIO_INTR_MODE2_MASK     0x00000700
#define AOGPIO_INTR_MODE2_LSB      8
#define AOGPIO_INTR_MODE2_WIDTH    0x00000003
#define AOGPIO_DEBOUNCE_EN1_BIT    0x00000080
#define AOGPIO_DEBOUNCE_EN1_POS    7
#define AOGPIO_INTR_MODE1_MASK     0x00000070
#define AOGPIO_INTR_MODE1_LSB      4
#define AOGPIO_INTR_MODE1_WIDTH    0x00000003
#define RTC_AOGPIO_INTR_BIT        0x00000008
#define RTC_AOGPIO_INTR_POS        3
#define AOGPIO_INTR_MODE0_MASK     0x00000007
#define AOGPIO_INTR_MODE0_LSB      0
#define AOGPIO_INTR_MODE0_WIDTH    0x00000003

#define AOGPIO_DEBOUNCE_EN4_RST    0x0
#define AOGPIO_INTR_MODE4_RST      0x0
#define AOGPIO_DEBOUNCE_EN3_RST    0x0
#define AOGPIO_INTR_MODE3_RST      0x0
#define AOGPIO_DEBOUNCE_EN2_RST    0x0
#define AOGPIO_INTR_MODE2_RST      0x0
#define AOGPIO_DEBOUNCE_EN1_RST    0x0
#define AOGPIO_INTR_MODE1_RST      0x0
#define RTC_AOGPIO_INTR_RST        0x0
#define AOGPIO_INTR_MODE0_RST      0x0

__INLINE void rtc_ao_gpio_mode_pack(uint8_t aogpio_debounce_en4, uint8_t aogpio_intr_mode4, uint8_t aogpio_debounce_en3, uint8_t aogpio_intr_mode3, uint8_t aogpio_debounce_en2, uint8_t aogpio_intr_mode2, uint8_t aogpio_debounce_en1, uint8_t aogpio_intr_mode1, uint8_t rtc_aogpio_intr, uint8_t aogpio_intr_mode0)
{
    ASSERT_ERR(((aogpio_debounce_en4 << 19) & ~0x00080000) == 0);
    ASSERT_ERR(((aogpio_intr_mode4 << 16) & ~0x00070000) == 0);
    ASSERT_ERR(((aogpio_debounce_en3 << 15) & ~0x00008000) == 0);
    ASSERT_ERR(((aogpio_intr_mode3 << 12) & ~0x00007000) == 0);
    ASSERT_ERR(((aogpio_debounce_en2 << 11) & ~0x00000800) == 0);
    ASSERT_ERR(((aogpio_intr_mode2 << 8) & ~0x00000700) == 0);
    ASSERT_ERR(((aogpio_debounce_en1 << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((aogpio_intr_mode1 << 4) & ~0x00000070) == 0);
    ASSERT_ERR(((rtc_aogpio_intr << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((aogpio_intr_mode0 << 0) & ~0x00000007) == 0);
    RTC_AO_GPIO_MODE_REG =  (aogpio_debounce_en4 << 19) | (aogpio_intr_mode4 << 16) | (aogpio_debounce_en3 << 15) | (aogpio_intr_mode3 << 12) | (aogpio_debounce_en2 << 11) | (aogpio_intr_mode2 << 8) | (aogpio_debounce_en1 << 7) | (aogpio_intr_mode1 << 4) | (rtc_aogpio_intr << 3) | (aogpio_intr_mode0 << 0);
}

__INLINE void rtc_ao_gpio_mode_unpack(uint8_t* aogpio_debounce_en4, uint8_t* aogpio_intr_mode4, uint8_t* aogpio_debounce_en3, uint8_t* aogpio_intr_mode3, uint8_t* aogpio_debounce_en2, uint8_t* aogpio_intr_mode2, uint8_t* aogpio_debounce_en1, uint8_t* aogpio_intr_mode1, uint8_t* rtc_aogpio_intr, uint8_t* aogpio_intr_mode0)
{
    uint32_t localVal = RTC_AO_GPIO_MODE_REG;

    *aogpio_debounce_en4 = (localVal & 0x00080000) >> 19;
    *aogpio_intr_mode4 = (localVal & 0x00070000) >> 16;
    *aogpio_debounce_en3 = (localVal & 0x00008000) >> 15;
    *aogpio_intr_mode3 = (localVal & 0x00007000) >> 12;
    *aogpio_debounce_en2 = (localVal & 0x00000800) >> 11;
    *aogpio_intr_mode2 = (localVal & 0x00000700) >> 8;
    *aogpio_debounce_en1 = (localVal & 0x00000080) >> 7;
    *aogpio_intr_mode1 = (localVal & 0x00000070) >> 4;
    *rtc_aogpio_intr = (localVal & 0x00000008) >> 3;
    *aogpio_intr_mode0 = (localVal & 0x00000007) >> 0;
}

__INLINE uint8_t rtc_ao_gpio_mode__aogpio_debounce_en4__getf(void)
{
    uint32_t localVal = RTC_AO_GPIO_MODE_REG;
    return ((localVal & 0x00080000) >> 19);
}

__INLINE void rtc_ao_gpio_mode__aogpio_debounce_en4__setf(uint8_t aogpio_debounce_en4)
{
    ASSERT_ERR(((aogpio_debounce_en4 << 19) & ~0x00080000) == 0);
    RTC_AO_GPIO_MODE_REG = (RTC_AO_GPIO_MODE_REG & ~0x00080000) | (aogpio_debounce_en4 << 19);
}

__INLINE uint8_t rtc_ao_gpio_mode__aogpio_intr_mode4__getf(void)
{
    uint32_t localVal = RTC_AO_GPIO_MODE_REG;
    return ((localVal & 0x00070000) >> 16);
}

__INLINE void rtc_ao_gpio_mode__aogpio_intr_mode4__setf(uint8_t aogpio_intr_mode4)
{
    ASSERT_ERR(((aogpio_intr_mode4 << 16) & ~0x00070000) == 0);
    RTC_AO_GPIO_MODE_REG = (RTC_AO_GPIO_MODE_REG & ~0x00070000) | (aogpio_intr_mode4 << 16);
}

__INLINE uint8_t rtc_ao_gpio_mode__aogpio_debounce_en3__getf(void)
{
    uint32_t localVal = RTC_AO_GPIO_MODE_REG;
    return ((localVal & 0x00008000) >> 15);
}

__INLINE void rtc_ao_gpio_mode__aogpio_debounce_en3__setf(uint8_t aogpio_debounce_en3)
{
    ASSERT_ERR(((aogpio_debounce_en3 << 15) & ~0x00008000) == 0);
    RTC_AO_GPIO_MODE_REG = (RTC_AO_GPIO_MODE_REG & ~0x00008000) | (aogpio_debounce_en3 << 15);
}

__INLINE uint8_t rtc_ao_gpio_mode__aogpio_intr_mode3__getf(void)
{
    uint32_t localVal = RTC_AO_GPIO_MODE_REG;
    return ((localVal & 0x00007000) >> 12);
}

__INLINE void rtc_ao_gpio_mode__aogpio_intr_mode3__setf(uint8_t aogpio_intr_mode3)
{
    ASSERT_ERR(((aogpio_intr_mode3 << 12) & ~0x00007000) == 0);
    RTC_AO_GPIO_MODE_REG = (RTC_AO_GPIO_MODE_REG & ~0x00007000) | (aogpio_intr_mode3 << 12);
}

__INLINE uint8_t rtc_ao_gpio_mode__aogpio_debounce_en2__getf(void)
{
    uint32_t localVal = RTC_AO_GPIO_MODE_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE void rtc_ao_gpio_mode__aogpio_debounce_en2__setf(uint8_t aogpio_debounce_en2)
{
    ASSERT_ERR(((aogpio_debounce_en2 << 11) & ~0x00000800) == 0);
    RTC_AO_GPIO_MODE_REG = (RTC_AO_GPIO_MODE_REG & ~0x00000800) | (aogpio_debounce_en2 << 11);
}

__INLINE uint8_t rtc_ao_gpio_mode__aogpio_intr_mode2__getf(void)
{
    uint32_t localVal = RTC_AO_GPIO_MODE_REG;
    return ((localVal & 0x00000700) >> 8);
}

__INLINE void rtc_ao_gpio_mode__aogpio_intr_mode2__setf(uint8_t aogpio_intr_mode2)
{
    ASSERT_ERR(((aogpio_intr_mode2 << 8) & ~0x00000700) == 0);
    RTC_AO_GPIO_MODE_REG = (RTC_AO_GPIO_MODE_REG & ~0x00000700) | (aogpio_intr_mode2 << 8);
}

__INLINE uint8_t rtc_ao_gpio_mode__aogpio_debounce_en1__getf(void)
{
    uint32_t localVal = RTC_AO_GPIO_MODE_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void rtc_ao_gpio_mode__aogpio_debounce_en1__setf(uint8_t aogpio_debounce_en1)
{
    ASSERT_ERR(((aogpio_debounce_en1 << 7) & ~0x00000080) == 0);
    RTC_AO_GPIO_MODE_REG = (RTC_AO_GPIO_MODE_REG & ~0x00000080) | (aogpio_debounce_en1 << 7);
}

__INLINE uint8_t rtc_ao_gpio_mode__aogpio_intr_mode1__getf(void)
{
    uint32_t localVal = RTC_AO_GPIO_MODE_REG;
    return ((localVal & 0x00000070) >> 4);
}

__INLINE void rtc_ao_gpio_mode__aogpio_intr_mode1__setf(uint8_t aogpio_intr_mode1)
{
    ASSERT_ERR(((aogpio_intr_mode1 << 4) & ~0x00000070) == 0);
    RTC_AO_GPIO_MODE_REG = (RTC_AO_GPIO_MODE_REG & ~0x00000070) | (aogpio_intr_mode1 << 4);
}

__INLINE uint8_t rtc_ao_gpio_mode__rtc_aogpio_intr__getf(void)
{
    uint32_t localVal = RTC_AO_GPIO_MODE_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void rtc_ao_gpio_mode__rtc_aogpio_intr__setf(uint8_t rtc_aogpio_intr)
{
    ASSERT_ERR(((rtc_aogpio_intr << 3) & ~0x00000008) == 0);
    RTC_AO_GPIO_MODE_REG = (RTC_AO_GPIO_MODE_REG & ~0x00000008) | (rtc_aogpio_intr << 3);
}

__INLINE uint8_t rtc_ao_gpio_mode__aogpio_intr_mode0__getf(void)
{
    uint32_t localVal = RTC_AO_GPIO_MODE_REG;
    return ((localVal & 0x00000007) >> 0);
}

__INLINE void rtc_ao_gpio_mode__aogpio_intr_mode0__setf(uint8_t aogpio_intr_mode0)
{
    ASSERT_ERR(((aogpio_intr_mode0 << 0) & ~0x00000007) == 0);
    RTC_AO_GPIO_MODE_REG = (RTC_AO_GPIO_MODE_REG & ~0x00000007) | (aogpio_intr_mode0 << 0);
}

/**
 * @brief RTC_AO_GPIO_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  12:08       AOGPIO_INTR_EN   0x0
 *  04:00      AOGPIO_INTR_CLR   0x0
 * </pre>
 */
#define RTC_AO_GPIO_CTL_REG    (*(volatile uint32_t *)(0x40002048))
#define RTC_AO_GPIO_CTL_ADDR   0x40002048
#define RTC_AO_GPIO_CTL_OFFSET 0x00000048

__INLINE uint32_t rtc_ao_gpio_ctl_get(void)
{
    return RTC_AO_GPIO_CTL_REG;
}

__INLINE void rtc_ao_gpio_ctl_set(uint32_t value)
{
    RTC_AO_GPIO_CTL_REG = value;
}

// field definitions
#define AOGPIO_INTR_EN_MASK    0x00001F00
#define AOGPIO_INTR_EN_LSB     8
#define AOGPIO_INTR_EN_WIDTH   0x00000005
#define AOGPIO_INTR_CLR_MASK   0x0000001F
#define AOGPIO_INTR_CLR_LSB    0
#define AOGPIO_INTR_CLR_WIDTH  0x00000005

#define AOGPIO_INTR_EN_RST     0x0
#define AOGPIO_INTR_CLR_RST    0x0

__INLINE void rtc_ao_gpio_ctl_pack(uint8_t aogpio_intr_en, uint8_t aogpio_intr_clr)
{
    ASSERT_ERR(((aogpio_intr_en << 8) & ~0x00001F00) == 0);
    ASSERT_ERR(((aogpio_intr_clr << 0) & ~0x0000001F) == 0);
    RTC_AO_GPIO_CTL_REG =  (aogpio_intr_en << 8) | (aogpio_intr_clr << 0);
}

__INLINE void rtc_ao_gpio_ctl_unpack(uint8_t* aogpio_intr_en, uint8_t* aogpio_intr_clr)
{
    uint32_t localVal = RTC_AO_GPIO_CTL_REG;

    *aogpio_intr_en = (localVal & 0x00001F00) >> 8;
    *aogpio_intr_clr = (localVal & 0x0000001F) >> 0;
}

__INLINE uint8_t rtc_ao_gpio_ctl__aogpio_intr_en__getf(void)
{
    uint32_t localVal = RTC_AO_GPIO_CTL_REG;
    return ((localVal & 0x00001F00) >> 8);
}

__INLINE void rtc_ao_gpio_ctl__aogpio_intr_en__setf(uint8_t aogpio_intr_en)
{
    ASSERT_ERR(((aogpio_intr_en << 8) & ~0x00001F00) == 0);
    RTC_AO_GPIO_CTL_REG = (RTC_AO_GPIO_CTL_REG & ~0x00001F00) | (aogpio_intr_en << 8);
}

__INLINE uint8_t rtc_ao_gpio_ctl__aogpio_intr_clr__getf(void)
{
    uint32_t localVal = RTC_AO_GPIO_CTL_REG;
    return ((localVal & 0x0000001F) >> 0);
}

__INLINE void rtc_ao_gpio_ctl__aogpio_intr_clr__setf(uint8_t aogpio_intr_clr)
{
    ASSERT_ERR(((aogpio_intr_clr << 0) & ~0x0000001F) == 0);
    RTC_AO_GPIO_CTL_REG = (RTC_AO_GPIO_CTL_REG & ~0x0000001F) | (aogpio_intr_clr << 0);
}

/**
 * @brief RTC_ALL_INTR_AO register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     05    RTC_AO_TIMER_INTR   0
 *  04:00      RTC_AOGPIO_INTR   0x0
 * </pre>
 */
#define RTC_ALL_INTR_AO_REG    (*(volatile uint32_t *)(0x4000204C))
#define RTC_ALL_INTR_AO_ADDR   0x4000204C
#define RTC_ALL_INTR_AO_OFFSET 0x0000004C

__INLINE uint32_t rtc_all_intr_ao_get(void)
{
    return RTC_ALL_INTR_AO_REG;
}

// field definitions
#define RTC_AO_TIMER_INTR_BIT    0x00000020
#define RTC_AO_TIMER_INTR_POS    5
#define RTC_AOGPIO_INTR_MASK     0x0000001F
#define RTC_AOGPIO_INTR_LSB      0
#define RTC_AOGPIO_INTR_WIDTH    0x00000005

#define RTC_AO_TIMER_INTR_RST    0x0
#define RTC_AOGPIO_INTR_RST      0x0

__INLINE void rtc_all_intr_ao_unpack(uint8_t* rtc_ao_timer_intr, uint8_t* rtc_aogpio_intr)
{
    uint32_t localVal = RTC_ALL_INTR_AO_REG;

    *rtc_ao_timer_intr = (localVal & 0x00000020) >> 5;
    *rtc_aogpio_intr = (localVal & 0x0000001F) >> 0;
}

__INLINE uint8_t rtc_all_intr_ao__rtc_ao_timer_intr__getf(void)
{
    uint32_t localVal = RTC_ALL_INTR_AO_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE uint8_t rtc_all_intr_ao__rtc_aogpio_intr__getf(void)
{
    uint32_t localVal = RTC_ALL_INTR_AO_REG;
    return ((localVal & 0x0000001F) >> 0);
}

/**
 * @brief RTC_FREQ_32K_TIMER_VAL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  23:00     FREQ_TIMER_VALUE   0x0
 * </pre>
 */
#define RTC_FREQ_32K_TIMER_VAL_REG    (*(volatile uint32_t *)(0x40002050))
#define RTC_FREQ_32K_TIMER_VAL_ADDR   0x40002050
#define RTC_FREQ_32K_TIMER_VAL_OFFSET 0x00000050

__INLINE uint32_t rtc_freq_32k_timer_val_get(void)
{
    return RTC_FREQ_32K_TIMER_VAL_REG;
}

// field definitions
#define FREQ_TIMER_VALUE_MASK   0x00FFFFFF
#define FREQ_TIMER_VALUE_LSB    0
#define FREQ_TIMER_VALUE_WIDTH  0x00000018

#define FREQ_TIMER_VALUE_RST    0x0

__INLINE uint32_t rtc_freq_32k_timer_val__freq_timer_value__getf(void)
{
    uint32_t localVal = RTC_FREQ_32K_TIMER_VAL_REG;
    ASSERT_ERR((localVal & ~0x00FFFFFF) == 0);
    return (localVal >> 0);
}

/**
 * @brief RTC_CALI_CONFIG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04    cali_rc32k_enable   0
 *  03:00     cali_rc32k_alpha   0x0
 * </pre>
 */
#define RTC_CALI_CONFIG_REG    (*(volatile uint32_t *)(0x40002054))
#define RTC_CALI_CONFIG_ADDR   0x40002054
#define RTC_CALI_CONFIG_OFFSET 0x00000054

__INLINE uint32_t rtc_cali_config_get(void)
{
    return RTC_CALI_CONFIG_REG;
}

__INLINE void rtc_cali_config_set(uint32_t value)
{
    RTC_CALI_CONFIG_REG = value;
}

// field definitions
#define CALI_RC_32K_ENABLE_BIT    0x00000010
#define CALI_RC_32K_ENABLE_POS    4
#define CALI_RC_32K_ALPHA_MASK    0x0000000F
#define CALI_RC_32K_ALPHA_LSB     0
#define CALI_RC_32K_ALPHA_WIDTH   0x00000004

#define CALI_RC_32K_ENABLE_RST    0x0
#define CALI_RC_32K_ALPHA_RST     0x0

__INLINE void rtc_cali_config_pack(uint8_t cali_rc32k_enable, uint8_t cali_rc32k_alpha)
{
    ASSERT_ERR(((cali_rc32k_enable << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((cali_rc32k_alpha << 0) & ~0x0000000F) == 0);
    RTC_CALI_CONFIG_REG =  (cali_rc32k_enable << 4) | (cali_rc32k_alpha << 0);
}

__INLINE void rtc_cali_config_unpack(uint8_t* cali_rc32k_enable, uint8_t* cali_rc32k_alpha)
{
    uint32_t localVal = RTC_CALI_CONFIG_REG;

    *cali_rc32k_enable = (localVal & 0x00000010) >> 4;
    *cali_rc32k_alpha = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t rtc_cali_config__cali_rc_32k_enable__getf(void)
{
    uint32_t localVal = RTC_CALI_CONFIG_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void rtc_cali_config__cali_rc_32k_enable__setf(uint8_t cali_rc32k_enable)
{
    ASSERT_ERR(((cali_rc32k_enable << 4) & ~0x00000010) == 0);
    RTC_CALI_CONFIG_REG = (RTC_CALI_CONFIG_REG & ~0x00000010) | (cali_rc32k_enable << 4);
}

__INLINE uint8_t rtc_cali_config__cali_rc_32k_alpha__getf(void)
{
    uint32_t localVal = RTC_CALI_CONFIG_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void rtc_cali_config__cali_rc_32k_alpha__setf(uint8_t cali_rc32k_alpha)
{
    ASSERT_ERR(((cali_rc32k_alpha << 0) & ~0x0000000F) == 0);
    RTC_CALI_CONFIG_REG = (RTC_CALI_CONFIG_REG & ~0x0000000F) | (cali_rc32k_alpha << 0);
}

/**
 * @brief RTC_CALI_RESULT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     16   cali_rc32k_factor_vld   0
 *  15:00    cali_rc32k_factor   0x0
 * </pre>
 */
#define RTC_CALI_RESULT_REG    (*(volatile uint32_t *)(0x40002058))
#define RTC_CALI_RESULT_ADDR   0x40002058
#define RTC_CALI_RESULT_OFFSET 0x00000058

__INLINE uint32_t rtc_cali_result_get(void)
{
    return RTC_CALI_RESULT_REG;
}

// field definitions
#define CALI_RC_32K_FACTOR_VLD_BIT    0x00010000
#define CALI_RC_32K_FACTOR_VLD_POS    16
#define CALI_RC_32K_FACTOR_MASK       0x0000FFFF
#define CALI_RC_32K_FACTOR_LSB        0
#define CALI_RC_32K_FACTOR_WIDTH      0x00000010

#define CALI_RC_32K_FACTOR_VLD_RST    0x0
#define CALI_RC_32K_FACTOR_RST        0x0

__INLINE void rtc_cali_result_unpack(uint8_t* cali_rc32k_factor_vld, uint16_t* cali_rc32k_factor)
{
    uint32_t localVal = RTC_CALI_RESULT_REG;

    *cali_rc32k_factor_vld = (localVal & 0x00010000) >> 16;
    *cali_rc32k_factor = (localVal & 0x0000FFFF) >> 0;
}

__INLINE uint8_t rtc_cali_result__cali_rc_32k_factor_vld__getf(void)
{
    uint32_t localVal = RTC_CALI_RESULT_REG;
    return ((localVal & 0x00010000) >> 16);
}

__INLINE uint16_t rtc_cali_result__cali_rc_32k_factor__getf(void)
{
    uint32_t localVal = RTC_CALI_RESULT_REG;
    return ((localVal & 0x0000FFFF) >> 0);
}

/**
 * @brief RTC_PWRKEY_CTRL0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00          powkey_edge   0x0
 * </pre>
 */
#define RTC_PWRKEY_CTRL0_REG    (*(volatile uint32_t *)(0x4000205C))
#define RTC_PWRKEY_CTRL0_ADDR   0x4000205C
#define RTC_PWRKEY_CTRL0_OFFSET 0x0000005C

__INLINE uint32_t rtc_pwrkey_ctrl0_get(void)
{
    return RTC_PWRKEY_CTRL0_REG;
}

__INLINE void rtc_pwrkey_ctrl0_set(uint32_t value)
{
    RTC_PWRKEY_CTRL0_REG = value;
}

// field definitions
#define POWKEY_EDGE_MASK   0xFFFFFFFF
#define POWKEY_EDGE_LSB    0
#define POWKEY_EDGE_WIDTH  0x00000020

#define POWKEY_EDGE_RST    0x0

__INLINE uint32_t rtc_pwrkey_ctrl0__powkey_edge__getf(void)
{
    uint32_t localVal = RTC_PWRKEY_CTRL0_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void rtc_pwrkey_ctrl0__powkey_edge__setf(uint32_t powkey_edge)
{
    ASSERT_ERR(((powkey_edge << 0) & ~0xFFFFFFFF) == 0);
    RTC_PWRKEY_CTRL0_REG = powkey_edge << 0;
}

/**
 * @brief RTC_PWRKEY_CTRL1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00            powkey_en   0x0
 * </pre>
 */
#define RTC_PWRKEY_CTRL1_REG    (*(volatile uint32_t *)(0x40002060))
#define RTC_PWRKEY_CTRL1_ADDR   0x40002060
#define RTC_PWRKEY_CTRL1_OFFSET 0x00000060

__INLINE uint32_t rtc_pwrkey_ctrl1_get(void)
{
    return RTC_PWRKEY_CTRL1_REG;
}

__INLINE void rtc_pwrkey_ctrl1_set(uint32_t value)
{
    RTC_PWRKEY_CTRL1_REG = value;
}

// field definitions
#define POWKEY_EN_MASK   0xFFFFFFFF
#define POWKEY_EN_LSB    0
#define POWKEY_EN_WIDTH  0x00000020

#define POWKEY_EN_RST    0x0

__INLINE uint32_t rtc_pwrkey_ctrl1__powkey_en__getf(void)
{
    uint32_t localVal = RTC_PWRKEY_CTRL1_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void rtc_pwrkey_ctrl1__powkey_en__setf(uint32_t powkey_en)
{
    ASSERT_ERR(((powkey_en << 0) & ~0xFFFFFFFF) == 0);
    RTC_PWRKEY_CTRL1_REG = powkey_en << 0;
}

/**
 * @brief RTC_PWRKEY_CTRL2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31         powkey_inten   0
 *     01         debounce_out   0
 *     00          powkey_intr   0
 * </pre>
 */
#define RTC_PWRKEY_CTRL2_REG    (*(volatile uint32_t *)(0x40002064))
#define RTC_PWRKEY_CTRL2_ADDR   0x40002064
#define RTC_PWRKEY_CTRL2_OFFSET 0x00000064

__INLINE uint32_t rtc_pwrkey_ctrl2_get(void)
{
    return RTC_PWRKEY_CTRL2_REG;
}

__INLINE void rtc_pwrkey_ctrl2_set(uint32_t value)
{
    RTC_PWRKEY_CTRL2_REG = value;
}

// field definitions
#define POWKEY_INTEN_BIT    0x80000000
#define POWKEY_INTEN_POS    31
#define DEBOUNCE_OUT_BIT    0x00000002
#define DEBOUNCE_OUT_POS    1
#define POWKEY_INTR_BIT     0x00000001
#define POWKEY_INTR_POS     0

#define POWKEY_INTEN_RST    0x0
#define DEBOUNCE_OUT_RST    0x0
#define POWKEY_INTR_RST     0x0

__INLINE void rtc_pwrkey_ctrl2_unpack(uint8_t* powkey_inten, uint8_t* debounce_out, uint8_t* powkey_intr)
{
    uint32_t localVal = RTC_PWRKEY_CTRL2_REG;

    *powkey_inten = (localVal & 0x80000000) >> 31;
    *debounce_out = (localVal & 0x00000002) >> 1;
    *powkey_intr = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t rtc_pwrkey_ctrl2__powkey_inten__getf(void)
{
    uint32_t localVal = RTC_PWRKEY_CTRL2_REG;
    return ((localVal & 0x80000000) >> 31);
}

__INLINE void rtc_pwrkey_ctrl2__powkey_inten__setf(uint8_t powkey_inten)
{
    ASSERT_ERR(((powkey_inten << 31) & ~0x80000000) == 0);
    RTC_PWRKEY_CTRL2_REG = powkey_inten << 31;
}

__INLINE uint8_t rtc_pwrkey_ctrl2__debounce_out__getf(void)
{
    uint32_t localVal = RTC_PWRKEY_CTRL2_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t rtc_pwrkey_ctrl2__powkey_intr__getf(void)
{
    uint32_t localVal = RTC_PWRKEY_CTRL2_REG;
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief RTC_PWRKEY_SOFT_CTRL0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00   aogpio_soft_out_en   0x0
 * </pre>
 */
#define RTC_PWRKEY_SOFT_CTRL0_REG    (*(volatile uint32_t *)(0x40002068))
#define RTC_PWRKEY_SOFT_CTRL0_ADDR   0x40002068
#define RTC_PWRKEY_SOFT_CTRL0_OFFSET 0x00000068

__INLINE uint32_t rtc_pwrkey_soft_ctrl0_get(void)
{
    return RTC_PWRKEY_SOFT_CTRL0_REG;
}

__INLINE void rtc_pwrkey_soft_ctrl0_set(uint32_t value)
{
    RTC_PWRKEY_SOFT_CTRL0_REG = value;
}

// field definitions
#define AOGPIO_SOFT_OUT_EN_MASK   0xFFFFFFFF
#define AOGPIO_SOFT_OUT_EN_LSB    0
#define AOGPIO_SOFT_OUT_EN_WIDTH  0x00000020

#define AOGPIO_SOFT_OUT_EN_RST    0x0

__INLINE uint32_t rtc_pwrkey_soft_ctrl0__aogpio_soft_out_en__getf(void)
{
    uint32_t localVal = RTC_PWRKEY_SOFT_CTRL0_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void rtc_pwrkey_soft_ctrl0__aogpio_soft_out_en__setf(uint32_t aogpio_soft_out_en)
{
    ASSERT_ERR(((aogpio_soft_out_en << 0) & ~0xFFFFFFFF) == 0);
    RTC_PWRKEY_SOFT_CTRL0_REG = aogpio_soft_out_en << 0;
}

/**
 * @brief RTC_PWRKEY_SOFT_CTRL1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00   aogpio_soft_out_value   0x0
 * </pre>
 */
#define RTC_PWRKEY_SOFT_CTRL1_REG    (*(volatile uint32_t *)(0x4000206C))
#define RTC_PWRKEY_SOFT_CTRL1_ADDR   0x4000206C
#define RTC_PWRKEY_SOFT_CTRL1_OFFSET 0x0000006C

__INLINE uint32_t rtc_pwrkey_soft_ctrl1_get(void)
{
    return RTC_PWRKEY_SOFT_CTRL1_REG;
}

__INLINE void rtc_pwrkey_soft_ctrl1_set(uint32_t value)
{
    RTC_PWRKEY_SOFT_CTRL1_REG = value;
}

// field definitions
#define AOGPIO_SOFT_OUT_VALUE_MASK   0xFFFFFFFF
#define AOGPIO_SOFT_OUT_VALUE_LSB    0
#define AOGPIO_SOFT_OUT_VALUE_WIDTH  0x00000020

#define AOGPIO_SOFT_OUT_VALUE_RST    0x0

__INLINE uint32_t rtc_pwrkey_soft_ctrl1__aogpio_soft_out_value__getf(void)
{
    uint32_t localVal = RTC_PWRKEY_SOFT_CTRL1_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void rtc_pwrkey_soft_ctrl1__aogpio_soft_out_value__setf(uint32_t aogpio_soft_out_value)
{
    ASSERT_ERR(((aogpio_soft_out_value << 0) & ~0xFFFFFFFF) == 0);
    RTC_PWRKEY_SOFT_CTRL1_REG = aogpio_soft_out_value << 0;
}

/**
 * @brief RTC_RCCAL_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00               ENABLE   0
 * </pre>
 */
#define RTC_RCCAL_EN_REG    (*(volatile uint32_t *)(0x40002070))
#define RTC_RCCAL_EN_ADDR   0x40002070
#define RTC_RCCAL_EN_OFFSET 0x00000070

__INLINE uint32_t rtc_rccal_en_get(void)
{
    return RTC_RCCAL_EN_REG;
}

__INLINE void rtc_rccal_en_set(uint32_t value)
{
    RTC_RCCAL_EN_REG = value;
}

// field definitions
#define ENABLE_BIT    0x00000001
#define ENABLE_POS    0

#define ENABLE_RST    0x0

__INLINE uint8_t rtc_rccal_en__enable__getf(void)
{
    uint32_t localVal = RTC_RCCAL_EN_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void rtc_rccal_en__enable__setf(uint8_t enable)
{
    ASSERT_ERR(((enable << 0) & ~0x00000001) == 0);
    RTC_RCCAL_EN_REG = enable << 0;
}

/**
 * @brief RTC_RCCAL_LFCFG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     20            LFDIV_WEN   0
 *  19:00                LFDIV   0x0
 * </pre>
 */
#define RTC_RCCAL_LFCFG_REG    (*(volatile uint32_t *)(0x40002074))
#define RTC_RCCAL_LFCFG_ADDR   0x40002074
#define RTC_RCCAL_LFCFG_OFFSET 0x00000074

__INLINE uint32_t rtc_rccal_lfcfg_get(void)
{
    return RTC_RCCAL_LFCFG_REG;
}

__INLINE void rtc_rccal_lfcfg_set(uint32_t value)
{
    RTC_RCCAL_LFCFG_REG = value;
}

// field definitions
#define LFDIV_WEN_BIT    0x00100000
#define LFDIV_WEN_POS    20
#define LFDIV_MASK       0x000FFFFF
#define LFDIV_LSB        0
#define LFDIV_WIDTH      0x00000014

#define LFDIV_WEN_RST    0x0
#define LFDIV_RST        0x0

__INLINE void rtc_rccal_lfcfg_pack(uint8_t lfdiv_wen, uint32_t lfdiv)
{
    ASSERT_ERR(((lfdiv_wen << 20) & ~0x00100000) == 0);
    ASSERT_ERR(((lfdiv << 0) & ~0x000FFFFF) == 0);
    RTC_RCCAL_LFCFG_REG =  (lfdiv_wen << 20) | (lfdiv << 0);
}

__INLINE void rtc_rccal_lfcfg_unpack(uint8_t* lfdiv_wen, uint32_t* lfdiv)
{
    uint32_t localVal = RTC_RCCAL_LFCFG_REG;

    *lfdiv_wen = (localVal & 0x00100000) >> 20;
    *lfdiv = (localVal & 0x000FFFFF) >> 0;
}

__INLINE uint8_t rtc_rccal_lfcfg__lfdiv_wen__getf(void)
{
    uint32_t localVal = RTC_RCCAL_LFCFG_REG;
    return ((localVal & 0x00100000) >> 20);
}

__INLINE void rtc_rccal_lfcfg__lfdiv_wen__setf(uint8_t lfdiv_wen)
{
    ASSERT_ERR(((lfdiv_wen << 20) & ~0x00100000) == 0);
    RTC_RCCAL_LFCFG_REG = (RTC_RCCAL_LFCFG_REG & ~0x00100000) | (lfdiv_wen << 20);
}

__INLINE uint32_t rtc_rccal_lfcfg__lfdiv__getf(void)
{
    uint32_t localVal = RTC_RCCAL_LFCFG_REG;
    return ((localVal & 0x000FFFFF) >> 0);
}

__INLINE void rtc_rccal_lfcfg__lfdiv__setf(uint32_t lfdiv)
{
    ASSERT_ERR(((lfdiv << 0) & ~0x000FFFFF) == 0);
    RTC_RCCAL_LFCFG_REG = (RTC_RCCAL_LFCFG_REG & ~0x000FFFFF) | (lfdiv << 0);
}

/**
 * @brief RTC_RCCAL_HFCFG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  27:00           HFCNT_LOAD   0x0
 * </pre>
 */
#define RTC_RCCAL_HFCFG_REG    (*(volatile uint32_t *)(0x40002078))
#define RTC_RCCAL_HFCFG_ADDR   0x40002078
#define RTC_RCCAL_HFCFG_OFFSET 0x00000078

__INLINE uint32_t rtc_rccal_hfcfg_get(void)
{
    return RTC_RCCAL_HFCFG_REG;
}

__INLINE void rtc_rccal_hfcfg_set(uint32_t value)
{
    RTC_RCCAL_HFCFG_REG = value;
}

// field definitions
#define HFCNT_LOAD_MASK   0x0FFFFFFF
#define HFCNT_LOAD_LSB    0
#define HFCNT_LOAD_WIDTH  0x0000001C

#define HFCNT_LOAD_RST    0x0

__INLINE uint32_t rtc_rccal_hfcfg__hfcnt_load__getf(void)
{
    uint32_t localVal = RTC_RCCAL_HFCFG_REG;
    ASSERT_ERR((localVal & ~0x0FFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void rtc_rccal_hfcfg__hfcnt_load__setf(uint32_t hfcnt_load)
{
    ASSERT_ERR(((hfcnt_load << 0) & ~0x0FFFFFFF) == 0);
    RTC_RCCAL_HFCFG_REG = hfcnt_load << 0;
}

/**
 * @brief RTC_RCCAL_LIM1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  14:00                 LIM1   0x0
 * </pre>
 */
#define RTC_RCCAL_LIM1_REG    (*(volatile uint32_t *)(0x4000207C))
#define RTC_RCCAL_LIM1_ADDR   0x4000207C
#define RTC_RCCAL_LIM1_OFFSET 0x0000007C

__INLINE uint32_t rtc_rccal_lim1_get(void)
{
    return RTC_RCCAL_LIM1_REG;
}

__INLINE void rtc_rccal_lim1_set(uint32_t value)
{
    RTC_RCCAL_LIM1_REG = value;
}

// field definitions
#define LIM1_MASK   0x00007FFF
#define LIM1_LSB    0
#define LIM1_WIDTH  0x0000000F

#define LIM1_RST    0x0

__INLINE uint16_t rtc_rccal_lim1__lim1__getf(void)
{
    uint32_t localVal = RTC_RCCAL_LIM1_REG;
    ASSERT_ERR((localVal & ~0x00007FFF) == 0);
    return (localVal >> 0);
}

__INLINE void rtc_rccal_lim1__lim1__setf(uint16_t lim1)
{
    ASSERT_ERR(((lim1 << 0) & ~0x00007FFF) == 0);
    RTC_RCCAL_LIM1_REG = lim1 << 0;
}

/**
 * @brief RTC_RCCAL_LIM2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  17:00                 LIM2   0x0
 * </pre>
 */
#define RTC_RCCAL_LIM2_REG    (*(volatile uint32_t *)(0x40002080))
#define RTC_RCCAL_LIM2_ADDR   0x40002080
#define RTC_RCCAL_LIM2_OFFSET 0x00000080

__INLINE uint32_t rtc_rccal_lim2_get(void)
{
    return RTC_RCCAL_LIM2_REG;
}

__INLINE void rtc_rccal_lim2_set(uint32_t value)
{
    RTC_RCCAL_LIM2_REG = value;
}

// field definitions
#define LIM2_MASK   0x0003FFFF
#define LIM2_LSB    0
#define LIM2_WIDTH  0x00000012

#define LIM2_RST    0x0

__INLINE uint32_t rtc_rccal_lim2__lim2__getf(void)
{
    uint32_t localVal = RTC_RCCAL_LIM2_REG;
    ASSERT_ERR((localVal & ~0x0003FFFF) == 0);
    return (localVal >> 0);
}

__INLINE void rtc_rccal_lim2__lim2__setf(uint32_t lim2)
{
    ASSERT_ERR(((lim2 << 0) & ~0x0003FFFF) == 0);
    RTC_RCCAL_LIM2_REG = lim2 << 0;
}

/**
 * @brief RTC_RCCAL_ADJ_CFG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31         FREQ_ADJ_INV   0
 *  29:16      FREQ_ADJ_OFFSET   0x0
 *     15      FREQ_ADJ_HW_CLR   0
 *     14      FREQ_ADJ_SOFTEN   0
 *  13:00        FREQ_ADJ_SOFT   0x0
 * </pre>
 */
#define RTC_RCCAL_ADJ_CFG_REG    (*(volatile uint32_t *)(0x40002084))
#define RTC_RCCAL_ADJ_CFG_ADDR   0x40002084
#define RTC_RCCAL_ADJ_CFG_OFFSET 0x00000084

__INLINE uint32_t rtc_rccal_adj_cfg_get(void)
{
    return RTC_RCCAL_ADJ_CFG_REG;
}

__INLINE void rtc_rccal_adj_cfg_set(uint32_t value)
{
    RTC_RCCAL_ADJ_CFG_REG = value;
}

// field definitions
#define FREQ_ADJ_INV_BIT       0x80000000
#define FREQ_ADJ_INV_POS       31
#define FREQ_ADJ_OFFSET_MASK   0x3FFF0000
#define FREQ_ADJ_OFFSET_LSB    16
#define FREQ_ADJ_OFFSET_WIDTH  0x0000000E
#define FREQ_ADJ_HW_CLR_BIT    0x00008000
#define FREQ_ADJ_HW_CLR_POS    15
#define FREQ_ADJ_SOFTEN_BIT    0x00004000
#define FREQ_ADJ_SOFTEN_POS    14
#define FREQ_ADJ_SOFT_MASK     0x00003FFF
#define FREQ_ADJ_SOFT_LSB      0
#define FREQ_ADJ_SOFT_WIDTH    0x0000000E

#define FREQ_ADJ_INV_RST       0x0
#define FREQ_ADJ_OFFSET_RST    0x0
#define FREQ_ADJ_HW_CLR_RST    0x0
#define FREQ_ADJ_SOFTEN_RST    0x0
#define FREQ_ADJ_SOFT_RST      0x0

__INLINE void rtc_rccal_adj_cfg_pack(uint8_t freq_adj_inv, uint16_t freq_adj_offset, uint8_t freq_adj_hw_clr, uint8_t freq_adj_soften, uint16_t freq_adj_soft)
{
    ASSERT_ERR(((freq_adj_inv << 31) & ~0x80000000) == 0);
    ASSERT_ERR(((freq_adj_offset << 16) & ~0x3FFF0000) == 0);
    ASSERT_ERR(((freq_adj_hw_clr << 15) & ~0x00008000) == 0);
    ASSERT_ERR(((freq_adj_soften << 14) & ~0x00004000) == 0);
    ASSERT_ERR(((freq_adj_soft << 0) & ~0x00003FFF) == 0);
    RTC_RCCAL_ADJ_CFG_REG =  (freq_adj_inv << 31) | (freq_adj_offset << 16) | (freq_adj_hw_clr << 15) | (freq_adj_soften << 14) | (freq_adj_soft << 0);
}

__INLINE void rtc_rccal_adj_cfg_unpack(uint8_t* freq_adj_inv, uint16_t* freq_adj_offset, uint8_t* freq_adj_hw_clr, uint8_t* freq_adj_soften, uint16_t* freq_adj_soft)
{
    uint32_t localVal = RTC_RCCAL_ADJ_CFG_REG;

    *freq_adj_inv = (localVal & 0x80000000) >> 31;
    *freq_adj_offset = (localVal & 0x3FFF0000) >> 16;
    *freq_adj_hw_clr = (localVal & 0x00008000) >> 15;
    *freq_adj_soften = (localVal & 0x00004000) >> 14;
    *freq_adj_soft = (localVal & 0x00003FFF) >> 0;
}

__INLINE uint8_t rtc_rccal_adj_cfg__freq_adj_inv__getf(void)
{
    uint32_t localVal = RTC_RCCAL_ADJ_CFG_REG;
    return ((localVal & 0x80000000) >> 31);
}

__INLINE void rtc_rccal_adj_cfg__freq_adj_inv__setf(uint8_t freq_adj_inv)
{
    ASSERT_ERR(((freq_adj_inv << 31) & ~0x80000000) == 0);
    RTC_RCCAL_ADJ_CFG_REG = (RTC_RCCAL_ADJ_CFG_REG & ~0x80000000) | (freq_adj_inv << 31);
}

__INLINE uint16_t rtc_rccal_adj_cfg__freq_adj_offset__getf(void)
{
    uint32_t localVal = RTC_RCCAL_ADJ_CFG_REG;
    return ((localVal & 0x3FFF0000) >> 16);
}

__INLINE void rtc_rccal_adj_cfg__freq_adj_offset__setf(uint16_t freq_adj_offset)
{
    ASSERT_ERR(((freq_adj_offset << 16) & ~0x3FFF0000) == 0);
    RTC_RCCAL_ADJ_CFG_REG = (RTC_RCCAL_ADJ_CFG_REG & ~0x3FFF0000) | (freq_adj_offset << 16);
}

__INLINE uint8_t rtc_rccal_adj_cfg__freq_adj_hw_clr__getf(void)
{
    uint32_t localVal = RTC_RCCAL_ADJ_CFG_REG;
    return ((localVal & 0x00008000) >> 15);
}

__INLINE void rtc_rccal_adj_cfg__freq_adj_hw_clr__setf(uint8_t freq_adj_hw_clr)
{
    ASSERT_ERR(((freq_adj_hw_clr << 15) & ~0x00008000) == 0);
    RTC_RCCAL_ADJ_CFG_REG = (RTC_RCCAL_ADJ_CFG_REG & ~0x00008000) | (freq_adj_hw_clr << 15);
}

__INLINE uint8_t rtc_rccal_adj_cfg__freq_adj_soften__getf(void)
{
    uint32_t localVal = RTC_RCCAL_ADJ_CFG_REG;
    return ((localVal & 0x00004000) >> 14);
}

__INLINE void rtc_rccal_adj_cfg__freq_adj_soften__setf(uint8_t freq_adj_soften)
{
    ASSERT_ERR(((freq_adj_soften << 14) & ~0x00004000) == 0);
    RTC_RCCAL_ADJ_CFG_REG = (RTC_RCCAL_ADJ_CFG_REG & ~0x00004000) | (freq_adj_soften << 14);
}

__INLINE uint16_t rtc_rccal_adj_cfg__freq_adj_soft__getf(void)
{
    uint32_t localVal = RTC_RCCAL_ADJ_CFG_REG;
    return ((localVal & 0x00003FFF) >> 0);
}

__INLINE void rtc_rccal_adj_cfg__freq_adj_soft__setf(uint16_t freq_adj_soft)
{
    ASSERT_ERR(((freq_adj_soft << 0) & ~0x00003FFF) == 0);
    RTC_RCCAL_ADJ_CFG_REG = (RTC_RCCAL_ADJ_CFG_REG & ~0x00003FFF) | (freq_adj_soft << 0);
}

/**
 * @brief RTC_RCCAL_ADJ_STEP register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  13:08        ADJ_STEP_LIM2   0x0
 *  05:00        ADJ_STEP_LIM1   0x0
 * </pre>
 */
#define RTC_RCCAL_ADJ_STEP_REG    (*(volatile uint32_t *)(0x40002088))
#define RTC_RCCAL_ADJ_STEP_ADDR   0x40002088
#define RTC_RCCAL_ADJ_STEP_OFFSET 0x00000088

__INLINE uint32_t rtc_rccal_adj_step_get(void)
{
    return RTC_RCCAL_ADJ_STEP_REG;
}

__INLINE void rtc_rccal_adj_step_set(uint32_t value)
{
    RTC_RCCAL_ADJ_STEP_REG = value;
}

// field definitions
#define ADJ_STEP_LIM2_MASK   0x00003F00
#define ADJ_STEP_LIM2_LSB    8
#define ADJ_STEP_LIM2_WIDTH  0x00000006
#define ADJ_STEP_LIM1_MASK   0x0000003F
#define ADJ_STEP_LIM1_LSB    0
#define ADJ_STEP_LIM1_WIDTH  0x00000006

#define ADJ_STEP_LIM2_RST    0x0
#define ADJ_STEP_LIM1_RST    0x0

__INLINE void rtc_rccal_adj_step_pack(uint8_t adj_step_lim2, uint8_t adj_step_lim1)
{
    ASSERT_ERR(((adj_step_lim2 << 8) & ~0x00003F00) == 0);
    ASSERT_ERR(((adj_step_lim1 << 0) & ~0x0000003F) == 0);
    RTC_RCCAL_ADJ_STEP_REG =  (adj_step_lim2 << 8) | (adj_step_lim1 << 0);
}

__INLINE void rtc_rccal_adj_step_unpack(uint8_t* adj_step_lim2, uint8_t* adj_step_lim1)
{
    uint32_t localVal = RTC_RCCAL_ADJ_STEP_REG;

    *adj_step_lim2 = (localVal & 0x00003F00) >> 8;
    *adj_step_lim1 = (localVal & 0x0000003F) >> 0;
}

__INLINE uint8_t rtc_rccal_adj_step__adj_step_lim2__getf(void)
{
    uint32_t localVal = RTC_RCCAL_ADJ_STEP_REG;
    return ((localVal & 0x00003F00) >> 8);
}

__INLINE void rtc_rccal_adj_step__adj_step_lim2__setf(uint8_t adj_step_lim2)
{
    ASSERT_ERR(((adj_step_lim2 << 8) & ~0x00003F00) == 0);
    RTC_RCCAL_ADJ_STEP_REG = (RTC_RCCAL_ADJ_STEP_REG & ~0x00003F00) | (adj_step_lim2 << 8);
}

__INLINE uint8_t rtc_rccal_adj_step__adj_step_lim1__getf(void)
{
    uint32_t localVal = RTC_RCCAL_ADJ_STEP_REG;
    return ((localVal & 0x0000003F) >> 0);
}

__INLINE void rtc_rccal_adj_step__adj_step_lim1__setf(uint8_t adj_step_lim1)
{
    ASSERT_ERR(((adj_step_lim1 << 0) & ~0x0000003F) == 0);
    RTC_RCCAL_ADJ_STEP_REG = (RTC_RCCAL_ADJ_STEP_REG & ~0x0000003F) | (adj_step_lim1 << 0);
}

/**
 * @brief RTC_RCCAL_HFCNT_VAL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31        HFCNT_DIR_VAL   0
 *  27:00            HFCNT_VAL   0x0
 * </pre>
 */
#define RTC_RCCAL_HFCNT_VAL_REG    (*(volatile uint32_t *)(0x4000208C))
#define RTC_RCCAL_HFCNT_VAL_ADDR   0x4000208C
#define RTC_RCCAL_HFCNT_VAL_OFFSET 0x0000008C

__INLINE uint32_t rtc_rccal_hfcnt_val_get(void)
{
    return RTC_RCCAL_HFCNT_VAL_REG;
}

__INLINE void rtc_rccal_hfcnt_val_set(uint32_t value)
{
    RTC_RCCAL_HFCNT_VAL_REG = value;
}

// field definitions
#define HFCNT_DIR_VAL_BIT    0x80000000
#define HFCNT_DIR_VAL_POS    31
#define HFCNT_VAL_MASK       0x0FFFFFFF
#define HFCNT_VAL_LSB        0
#define HFCNT_VAL_WIDTH      0x0000001C

#define HFCNT_DIR_VAL_RST    0x0
#define HFCNT_VAL_RST        0x0

__INLINE void rtc_rccal_hfcnt_val_pack(uint8_t hfcnt_dir_val, uint32_t hfcnt_val)
{
    ASSERT_ERR(((hfcnt_dir_val << 31) & ~0x80000000) == 0);
    ASSERT_ERR(((hfcnt_val << 0) & ~0x0FFFFFFF) == 0);
    RTC_RCCAL_HFCNT_VAL_REG =  (hfcnt_dir_val << 31) | (hfcnt_val << 0);
}

__INLINE void rtc_rccal_hfcnt_val_unpack(uint8_t* hfcnt_dir_val, uint32_t* hfcnt_val)
{
    uint32_t localVal = RTC_RCCAL_HFCNT_VAL_REG;

    *hfcnt_dir_val = (localVal & 0x80000000) >> 31;
    *hfcnt_val = (localVal & 0x0FFFFFFF) >> 0;
}

__INLINE uint8_t rtc_rccal_hfcnt_val__hfcnt_dir_val__getf(void)
{
    uint32_t localVal = RTC_RCCAL_HFCNT_VAL_REG;
    return ((localVal & 0x80000000) >> 31);
}

__INLINE void rtc_rccal_hfcnt_val__hfcnt_dir_val__setf(uint8_t hfcnt_dir_val)
{
    ASSERT_ERR(((hfcnt_dir_val << 31) & ~0x80000000) == 0);
    RTC_RCCAL_HFCNT_VAL_REG = (RTC_RCCAL_HFCNT_VAL_REG & ~0x80000000) | (hfcnt_dir_val << 31);
}

__INLINE uint32_t rtc_rccal_hfcnt_val__hfcnt_val__getf(void)
{
    uint32_t localVal = RTC_RCCAL_HFCNT_VAL_REG;
    return ((localVal & 0x0FFFFFFF) >> 0);
}

__INLINE void rtc_rccal_hfcnt_val__hfcnt_val__setf(uint32_t hfcnt_val)
{
    ASSERT_ERR(((hfcnt_val << 0) & ~0x0FFFFFFF) == 0);
    RTC_RCCAL_HFCNT_VAL_REG = (RTC_RCCAL_HFCNT_VAL_REG & ~0x0FFFFFFF) | (hfcnt_val << 0);
}

/**
 * @brief RTC_RCCAL_ADJ_VAL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  13:00               RC_ADJ   0x0
 * </pre>
 */
#define RTC_RCCAL_ADJ_VAL_REG    (*(volatile uint32_t *)(0x40002090))
#define RTC_RCCAL_ADJ_VAL_ADDR   0x40002090
#define RTC_RCCAL_ADJ_VAL_OFFSET 0x00000090

__INLINE uint32_t rtc_rccal_adj_val_get(void)
{
    return RTC_RCCAL_ADJ_VAL_REG;
}

__INLINE void rtc_rccal_adj_val_set(uint32_t value)
{
    RTC_RCCAL_ADJ_VAL_REG = value;
}

// field definitions
#define RC_ADJ_MASK   0x00003FFF
#define RC_ADJ_LSB    0
#define RC_ADJ_WIDTH  0x0000000E

#define RC_ADJ_RST    0x0

__INLINE uint16_t rtc_rccal_adj_val__rc_adj__getf(void)
{
    uint32_t localVal = RTC_RCCAL_ADJ_VAL_REG;
    ASSERT_ERR((localVal & ~0x00003FFF) == 0);
    return (localVal >> 0);
}

__INLINE void rtc_rccal_adj_val__rc_adj__setf(uint16_t rc_adj)
{
    ASSERT_ERR(((rc_adj << 0) & ~0x00003FFF) == 0);
    RTC_RCCAL_ADJ_VAL_REG = rc_adj << 0;
}

/**
 * @brief RTC_RCCAL_STATUS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     03           LFCLK_MISS   0
 *     02          LFCLK_ERROR   0
 *     01           LFCLK_WARN   0
 *     00           LFCLK_GOOD   0
 * </pre>
 */
#define RTC_RCCAL_STATUS_REG    (*(volatile uint32_t *)(0x40002094))
#define RTC_RCCAL_STATUS_ADDR   0x40002094
#define RTC_RCCAL_STATUS_OFFSET 0x00000094

__INLINE uint32_t rtc_rccal_status_get(void)
{
    return RTC_RCCAL_STATUS_REG;
}

__INLINE void rtc_rccal_status_set(uint32_t value)
{
    RTC_RCCAL_STATUS_REG = value;
}

// field definitions
#define LFCLK_MISS_BIT     0x00000008
#define LFCLK_MISS_POS     3
#define LFCLK_ERROR_BIT    0x00000004
#define LFCLK_ERROR_POS    2
#define LFCLK_WARN_BIT     0x00000002
#define LFCLK_WARN_POS     1
#define LFCLK_GOOD_BIT     0x00000001
#define LFCLK_GOOD_POS     0

#define LFCLK_MISS_RST     0x0
#define LFCLK_ERROR_RST    0x0
#define LFCLK_WARN_RST     0x0
#define LFCLK_GOOD_RST     0x0

__INLINE void rtc_rccal_status_pack(uint8_t lfclk_miss, uint8_t lfclk_error, uint8_t lfclk_warn, uint8_t lfclk_good)
{
    ASSERT_ERR(((lfclk_miss << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((lfclk_error << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((lfclk_warn << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((lfclk_good << 0) & ~0x00000001) == 0);
    RTC_RCCAL_STATUS_REG =  (lfclk_miss << 3) | (lfclk_error << 2) | (lfclk_warn << 1) | (lfclk_good << 0);
}

__INLINE void rtc_rccal_status_unpack(uint8_t* lfclk_miss, uint8_t* lfclk_error, uint8_t* lfclk_warn, uint8_t* lfclk_good)
{
    uint32_t localVal = RTC_RCCAL_STATUS_REG;

    *lfclk_miss = (localVal & 0x00000008) >> 3;
    *lfclk_error = (localVal & 0x00000004) >> 2;
    *lfclk_warn = (localVal & 0x00000002) >> 1;
    *lfclk_good = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t rtc_rccal_status__lfclk_miss__getf(void)
{
    uint32_t localVal = RTC_RCCAL_STATUS_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void rtc_rccal_status__lfclk_miss__setf(uint8_t lfclk_miss)
{
    ASSERT_ERR(((lfclk_miss << 3) & ~0x00000008) == 0);
    RTC_RCCAL_STATUS_REG = (RTC_RCCAL_STATUS_REG & ~0x00000008) | (lfclk_miss << 3);
}

__INLINE uint8_t rtc_rccal_status__lfclk_error__getf(void)
{
    uint32_t localVal = RTC_RCCAL_STATUS_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void rtc_rccal_status__lfclk_error__setf(uint8_t lfclk_error)
{
    ASSERT_ERR(((lfclk_error << 2) & ~0x00000004) == 0);
    RTC_RCCAL_STATUS_REG = (RTC_RCCAL_STATUS_REG & ~0x00000004) | (lfclk_error << 2);
}

__INLINE uint8_t rtc_rccal_status__lfclk_warn__getf(void)
{
    uint32_t localVal = RTC_RCCAL_STATUS_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void rtc_rccal_status__lfclk_warn__setf(uint8_t lfclk_warn)
{
    ASSERT_ERR(((lfclk_warn << 1) & ~0x00000002) == 0);
    RTC_RCCAL_STATUS_REG = (RTC_RCCAL_STATUS_REG & ~0x00000002) | (lfclk_warn << 1);
}

__INLINE uint8_t rtc_rccal_status__lfclk_good__getf(void)
{
    uint32_t localVal = RTC_RCCAL_STATUS_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void rtc_rccal_status__lfclk_good__setf(uint8_t lfclk_good)
{
    ASSERT_ERR(((lfclk_good << 0) & ~0x00000001) == 0);
    RTC_RCCAL_STATUS_REG = (RTC_RCCAL_STATUS_REG & ~0x00000001) | (lfclk_good << 0);
}

/**
 * @brief RTC_RCCAL_INTEN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     01          RC_ERROR_EN   0
 *     00          RC_EVENT_EN   0
 * </pre>
 */
#define RTC_RCCAL_INTEN_REG    (*(volatile uint32_t *)(0x40002098))
#define RTC_RCCAL_INTEN_ADDR   0x40002098
#define RTC_RCCAL_INTEN_OFFSET 0x00000098

__INLINE uint32_t rtc_rccal_inten_get(void)
{
    return RTC_RCCAL_INTEN_REG;
}

__INLINE void rtc_rccal_inten_set(uint32_t value)
{
    RTC_RCCAL_INTEN_REG = value;
}

// field definitions
#define RC_ERROR_EN_BIT    0x00000002
#define RC_ERROR_EN_POS    1
#define RC_EVENT_EN_BIT    0x00000001
#define RC_EVENT_EN_POS    0

#define RC_ERROR_EN_RST    0x0
#define RC_EVENT_EN_RST    0x0

__INLINE void rtc_rccal_inten_pack(uint8_t rc_error_en, uint8_t rc_event_en)
{
    ASSERT_ERR(((rc_error_en << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((rc_event_en << 0) & ~0x00000001) == 0);
    RTC_RCCAL_INTEN_REG =  (rc_error_en << 1) | (rc_event_en << 0);
}

__INLINE void rtc_rccal_inten_unpack(uint8_t* rc_error_en, uint8_t* rc_event_en)
{
    uint32_t localVal = RTC_RCCAL_INTEN_REG;

    *rc_error_en = (localVal & 0x00000002) >> 1;
    *rc_event_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t rtc_rccal_inten__rc_error_en__getf(void)
{
    uint32_t localVal = RTC_RCCAL_INTEN_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void rtc_rccal_inten__rc_error_en__setf(uint8_t rc_error_en)
{
    ASSERT_ERR(((rc_error_en << 1) & ~0x00000002) == 0);
    RTC_RCCAL_INTEN_REG = (RTC_RCCAL_INTEN_REG & ~0x00000002) | (rc_error_en << 1);
}

__INLINE uint8_t rtc_rccal_inten__rc_event_en__getf(void)
{
    uint32_t localVal = RTC_RCCAL_INTEN_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void rtc_rccal_inten__rc_event_en__setf(uint8_t rc_event_en)
{
    ASSERT_ERR(((rc_event_en << 0) & ~0x00000001) == 0);
    RTC_RCCAL_INTEN_REG = (RTC_RCCAL_INTEN_REG & ~0x00000001) | (rc_event_en << 0);
}

/**
 * @brief RTC_RCCAL_INTSTA register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     01             RC_ERROR   0
 *     00             RC_EVENT   0
 * </pre>
 */
#define RTC_RCCAL_INTSTA_REG    (*(volatile uint32_t *)(0x4000209C))
#define RTC_RCCAL_INTSTA_ADDR   0x4000209C
#define RTC_RCCAL_INTSTA_OFFSET 0x0000009C

__INLINE uint32_t rtc_rccal_intsta_get(void)
{
    return RTC_RCCAL_INTSTA_REG;
}

__INLINE void rtc_rccal_intsta_set(uint32_t value)
{
    RTC_RCCAL_INTSTA_REG = value;
}

// field definitions
#define RC_ERROR_BIT    0x00000002
#define RC_ERROR_POS    1
#define RC_EVENT_BIT    0x00000001
#define RC_EVENT_POS    0

#define RC_ERROR_RST    0x0
#define RC_EVENT_RST    0x0

__INLINE void rtc_rccal_intsta_pack(uint8_t rc_error, uint8_t rc_event)
{
    ASSERT_ERR(((rc_error << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((rc_event << 0) & ~0x00000001) == 0);
    RTC_RCCAL_INTSTA_REG =  (rc_error << 1) | (rc_event << 0);
}

__INLINE void rtc_rccal_intsta_unpack(uint8_t* rc_error, uint8_t* rc_event)
{
    uint32_t localVal = RTC_RCCAL_INTSTA_REG;

    *rc_error = (localVal & 0x00000002) >> 1;
    *rc_event = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t rtc_rccal_intsta__rc_error__getf(void)
{
    uint32_t localVal = RTC_RCCAL_INTSTA_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void rtc_rccal_intsta__rc_error__setf(uint8_t rc_error)
{
    ASSERT_ERR(((rc_error << 1) & ~0x00000002) == 0);
    RTC_RCCAL_INTSTA_REG = (RTC_RCCAL_INTSTA_REG & ~0x00000002) | (rc_error << 1);
}

__INLINE uint8_t rtc_rccal_intsta__rc_event__getf(void)
{
    uint32_t localVal = RTC_RCCAL_INTSTA_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void rtc_rccal_intsta__rc_event__setf(uint8_t rc_event)
{
    ASSERT_ERR(((rc_event << 0) & ~0x00000001) == 0);
    RTC_RCCAL_INTSTA_REG = (RTC_RCCAL_INTSTA_REG & ~0x00000001) | (rc_event << 0);
}

/**
 * @brief RTC_RCCAL_INTRAW register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     01         RC_ERROR_RAW   0
 *     00         RC_EVENT_RAW   0
 * </pre>
 */
#define RTC_RCCAL_INTRAW_REG    (*(volatile uint32_t *)(0x400020A0))
#define RTC_RCCAL_INTRAW_ADDR   0x400020A0
#define RTC_RCCAL_INTRAW_OFFSET 0x000000A0

__INLINE uint32_t rtc_rccal_intraw_get(void)
{
    return RTC_RCCAL_INTRAW_REG;
}

// field definitions
#define RC_ERROR_RAW_BIT    0x00000002
#define RC_ERROR_RAW_POS    1
#define RC_EVENT_RAW_BIT    0x00000001
#define RC_EVENT_RAW_POS    0

#define RC_ERROR_RAW_RST    0x0
#define RC_EVENT_RAW_RST    0x0

__INLINE void rtc_rccal_intraw_unpack(uint8_t* rc_error_raw, uint8_t* rc_event_raw)
{
    uint32_t localVal = RTC_RCCAL_INTRAW_REG;

    *rc_error_raw = (localVal & 0x00000002) >> 1;
    *rc_event_raw = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t rtc_rccal_intraw__rc_error_raw__getf(void)
{
    uint32_t localVal = RTC_RCCAL_INTRAW_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t rtc_rccal_intraw__rc_event_raw__getf(void)
{
    uint32_t localVal = RTC_RCCAL_INTRAW_REG;
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief RTC_PWRKEY_CTRL3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24        powkey_edge_h   0x0
 *  23:16          powkey_en_h   0x0
 *  15:08   aogpio_soft_out_en_h   0x0
 *  07:00   aogpio_soft_out_value_h   0x0
 * </pre>
 */
#define RTC_PWRKEY_CTRL3_REG    (*(volatile uint32_t *)(0x400020A4))
#define RTC_PWRKEY_CTRL3_ADDR   0x400020A4
#define RTC_PWRKEY_CTRL3_OFFSET 0x000000A4

__INLINE uint32_t rtc_pwrkey_ctrl3_get(void)
{
    return RTC_PWRKEY_CTRL3_REG;
}

__INLINE void rtc_pwrkey_ctrl3_set(uint32_t value)
{
    RTC_PWRKEY_CTRL3_REG = value;
}

// field definitions
#define POWKEY_EDGE_H_MASK             0xFF000000
#define POWKEY_EDGE_H_LSB              24
#define POWKEY_EDGE_H_WIDTH            0x00000008
#define POWKEY_EN_H_MASK               0x00FF0000
#define POWKEY_EN_H_LSB                16
#define POWKEY_EN_H_WIDTH              0x00000008
#define AOGPIO_SOFT_OUT_EN_H_MASK      0x0000FF00
#define AOGPIO_SOFT_OUT_EN_H_LSB       8
#define AOGPIO_SOFT_OUT_EN_H_WIDTH     0x00000008
#define AOGPIO_SOFT_OUT_VALUE_H_MASK   0x000000FF
#define AOGPIO_SOFT_OUT_VALUE_H_LSB    0
#define AOGPIO_SOFT_OUT_VALUE_H_WIDTH  0x00000008

#define POWKEY_EDGE_H_RST              0x0
#define POWKEY_EN_H_RST                0x0
#define AOGPIO_SOFT_OUT_EN_H_RST       0x0
#define AOGPIO_SOFT_OUT_VALUE_H_RST    0x0

__INLINE void rtc_pwrkey_ctrl3_pack(uint8_t powkey_edge_h, uint8_t powkey_en_h, uint8_t aogpio_soft_out_en_h, uint8_t aogpio_soft_out_value_h)
{
    ASSERT_ERR(((powkey_edge_h << 24) & ~0xFF000000) == 0);
    ASSERT_ERR(((powkey_en_h << 16) & ~0x00FF0000) == 0);
    ASSERT_ERR(((aogpio_soft_out_en_h << 8) & ~0x0000FF00) == 0);
    ASSERT_ERR(((aogpio_soft_out_value_h << 0) & ~0x000000FF) == 0);
    RTC_PWRKEY_CTRL3_REG =  (powkey_edge_h << 24) | (powkey_en_h << 16) | (aogpio_soft_out_en_h << 8) | (aogpio_soft_out_value_h << 0);
}

__INLINE void rtc_pwrkey_ctrl3_unpack(uint8_t* powkey_edge_h, uint8_t* powkey_en_h, uint8_t* aogpio_soft_out_en_h, uint8_t* aogpio_soft_out_value_h)
{
    uint32_t localVal = RTC_PWRKEY_CTRL3_REG;

    *powkey_edge_h = (localVal & 0xFF000000) >> 24;
    *powkey_en_h = (localVal & 0x00FF0000) >> 16;
    *aogpio_soft_out_en_h = (localVal & 0x0000FF00) >> 8;
    *aogpio_soft_out_value_h = (localVal & 0x000000FF) >> 0;
}

__INLINE uint8_t rtc_pwrkey_ctrl3__powkey_edge_h__getf(void)
{
    uint32_t localVal = RTC_PWRKEY_CTRL3_REG;
    return ((localVal & 0xFF000000) >> 24);
}

__INLINE void rtc_pwrkey_ctrl3__powkey_edge_h__setf(uint8_t powkey_edge_h)
{
    ASSERT_ERR(((powkey_edge_h << 24) & ~0xFF000000) == 0);
    RTC_PWRKEY_CTRL3_REG = (RTC_PWRKEY_CTRL3_REG & ~0xFF000000) | (powkey_edge_h << 24);
}

__INLINE uint8_t rtc_pwrkey_ctrl3__powkey_en_h__getf(void)
{
    uint32_t localVal = RTC_PWRKEY_CTRL3_REG;
    return ((localVal & 0x00FF0000) >> 16);
}

__INLINE void rtc_pwrkey_ctrl3__powkey_en_h__setf(uint8_t powkey_en_h)
{
    ASSERT_ERR(((powkey_en_h << 16) & ~0x00FF0000) == 0);
    RTC_PWRKEY_CTRL3_REG = (RTC_PWRKEY_CTRL3_REG & ~0x00FF0000) | (powkey_en_h << 16);
}

__INLINE uint8_t rtc_pwrkey_ctrl3__aogpio_soft_out_en_h__getf(void)
{
    uint32_t localVal = RTC_PWRKEY_CTRL3_REG;
    return ((localVal & 0x0000FF00) >> 8);
}

__INLINE void rtc_pwrkey_ctrl3__aogpio_soft_out_en_h__setf(uint8_t aogpio_soft_out_en_h)
{
    ASSERT_ERR(((aogpio_soft_out_en_h << 8) & ~0x0000FF00) == 0);
    RTC_PWRKEY_CTRL3_REG = (RTC_PWRKEY_CTRL3_REG & ~0x0000FF00) | (aogpio_soft_out_en_h << 8);
}

__INLINE uint8_t rtc_pwrkey_ctrl3__aogpio_soft_out_value_h__getf(void)
{
    uint32_t localVal = RTC_PWRKEY_CTRL3_REG;
    return ((localVal & 0x000000FF) >> 0);
}

__INLINE void rtc_pwrkey_ctrl3__aogpio_soft_out_value_h__setf(uint8_t aogpio_soft_out_value_h)
{
    ASSERT_ERR(((aogpio_soft_out_value_h << 0) & ~0x000000FF) == 0);
    RTC_PWRKEY_CTRL3_REG = (RTC_PWRKEY_CTRL3_REG & ~0x000000FF) | (aogpio_soft_out_value_h << 0);
}


#endif // _xl_REG_RTC_H_

