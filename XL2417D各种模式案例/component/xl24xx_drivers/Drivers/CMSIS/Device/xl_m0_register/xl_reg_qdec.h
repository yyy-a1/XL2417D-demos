#ifndef _xl_REG_QDEC_H_
#define _xl_REG_QDEC_H_

#include <stdint.h>
#include "xl_reg_offset.h"

#define xl_REG_QDEC_BASE_ADDR 0x40016000

#define xl_REG_QDEC_DECODING_MASK 0x0000003F

/**
 * @brief QDEC_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     06         DB_FILTER_EN   0
 *     05   SINGLE_SAMPLE_RST_EN   0
 *     04          AUTO_CLR_EN   0
 *     03             SOFT_CLR   0
 *     02             SOFT_RST   0
 *     01           QDEC_START   0
 *     00              QDEC_EN   0
 * </pre>
 */
#define QDEC_CTL_REG    (*(volatile uint32_t *)(0x40016000))
#define QDEC_CTL_ADDR   0x40016000
#define QDEC_CTL_OFFSET 0x00000000

__INLINE uint32_t qdec_ctl_get(void)
{
    return QDEC_CTL_REG;
}

__INLINE void qdec_ctl_set(uint32_t value)
{
    QDEC_CTL_REG = value;
}

// field definitions
#define DB_FILTER_EN_BIT            0x00000040
#define DB_FILTER_EN_POS            6
#define SINGLE_SAMPLE_RST_EN_BIT    0x00000020
#define SINGLE_SAMPLE_RST_EN_POS    5
#define AUTO_CLR_EN_BIT             0x00000010
#define AUTO_CLR_EN_POS             4
#define SOFT_CLR_BIT                0x00000008
#define SOFT_CLR_POS                3
#define SOFT_RST_BIT                0x00000004
#define SOFT_RST_POS                2
#define QDEC_START_BIT              0x00000002
#define QDEC_START_POS              1
#define QDEC_EN_BIT                 0x00000001
#define QDEC_EN_POS                 0

#define DB_FILTER_EN_RST            0x0
#define SINGLE_SAMPLE_RST_EN_RST    0x0
#define AUTO_CLR_EN_RST             0x0
#define SOFT_CLR_RST                0x0
#define SOFT_RST_RST                0x0
#define QDEC_START_RST              0x0
#define QDEC_EN_RST                 0x0

