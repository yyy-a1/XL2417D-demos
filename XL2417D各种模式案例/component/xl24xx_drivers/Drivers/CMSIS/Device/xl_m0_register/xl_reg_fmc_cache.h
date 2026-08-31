#ifndef _xl_REG_FMC_CACHE_H_
#define _xl_REG_FMC_CACHE_H_

#include <stdint.h>

#define xl_REG_FMC_CACHE_BASE_ADDR 0x52000000

#define xl_REG_FMC_CACHE_DECODING_MASK 0x0000001F

/**
 * @brief FMC_CACHE_CCR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     06         STATISTIC_EN   0
 *     05         SET_PREFETCH   0
 *     04          SET_MAN_INV   0
 *     03          SET_MAN_POW   0
 *     02              POW_REQ   0
 *     01              INV_REQ   0
 *     00                   EN   0
 * </pre>
 */
#define FMC_CACHE_CCR_REG    (*(volatile uint32_t *)(0x52000000))
#define FMC_CACHE_CCR_ADDR   0x52000000
#define FMC_CACHE_CCR_OFFSET 0x00000000

__INLINE uint32_t fmc_cache_ccr_get(void)
{
    return FMC_CACHE_CCR_REG;
}

__INLINE void fmc_cache_ccr_set(uint32_t value)
{
    FMC_CACHE_CCR_REG = value;
}

// field definitions
#define STATISTIC_EN_BIT    0x00000040
#define STATISTIC_EN_POS    6
#define SET_PREFETCH_BIT    0x00000020
#define SET_PREFETCH_POS    5
#define SET_MAN_INV_BIT     0x00000010
#define SET_MAN_INV_POS     4
#define SET_MAN_POW_BIT     0x00000008
#define SET_MAN_POW_POS     3
#define POW_REQ_BIT         0x00000004
#define POW_REQ_POS         2
#define INV_REQ_BIT         0x00000002
#define INV_REQ_POS         1
#define EN_BIT              0x00000001
#define EN_POS              0

#define STATISTIC_EN_RST    0x0
#define SET_PREFETCH_RST    0x0
#define SET_MAN_INV_RST     0x0
#define SET_MAN_POW_RST     0x0
#define POW_REQ_RST         0x0
#define INV_REQ_RST         0x0
#define EN_RST              0x0