__INLINE void qdec_ctl_pack(uint8_t db_filter_en, uint8_t single_sample_rst_en, uint8_t auto_clr_en, uint8_t soft_clr, uint8_t soft_rst, uint8_t qdec_start, uint8_t qdec_en)
{
    ASSERT_ERR(((db_filter_en << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((single_sample_rst_en << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((auto_clr_en << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((soft_clr << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((soft_rst << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((qdec_start << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((qdec_en << 0) & ~0x00000001) == 0);
    QDEC_CTL_REG =  (db_filter_en << 6) | (single_sample_rst_en << 5) | (auto_clr_en << 4) | (soft_clr << 3) | (soft_rst << 2) | (qdec_start << 1) | (qdec_en << 0);
}

__INLINE void qdec_ctl_unpack(uint8_t* db_filter_en, uint8_t* single_sample_rst_en, uint8_t* auto_clr_en, uint8_t* soft_clr, uint8_t* soft_rst, uint8_t* qdec_start, uint8_t* qdec_en)
{
    uint32_t localVal = QDEC_CTL_REG;

    *db_filter_en = (localVal & 0x00000040) >> 6;
    *single_sample_rst_en = (localVal & 0x00000020) >> 5;
    *auto_clr_en = (localVal & 0x00000010) >> 4;
    *soft_clr = (localVal & 0x00000008) >> 3;
    *soft_rst = (localVal & 0x00000004) >> 2;
    *qdec_start = (localVal & 0x00000002) >> 1;
    *qdec_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t qdec_ctl__db_filter_en__getf(void)
{
    uint32_t localVal = QDEC_CTL_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void qdec_ctl__db_filter_en__setf(uint8_t db_filter_en)
{
    ASSERT_ERR(((db_filter_en << 6) & ~0x00000040) == 0);
    QDEC_CTL_REG = (QDEC_CTL_REG & ~0x00000040) | (db_filter_en << 6);
}

__INLINE uint8_t qdec_ctl__single_sample_rst_en__getf(void)
{
    uint32_t localVal = QDEC_CTL_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void qdec_ctl__single_sample_rst_en__setf(uint8_t single_sample_rst_en)
{
    ASSERT_ERR(((single_sample_rst_en << 5) & ~0x00000020) == 0);
    QDEC_CTL_REG = (QDEC_CTL_REG & ~0x00000020) | (single_sample_rst_en << 5);
}

__INLINE uint8_t qdec_ctl__auto_clr_en__getf(void)
{
    uint32_t localVal = QDEC_CTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void qdec_ctl__auto_clr_en__setf(uint8_t auto_clr_en)
{
    ASSERT_ERR(((auto_clr_en << 4) & ~0x00000010) == 0);
    QDEC_CTL_REG = (QDEC_CTL_REG & ~0x00000010) | (auto_clr_en << 4);
}

__INLINE uint8_t qdec_ctl__soft_clr__getf(void)
{
    uint32_t localVal = QDEC_CTL_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void qdec_ctl__soft_clr__setf(uint8_t soft_clr)
{
    ASSERT_ERR(((soft_clr << 3) & ~0x00000008) == 0);
    QDEC_CTL_REG = (QDEC_CTL_REG & ~0x00000008) | (soft_clr << 3);
}

__INLINE uint8_t qdec_ctl__soft_rst__getf(void)
{
    uint32_t localVal = QDEC_CTL_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void qdec_ctl__soft_rst__setf(uint8_t soft_rst)
{
    ASSERT_ERR(((soft_rst << 2) & ~0x00000004) == 0);
    QDEC_CTL_REG = (QDEC_CTL_REG & ~0x00000004) | (soft_rst << 2);
}

__INLINE uint8_t qdec_ctl__qdec_start__getf(void)
{
    uint32_t localVal = QDEC_CTL_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void qdec_ctl__qdec_start__setf(uint8_t qdec_start)
{
    ASSERT_ERR(((qdec_start << 1) & ~0x00000002) == 0);
    QDEC_CTL_REG = (QDEC_CTL_REG & ~0x00000002) | (qdec_start << 1);
}

__INLINE uint8_t qdec_ctl__qdec_en__getf(void)
{
    uint32_t localVal = QDEC_CTL_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void qdec_ctl__qdec_en__setf(uint8_t qdec_en)
{
    ASSERT_ERR(((qdec_en << 0) & ~0x00000001) == 0);
    QDEC_CTL_REG = (QDEC_CTL_REG & ~0x00000001) | (qdec_en << 0);
}

/**
 * @brief QDEC_SAMP_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  19:16          DB_SAMP_DIV   0x0
 *  11:08             QDEC_PTS   0x0
 *  04:00          QDEC_DIVIDE   0x0
 * </pre>
 */
#define QDEC_SAMP_CTL_REG    (*(volatile uint32_t *)(0x40016004))
#define QDEC_SAMP_CTL_ADDR   0x40016004
#define QDEC_SAMP_CTL_OFFSET 0x00000004

__INLINE uint32_t qdec_samp_ctl_get(void)
{
    return QDEC_SAMP_CTL_REG;
}

__INLINE void qdec_samp_ctl_set(uint32_t value)
{
    QDEC_SAMP_CTL_REG = value;
}

// field definitions
#define DB_SAMP_DIV_MASK   0x000F0000
#define DB_SAMP_DIV_LSB    16
#define DB_SAMP_DIV_WIDTH  0x00000004
#define QDEC_PTS_MASK      0x00000F00
#define QDEC_PTS_LSB       8
#define QDEC_PTS_WIDTH     0x00000004
#define QDEC_DIVIDE_MASK   0x0000001F
#define QDEC_DIVIDE_LSB    0
#define QDEC_DIVIDE_WIDTH  0x00000005

#define DB_SAMP_DIV_RST    0x0
#define QDEC_PTS_RST       0x0
#define QDEC_DIVIDE_RST    0x0

__INLINE void qdec_samp_ctl_pack(uint8_t db_samp_div, uint8_t qdec_pts, uint8_t qdec_divide)
{
    ASSERT_ERR(((db_samp_div << 16) & ~0x000F0000) == 0);
    ASSERT_ERR(((qdec_pts << 8) & ~0x00000F00) == 0);
    ASSERT_ERR(((qdec_divide << 0) & ~0x0000001F) == 0);
    QDEC_SAMP_CTL_REG =  (db_samp_div << 16) | (qdec_pts << 8) | (qdec_divide << 0);
}

__INLINE void qdec_samp_ctl_unpack(uint8_t* db_samp_div, uint8_t* qdec_pts, uint8_t* qdec_divide)
{
    uint32_t localVal = QDEC_SAMP_CTL_REG;

    *db_samp_div = (localVal & 0x000F0000) >> 16;
    *qdec_pts = (localVal & 0x00000F00) >> 8;
    *qdec_divide = (localVal & 0x0000001F) >> 0;
}

__INLINE uint8_t qdec_samp_ctl__db_samp_div__getf(void)
{
    uint32_t localVal = QDEC_SAMP_CTL_REG;
    return ((localVal & 0x000F0000) >> 16);
}

__INLINE void qdec_samp_ctl__db_samp_div__setf(uint8_t db_samp_div)
{
    ASSERT_ERR(((db_samp_div << 16) & ~0x000F0000) == 0);
    QDEC_SAMP_CTL_REG = (QDEC_SAMP_CTL_REG & ~0x000F0000) | (db_samp_div << 16);
}

__INLINE uint8_t qdec_samp_ctl__qdec_pts__getf(void)
{
    uint32_t localVal = QDEC_SAMP_CTL_REG;
    return ((localVal & 0x00000F00) >> 8);
}

__INLINE void qdec_samp_ctl__qdec_pts__setf(uint8_t qdec_pts)
{
    ASSERT_ERR(((qdec_pts << 8) & ~0x00000F00) == 0);
    QDEC_SAMP_CTL_REG = (QDEC_SAMP_CTL_REG & ~0x00000F00) | (qdec_pts << 8);
}

__INLINE uint8_t qdec_samp_ctl__qdec_divide__getf(void)
{
    uint32_t localVal = QDEC_SAMP_CTL_REG;
    return ((localVal & 0x0000001F) >> 0);
}

__INLINE void qdec_samp_ctl__qdec_divide__setf(uint8_t qdec_divide)
{
    ASSERT_ERR(((qdec_divide << 0) & ~0x0000001F) == 0);
    QDEC_SAMP_CTL_REG = (QDEC_SAMP_CTL_REG & ~0x0000001F) | (qdec_divide << 0);
}

/**
 * @brief QDEC_SAMPLE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  01:00          QDEC_SAMPLE   0x0
 * </pre>
 */
#define QDEC_SAMPLE_REG    (*(volatile uint32_t *)(0x40016008))
#define QDEC_SAMPLE_ADDR   0x40016008
#define QDEC_SAMPLE_OFFSET 0x00000008

__INLINE uint32_t qdec_sample_get(void)
{
    return QDEC_SAMPLE_REG;
}

// field definitions
#define QDEC_SAMPLE_MASK   0x00000003
#define QDEC_SAMPLE_LSB    0
#define QDEC_SAMPLE_WIDTH  0x00000002

#define QDEC_SAMPLE_RST    0x0

__INLINE uint8_t qdec_sample__getf(void)
{
    uint32_t localVal = QDEC_SAMPLE_REG;
    ASSERT_ERR((localVal & ~0x00000003) == 0);
    return (localVal >> 0);
}

/**
 * @brief QDEC_ACC register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  10:00                  ACC   0x0
 * </pre>
 */
#define QDEC_ACC_REG    (*(volatile uint32_t *)(0x4001600C))
#define QDEC_ACC_ADDR   0x4001600C
#define QDEC_ACC_OFFSET 0x0000000C

__INLINE uint32_t qdec_acc_get(void)
{
    return QDEC_ACC_REG;
}

// field definitions
#define ACC_MASK   0x000007FF
#define ACC_LSB    0
#define ACC_WIDTH  0x0000000B

#define ACC_RST    0x0

__INLINE uint16_t qdec_acc__acc__getf(void)
{
    uint32_t localVal = QDEC_ACC_REG;
    ASSERT_ERR((localVal & ~0x000007FF) == 0);
    return (localVal >> 0);
}

/**
 * @brief QDEC_ACC_R register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  10:00                ACC_R   0x0
 * </pre>
 */
#define QDEC_ACC_R_REG    (*(volatile uint32_t *)(0x40016010))
#define QDEC_ACC_R_ADDR   0x40016010
#define QDEC_ACC_R_OFFSET 0x00000010

__INLINE uint32_t qdec_acc_r_get(void)
{
    return QDEC_ACC_R_REG;
}

// field definitions
#define ACC_R_MASK   0x000007FF
#define ACC_R_LSB    0
#define ACC_R_WIDTH  0x0000000B

#define ACC_R_RST    0x0

__INLINE uint16_t qdec_acc_r__acc_r__getf(void)
{
    uint32_t localVal = QDEC_ACC_R_REG;
    ASSERT_ERR((localVal & ~0x000007FF) == 0);
    return (localVal >> 0);
}

/**
 * @brief QDEC_DB register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  03:00                   DB   0x0
 * </pre>
 */
#define QDEC_DB_REG    (*(volatile uint32_t *)(0x40016014))
#define QDEC_DB_ADDR   0x40016014
#define QDEC_DB_OFFSET 0x00000014

__INLINE uint32_t qdec_db_get(void)
{
    return QDEC_DB_REG;
}

// field definitions
#define DB_MASK   0x0000000F
#define DB_LSB    0
#define DB_WIDTH  0x00000004

#define DB_RST    0x0

__INLINE uint8_t qdec_db__db__getf(void)
{
    uint32_t localVal = QDEC_DB_REG;
    ASSERT_ERR((localVal & ~0x0000000F) == 0);
    return (localVal >> 0);
}

/**
 * @brief QDEC_DB_R register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  03:00                 DB_R   0x0
 * </pre>
 */
#define QDEC_DB_R_REG    (*(volatile uint32_t *)(0x40016018))
#define QDEC_DB_R_ADDR   0x40016018
#define QDEC_DB_R_OFFSET 0x00000018

__INLINE uint32_t qdec_db_r_get(void)
{
    return QDEC_DB_R_REG;
}

// field definitions
#define DB_R_MASK   0x0000000F
#define DB_R_LSB    0
#define DB_R_WIDTH  0x00000004

#define DB_R_RST    0x0

__INLINE uint8_t qdec_db_r__db_r__getf(void)
{
    uint32_t localVal = QDEC_DB_R_REG;
    ASSERT_ERR((localVal & ~0x0000000F) == 0);
    return (localVal >> 0);
}

/**
 * @brief QDEC_INT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     03            DB_OF_RAW   0
 *     02           ACC_OF_RAW   0
 *     01       SAMPLE_END_RAW   0
 *     00    SINGLE_SAMPLE_RAW   0
 * </pre>
 */
#define QDEC_INT_REG    (*(volatile uint32_t *)(0x4001601C))
#define QDEC_INT_ADDR   0x4001601C
#define QDEC_INT_OFFSET 0x0000001C

__INLINE uint32_t qdec_int_get(void)
{
    return QDEC_INT_REG;
}

__INLINE void qdec_int_set(uint32_t value)
{
    QDEC_INT_REG = value;
}

// field definitions
#define DB_OF_RAW_BIT            0x00000008
#define DB_OF_RAW_POS            3
#define ACC_OF_RAW_BIT           0x00000004
#define ACC_OF_RAW_POS           2
#define SAMPLE_END_RAW_BIT       0x00000002
#define SAMPLE_END_RAW_POS       1
#define SINGLE_SAMPLE_RAW_BIT    0x00000001
#define SINGLE_SAMPLE_RAW_POS    0

#define DB_OF_RAW_RST            0x0
#define ACC_OF_RAW_RST           0x0
#define SAMPLE_END_RAW_RST       0x0
#define SINGLE_SAMPLE_RAW_RST    0x0

__INLINE void qdec_int_pack(uint8_t db_of_raw, uint8_t acc_of_raw, uint8_t sample_end_raw, uint8_t single_sample_raw)
{
    ASSERT_ERR(((db_of_raw << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((acc_of_raw << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((sample_end_raw << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((single_sample_raw << 0) & ~0x00000001) == 0);
    QDEC_INT_REG =  (db_of_raw << 3) | (acc_of_raw << 2) | (sample_end_raw << 1) | (single_sample_raw << 0);
}

__INLINE void qdec_int_unpack(uint8_t* db_of_raw, uint8_t* acc_of_raw, uint8_t* sample_end_raw, uint8_t* single_sample_raw)
{
    uint32_t localVal = QDEC_INT_REG;

    *db_of_raw = (localVal & 0x00000008) >> 3;
    *acc_of_raw = (localVal & 0x00000004) >> 2;
    *sample_end_raw = (localVal & 0x00000002) >> 1;
    *single_sample_raw = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t qdec_int__db_of_raw__getf(void)
{
    uint32_t localVal = QDEC_INT_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void qdec_int__db_of_raw__setf(uint8_t db_of_raw)
{
    ASSERT_ERR(((db_of_raw << 3) & ~0x00000008) == 0);
    QDEC_INT_REG = (QDEC_INT_REG & ~0x00000008) | (db_of_raw << 3);
}

__INLINE uint8_t qdec_int__acc_of_raw__getf(void)
{
    uint32_t localVal = QDEC_INT_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void qdec_int__acc_of_raw__setf(uint8_t acc_of_raw)
{
    ASSERT_ERR(((acc_of_raw << 2) & ~0x00000004) == 0);
    QDEC_INT_REG = (QDEC_INT_REG & ~0x00000004) | (acc_of_raw << 2);
}

__INLINE uint8_t qdec_int__sample_end_raw__getf(void)
{
    uint32_t localVal = QDEC_INT_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void qdec_int__sample_end_raw__setf(uint8_t sample_end_raw)
{
    ASSERT_ERR(((sample_end_raw << 1) & ~0x00000002) == 0);
    QDEC_INT_REG = (QDEC_INT_REG & ~0x00000002) | (sample_end_raw << 1);
}

__INLINE uint8_t qdec_int__single_sample_raw__getf(void)
{
    uint32_t localVal = QDEC_INT_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void qdec_int__single_sample_raw__setf(uint8_t single_sample_raw)
{
    ASSERT_ERR(((single_sample_raw << 0) & ~0x00000001) == 0);
    QDEC_INT_REG = (QDEC_INT_REG & ~0x00000001) | (single_sample_raw << 0);
}

/**
 * @brief QDEC_INT_MSK register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     03            DB_OF_MSK   0
 *     02           ACC_OF_MSK   0
 *     01       SAMPLE_END_MSK   0
 *     00    SINGLE_SAMPLE_MSK   0
 * </pre>
 */
#define QDEC_INT_MSK_REG    (*(volatile uint32_t *)(0x40016020))
#define QDEC_INT_MSK_ADDR   0x40016020
#define QDEC_INT_MSK_OFFSET 0x00000020

__INLINE uint32_t qdec_int_msk_get(void)
{
    return QDEC_INT_MSK_REG;
}

__INLINE void qdec_int_msk_set(uint32_t value)
{
    QDEC_INT_MSK_REG = value;
}

// field definitions
#define DB_OF_MSK_BIT            0x00000008
#define DB_OF_MSK_POS            3
#define ACC_OF_MSK_BIT           0x00000004
#define ACC_OF_MSK_POS           2
#define SAMPLE_END_MSK_BIT       0x00000002
#define SAMPLE_END_MSK_POS       1
#define SINGLE_SAMPLE_MSK_BIT    0x00000001
#define SINGLE_SAMPLE_MSK_POS    0

#define DB_OF_MSK_RST            0x0
#define ACC_OF_MSK_RST           0x0
#define SAMPLE_END_MSK_RST       0x0
#define SINGLE_SAMPLE_MSK_RST    0x0

__INLINE void qdec_int_msk_pack(uint8_t db_of_msk, uint8_t acc_of_msk, uint8_t sample_end_msk, uint8_t single_sample_msk)
{
    ASSERT_ERR(((db_of_msk << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((acc_of_msk << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((sample_end_msk << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((single_sample_msk << 0) & ~0x00000001) == 0);
    QDEC_INT_MSK_REG =  (db_of_msk << 3) | (acc_of_msk << 2) | (sample_end_msk << 1) | (single_sample_msk << 0);
}

__INLINE void qdec_int_msk_unpack(uint8_t* db_of_msk, uint8_t* acc_of_msk, uint8_t* sample_end_msk, uint8_t* single_sample_msk)
{
    uint32_t localVal = QDEC_INT_MSK_REG;

    *db_of_msk = (localVal & 0x00000008) >> 3;
    *acc_of_msk = (localVal & 0x00000004) >> 2;
    *sample_end_msk = (localVal & 0x00000002) >> 1;
    *single_sample_msk = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t qdec_int_msk__db_of_msk__getf(void)
{
    uint32_t localVal = QDEC_INT_MSK_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void qdec_int_msk__db_of_msk__setf(uint8_t db_of_msk)
{
    ASSERT_ERR(((db_of_msk << 3) & ~0x00000008) == 0);
    QDEC_INT_MSK_REG = (QDEC_INT_MSK_REG & ~0x00000008) | (db_of_msk << 3);
}

__INLINE uint8_t qdec_int_msk__acc_of_msk__getf(void)
{
    uint32_t localVal = QDEC_INT_MSK_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void qdec_int_msk__acc_of_msk__setf(uint8_t acc_of_msk)
{
    ASSERT_ERR(((acc_of_msk << 2) & ~0x00000004) == 0);
    QDEC_INT_MSK_REG = (QDEC_INT_MSK_REG & ~0x00000004) | (acc_of_msk << 2);
}

__INLINE uint8_t qdec_int_msk__sample_end_msk__getf(void)
{
    uint32_t localVal = QDEC_INT_MSK_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void qdec_int_msk__sample_end_msk__setf(uint8_t sample_end_msk)
{
    ASSERT_ERR(((sample_end_msk << 1) & ~0x00000002) == 0);
    QDEC_INT_MSK_REG = (QDEC_INT_MSK_REG & ~0x00000002) | (sample_end_msk << 1);
}

__INLINE uint8_t qdec_int_msk__single_sample_msk__getf(void)
{
    uint32_t localVal = QDEC_INT_MSK_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void qdec_int_msk__single_sample_msk__setf(uint8_t single_sample_msk)
{
    ASSERT_ERR(((single_sample_msk << 0) & ~0x00000001) == 0);
    QDEC_INT_MSK_REG = (QDEC_INT_MSK_REG & ~0x00000001) | (single_sample_msk << 0);
}

/**
 * @brief QDEC_STAT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00            QDEC_BUSY   0
 * </pre>
 */
#define QDEC_STAT_REG    (*(volatile uint32_t *)(0x40016024))
#define QDEC_STAT_ADDR   0x40016024
#define QDEC_STAT_OFFSET 0x00000024

__INLINE uint32_t qdec_stat_get(void)
{
    return QDEC_STAT_REG;
}

// field definitions
#define QDEC_BUSY_BIT    0x00000001
#define QDEC_BUSY_POS    0

#define QDEC_BUSY_RST    0x0

__INLINE uint8_t qdec_stat__qdec_busy__getf(void)
{
    uint32_t localVal = QDEC_STAT_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}


#endif // _xl_REG_QDEC_H_