__INLINE void fmc_cache_ccr_pack(uint8_t statistic_en, uint8_t set_prefetch, uint8_t set_man_inv, uint8_t set_man_pow, uint8_t pow_req, uint8_t inv_req, uint8_t en)
{
    ASSERT_ERR(((statistic_en << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((set_prefetch << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((set_man_inv << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((set_man_pow << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((pow_req << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((inv_req << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((en << 0) & ~0x00000001) == 0);
    FMC_CACHE_CCR_REG =  (statistic_en << 6) | (set_prefetch << 5) | (set_man_inv << 4) | (set_man_pow << 3) | (pow_req << 2) | (inv_req << 1) | (en << 0);
}

__INLINE void fmc_cache_ccr_unpack(uint8_t* statistic_en, uint8_t* set_prefetch, uint8_t* set_man_inv, uint8_t* set_man_pow, uint8_t* pow_req, uint8_t* inv_req, uint8_t* en)
{
    uint32_t localVal = FMC_CACHE_CCR_REG;

    *statistic_en = (localVal & 0x00000040) >> 6;
    *set_prefetch = (localVal & 0x00000020) >> 5;
    *set_man_inv = (localVal & 0x00000010) >> 4;
    *set_man_pow = (localVal & 0x00000008) >> 3;
    *pow_req = (localVal & 0x00000004) >> 2;
    *inv_req = (localVal & 0x00000002) >> 1;
    *en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t fmc_cache_ccr__statistic_en__getf(void)
{
    uint32_t localVal = FMC_CACHE_CCR_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void fmc_cache_ccr__statistic_en__setf(uint8_t statistic_en)
{
    ASSERT_ERR(((statistic_en << 6) & ~0x00000040) == 0);
    FMC_CACHE_CCR_REG = (FMC_CACHE_CCR_REG & ~0x00000040) | (statistic_en << 6);
}

__INLINE uint8_t fmc_cache_ccr__set_prefetch__getf(void)
{
    uint32_t localVal = FMC_CACHE_CCR_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void fmc_cache_ccr__set_prefetch__setf(uint8_t set_prefetch)
{
    ASSERT_ERR(((set_prefetch << 5) & ~0x00000020) == 0);
    FMC_CACHE_CCR_REG = (FMC_CACHE_CCR_REG & ~0x00000020) | (set_prefetch << 5);
}

__INLINE uint8_t fmc_cache_ccr__set_man_inv__getf(void)
{
    uint32_t localVal = FMC_CACHE_CCR_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void fmc_cache_ccr__set_man_inv__setf(uint8_t set_man_inv)
{
    ASSERT_ERR(((set_man_inv << 4) & ~0x00000010) == 0);
    FMC_CACHE_CCR_REG = (FMC_CACHE_CCR_REG & ~0x00000010) | (set_man_inv << 4);
}

__INLINE uint8_t fmc_cache_ccr__set_man_pow__getf(void)
{
    uint32_t localVal = FMC_CACHE_CCR_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void fmc_cache_ccr__set_man_pow__setf(uint8_t set_man_pow)
{
    ASSERT_ERR(((set_man_pow << 3) & ~0x00000008) == 0);
    FMC_CACHE_CCR_REG = (FMC_CACHE_CCR_REG & ~0x00000008) | (set_man_pow << 3);
}

__INLINE uint8_t fmc_cache_ccr__pow_req__getf(void)
{
    uint32_t localVal = FMC_CACHE_CCR_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void fmc_cache_ccr__pow_req__setf(uint8_t pow_req)
{
    ASSERT_ERR(((pow_req << 2) & ~0x00000004) == 0);
    FMC_CACHE_CCR_REG = (FMC_CACHE_CCR_REG & ~0x00000004) | (pow_req << 2);
}

__INLINE uint8_t fmc_cache_ccr__inv_req__getf(void)
{
    uint32_t localVal = FMC_CACHE_CCR_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void fmc_cache_ccr__inv_req__setf(uint8_t inv_req)
{
    ASSERT_ERR(((inv_req << 1) & ~0x00000002) == 0);
    FMC_CACHE_CCR_REG = (FMC_CACHE_CCR_REG & ~0x00000002) | (inv_req << 1);
}

__INLINE uint8_t fmc_cache_ccr__en__getf(void)
{
    uint32_t localVal = FMC_CACHE_CCR_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void fmc_cache_ccr__en__setf(uint8_t en)
{
    ASSERT_ERR(((en << 0) & ~0x00000001) == 0);
    FMC_CACHE_CCR_REG = (FMC_CACHE_CCR_REG & ~0x00000001) | (en << 0);
}

/**
 * @brief FMC_CACHE_SR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04             POW_STAT   0
 *     02             INV_STAT   0
 *  01:00                   CS   0x0
 * </pre>
 */
#define FMC_CACHE_SR_REG    (*(volatile uint32_t *)(0x52000004))
#define FMC_CACHE_SR_ADDR   0x52000004
#define FMC_CACHE_SR_OFFSET 0x00000004

__INLINE uint32_t fmc_cache_sr_get(void)
{
    return FMC_CACHE_SR_REG;
}

// field definitions
#define POW_STAT_BIT    0x00000010
#define POW_STAT_POS    4
#define INV_STAT_BIT    0x00000004
#define INV_STAT_POS    2
#define CS_MASK         0x00000003
#define CS_LSB          0
#define CS_WIDTH        0x00000002

#define POW_STAT_RST    0x0
#define INV_STAT_RST    0x0
#define CS_RST          0x0

__INLINE void fmc_cache_sr_unpack(uint8_t* pow_stat, uint8_t* inv_stat, uint8_t* cs)
{
    uint32_t localVal = FMC_CACHE_SR_REG;

    *pow_stat = (localVal & 0x00000010) >> 4;
    *inv_stat = (localVal & 0x00000004) >> 2;
    *cs = (localVal & 0x00000003) >> 0;
}

__INLINE uint8_t fmc_cache_sr__pow_stat__getf(void)
{
    uint32_t localVal = FMC_CACHE_SR_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE uint8_t fmc_cache_sr__inv_stat__getf(void)
{
    uint32_t localVal = FMC_CACHE_SR_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE uint8_t fmc_cache_sr__cs__getf(void)
{
    uint32_t localVal = FMC_CACHE_SR_REG;
    return ((localVal & 0x00000003) >> 0);
}

/**
 * @brief FMC_CACHE_IRQMASK register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     01         MAN_INV_ERR0   0
 *     00             POW_ERR0   0
 * </pre>
 */
#define FMC_CACHE_IRQMASK_REG    (*(volatile uint32_t *)(0x52000008))
#define FMC_CACHE_IRQMASK_ADDR   0x52000008
#define FMC_CACHE_IRQMASK_OFFSET 0x00000008

__INLINE uint32_t fmc_cache_irqmask_get(void)
{
    return FMC_CACHE_IRQMASK_REG;
}

__INLINE void fmc_cache_irqmask_set(uint32_t value)
{
    FMC_CACHE_IRQMASK_REG = value;
}

// field definitions
#define MAN_INV_ERR0_BIT    0x00000002
#define MAN_INV_ERR0_POS    1
#define POW_ERR0_BIT        0x00000001
#define POW_ERR0_POS        0

#define MAN_INV_ERR0_RST    0x0
#define POW_ERR0_RST        0x0

__INLINE void fmc_cache_irqmask_pack(uint8_t man_inv_err0, uint8_t pow_err0)
{
    ASSERT_ERR(((man_inv_err0 << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((pow_err0 << 0) & ~0x00000001) == 0);
    FMC_CACHE_IRQMASK_REG =  (man_inv_err0 << 1) | (pow_err0 << 0);
}

__INLINE void fmc_cache_irqmask_unpack(uint8_t* man_inv_err0, uint8_t* pow_err0)
{
    uint32_t localVal = FMC_CACHE_IRQMASK_REG;

    *man_inv_err0 = (localVal & 0x00000002) >> 1;
    *pow_err0 = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t fmc_cache_irqmask__man_inv_err0__getf(void)
{
    uint32_t localVal = FMC_CACHE_IRQMASK_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void fmc_cache_irqmask__man_inv_err0__setf(uint8_t man_inv_err0)
{
    ASSERT_ERR(((man_inv_err0 << 1) & ~0x00000002) == 0);
    FMC_CACHE_IRQMASK_REG = (FMC_CACHE_IRQMASK_REG & ~0x00000002) | (man_inv_err0 << 1);
}

__INLINE uint8_t fmc_cache_irqmask__pow_err0__getf(void)
{
    uint32_t localVal = FMC_CACHE_IRQMASK_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void fmc_cache_irqmask__pow_err0__setf(uint8_t pow_err0)
{
    ASSERT_ERR(((pow_err0 << 0) & ~0x00000001) == 0);
    FMC_CACHE_IRQMASK_REG = (FMC_CACHE_IRQMASK_REG & ~0x00000001) | (pow_err0 << 0);
}

/**
 * @brief FMC_CACHE_IRQSTAT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     01         MAN_INV_ERR1   0
 *     00             POW_ERR1   0
 * </pre>
 */
#define FMC_CACHE_IRQSTAT_REG    (*(volatile uint32_t *)(0x5200000C))
#define FMC_CACHE_IRQSTAT_ADDR   0x5200000C
#define FMC_CACHE_IRQSTAT_OFFSET 0x0000000C

__INLINE uint32_t fmc_cache_irqstat_get(void)
{
    return FMC_CACHE_IRQSTAT_REG;
}

__INLINE void fmc_cache_irqstat_set(uint32_t value)
{
    FMC_CACHE_IRQSTAT_REG = value;
}

// field definitions
#define MAN_INV_ERR1_BIT    0x00000002
#define MAN_INV_ERR1_POS    1
#define POW_ERR1_BIT        0x00000001
#define POW_ERR1_POS        0

#define MAN_INV_ERR1_RST    0x0
#define POW_ERR1_RST        0x0

__INLINE void fmc_cache_irqstat_pack(uint8_t man_inv_err1, uint8_t pow_err1)
{
    ASSERT_ERR(((man_inv_err1 << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((pow_err1 << 0) & ~0x00000001) == 0);
    FMC_CACHE_IRQSTAT_REG =  (man_inv_err1 << 1) | (pow_err1 << 0);
}

__INLINE void fmc_cache_irqstat_unpack(uint8_t* man_inv_err1, uint8_t* pow_err1)
{
    uint32_t localVal = FMC_CACHE_IRQSTAT_REG;

    *man_inv_err1 = (localVal & 0x00000002) >> 1;
    *pow_err1 = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t fmc_cache_irqstat__man_inv_err1__getf(void)
{
    uint32_t localVal = FMC_CACHE_IRQSTAT_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void fmc_cache_irqstat__man_inv_err1__setf(uint8_t man_inv_err1)
{
    ASSERT_ERR(((man_inv_err1 << 1) & ~0x00000002) == 0);
    FMC_CACHE_IRQSTAT_REG = (FMC_CACHE_IRQSTAT_REG & ~0x00000002) | (man_inv_err1 << 1);
}

__INLINE uint8_t fmc_cache_irqstat__pow_err1__getf(void)
{
    uint32_t localVal = FMC_CACHE_IRQSTAT_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void fmc_cache_irqstat__pow_err1__setf(uint8_t pow_err1)
{
    ASSERT_ERR(((pow_err1 << 0) & ~0x00000001) == 0);
    FMC_CACHE_IRQSTAT_REG = (FMC_CACHE_IRQSTAT_REG & ~0x00000001) | (pow_err1 << 0);
}

/**
 * @brief FMC_CACHE_HWPARAMS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     13       GEN_STAT_LOGIC   0
 *     12       RESET_ALL_REGS   0
 *  11:10            CACHE_WAY   0x0
 *  09:05                   CW   0x0
 *  04:00                   AW   0x0
 * </pre>
 */
#define FMC_CACHE_HWPARAMS_REG    (*(volatile uint32_t *)(0x52000010))
#define FMC_CACHE_HWPARAMS_ADDR   0x52000010
#define FMC_CACHE_HWPARAMS_OFFSET 0x00000010

__INLINE uint32_t fmc_cache_hwparams_get(void)
{
    return FMC_CACHE_HWPARAMS_REG;
}

// field definitions
#define GEN_STAT_LOGIC_BIT    0x00002000
#define GEN_STAT_LOGIC_POS    13
#define RESET_ALL_REGS_BIT    0x00001000
#define RESET_ALL_REGS_POS    12
#define CACHE_WAY_MASK        0x00000C00
#define CACHE_WAY_LSB         10
#define CACHE_WAY_WIDTH       0x00000002
#define CW_MASK               0x000003E0
#define CW_LSB                5
#define CW_WIDTH              0x00000005
#define AW_MASK               0x0000001F
#define AW_LSB                0
#define AW_WIDTH              0x00000005

#define GEN_STAT_LOGIC_RST    0x0
#define RESET_ALL_REGS_RST    0x0
#define CACHE_WAY_RST         0x0
#define CW_RST                0x0
#define AW_RST                0x0

__INLINE void fmc_cache_hwparams_unpack(uint8_t* gen_stat_logic, uint8_t* reset_all_regs, uint8_t* cache_way, uint8_t* cw, uint8_t* aw)
{
    uint32_t localVal = FMC_CACHE_HWPARAMS_REG;

    *gen_stat_logic = (localVal & 0x00002000) >> 13;
    *reset_all_regs = (localVal & 0x00001000) >> 12;
    *cache_way = (localVal & 0x00000C00) >> 10;
    *cw = (localVal & 0x000003E0) >> 5;
    *aw = (localVal & 0x0000001F) >> 0;
}

__INLINE uint8_t fmc_cache_hwparams__gen_stat_logic__getf(void)
{
    uint32_t localVal = FMC_CACHE_HWPARAMS_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE uint8_t fmc_cache_hwparams__reset_all_regs__getf(void)
{
    uint32_t localVal = FMC_CACHE_HWPARAMS_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE uint8_t fmc_cache_hwparams__cache_way__getf(void)
{
    uint32_t localVal = FMC_CACHE_HWPARAMS_REG;
    return ((localVal & 0x00000C00) >> 10);
}

__INLINE uint8_t fmc_cache_hwparams__cw__getf(void)
{
    uint32_t localVal = FMC_CACHE_HWPARAMS_REG;
    return ((localVal & 0x000003E0) >> 5);
}

__INLINE uint8_t fmc_cache_hwparams__aw__getf(void)
{
    uint32_t localVal = FMC_CACHE_HWPARAMS_REG;
    return ((localVal & 0x0000001F) >> 0);
}

/**
 * @brief FMC_CACHE_CSHR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00                 CSHR   0x0
 * </pre>
 */
#define FMC_CACHE_CSHR_REG    (*(volatile uint32_t *)(0x52000014))
#define FMC_CACHE_CSHR_ADDR   0x52000014
#define FMC_CACHE_CSHR_OFFSET 0x00000014

__INLINE uint32_t fmc_cache_cshr_get(void)
{
    return FMC_CACHE_CSHR_REG;
}

__INLINE void fmc_cache_cshr_set(uint32_t value)
{
    FMC_CACHE_CSHR_REG = value;
}

// field definitions
#define CSHR_MASK   0xFFFFFFFF
#define CSHR_LSB    0
#define CSHR_WIDTH  0x00000020

#define CSHR_RST    0x0

__INLINE uint32_t fmc_cache_cshr__cshr__getf(void)
{
    uint32_t localVal = FMC_CACHE_CSHR_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_cache_cshr__cshr__setf(uint32_t cshr)
{
    ASSERT_ERR(((cshr << 0) & ~0xFFFFFFFF) == 0);
    FMC_CACHE_CSHR_REG = cshr << 0;
}

/**
 * @brief FMC_CACHE_CSMR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00                 CSMR   0x0
 * </pre>
 */
#define FMC_CACHE_CSMR_REG    (*(volatile uint32_t *)(0x52000018))
#define FMC_CACHE_CSMR_ADDR   0x52000018
#define FMC_CACHE_CSMR_OFFSET 0x00000018

__INLINE uint32_t fmc_cache_csmr_get(void)
{
    return FMC_CACHE_CSMR_REG;
}

__INLINE void fmc_cache_csmr_set(uint32_t value)
{
    FMC_CACHE_CSMR_REG = value;
}

// field definitions
#define CSMR_MASK   0xFFFFFFFF
#define CSMR_LSB    0
#define CSMR_WIDTH  0x00000020

#define CSMR_RST    0x0

__INLINE uint32_t fmc_cache_csmr__csmr__getf(void)
{
    uint32_t localVal = FMC_CACHE_CSMR_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void fmc_cache_csmr__csmr__setf(uint32_t csmr)
{
    ASSERT_ERR(((csmr << 0) & ~0xFFFFFFFF) == 0);
    FMC_CACHE_CSMR_REG = csmr << 0;
}


#endif // _xl_REG_FMC_CACHE_H_

