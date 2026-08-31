#ifndef _xl_REG_I2C_H_
#define _xl_REG_I2C_H_

#include <stdint.h>

#define xl_REG_I2C_BASE_ADDR 0x40006000

#define xl_REG_I2C_DECODING_MASK 0x000000FF

/**
 * @brief I2C_CON register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     06        SLAVE_DISABLE   0
 *     05           RESTART_EN   0
 *     04   ADDR_10BIT_MASTER_R   0
 *     03     ADDR_10BIT_SLAVE   0
 *  02:01                SPEED   0x0
 *     00          MASTER_MODE   0
 * </pre>
 */
#define I2C_CON_REG    (*(volatile uint32_t *)(0x40006000))
#define I2C_CON_ADDR   0x40006000
#define I2C_CON_OFFSET 0x00000000

__INLINE uint32_t i2c_con_get(void)
{
    return I2C_CON_REG;
}

__INLINE void i2c_con_set(uint32_t value)
{
    I2C_CON_REG = value;
}

// field definitions
#define SLAVE_DISABLE_BIT          0x00000040
#define SLAVE_DISABLE_POS          6
#define RESTART_EN_BIT             0x00000020
#define RESTART_EN_POS             5
#define ADDR_10BIT_MASTER_R_BIT    0x00000010
#define ADDR_10BIT_MASTER_R_POS    4
#define ADDR_10BIT_SLAVE_BIT       0x00000008
#define ADDR_10BIT_SLAVE_POS       3
#define SPEED_MASK                 0x00000006
#define SPEED_LSB                  1
#define SPEED_WIDTH                0x00000002
#define MASTER_MODE_BIT            0x00000001
#define MASTER_MODE_POS            0

#define SLAVE_DISABLE_RST          0x0
#define RESTART_EN_RST             0x0
#define ADDR_10BIT_MASTER_R_RST    0x0
#define ADDR_10BIT_SLAVE_RST       0x0
#define SPEED_RST                  0x0
#define MASTER_MODE_RST            0x0

__INLINE void i2c_con_pack(uint8_t slave_disable, uint8_t restart_en, uint8_t addr_10bit_slave, uint8_t speed, uint8_t master_mode)
{
    ASSERT_ERR(((slave_disable << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((restart_en << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((addr_10bit_slave << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((speed << 1) & ~0x00000006) == 0);
    ASSERT_ERR(((master_mode << 0) & ~0x00000001) == 0);
    I2C_CON_REG =  (slave_disable << 6) | (restart_en << 5) | (addr_10bit_slave << 3) | (speed << 1) | (master_mode << 0);
}

__INLINE void i2c_con_unpack(uint8_t* slave_disable, uint8_t* restart_en, uint8_t* addr_10bit_master_r, uint8_t* addr_10bit_slave, uint8_t* speed, uint8_t* master_mode)
{
    uint32_t localVal = I2C_CON_REG;

    *slave_disable = (localVal & 0x00000040) >> 6;
    *restart_en = (localVal & 0x00000020) >> 5;
    *addr_10bit_master_r = (localVal & 0x00000010) >> 4;
    *addr_10bit_slave = (localVal & 0x00000008) >> 3;
    *speed = (localVal & 0x00000006) >> 1;
    *master_mode = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t i2c_con__slave_disable__getf(void)
{
    uint32_t localVal = I2C_CON_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void i2c_con__slave_disable__setf(uint8_t slave_disable)
{
    ASSERT_ERR(((slave_disable << 6) & ~0x00000040) == 0);
    I2C_CON_REG = (I2C_CON_REG & ~0x00000040) | (slave_disable << 6);
}

__INLINE uint8_t i2c_con__restart_en__getf(void)
{
    uint32_t localVal = I2C_CON_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void i2c_con__restart_en__setf(uint8_t restart_en)
{
    ASSERT_ERR(((restart_en << 5) & ~0x00000020) == 0);
    I2C_CON_REG = (I2C_CON_REG & ~0x00000020) | (restart_en << 5);
}

__INLINE uint8_t i2c_con__addr_10bit_master_r__getf(void)
{
    uint32_t localVal = I2C_CON_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE uint8_t i2c_con__addr_10bit_slave__getf(void)
{
    uint32_t localVal = I2C_CON_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void i2c_con__addr_10bit_slave__setf(uint8_t addr_10bit_slave)
{
    ASSERT_ERR(((addr_10bit_slave << 3) & ~0x00000008) == 0);
    I2C_CON_REG = (I2C_CON_REG & ~0x00000008) | (addr_10bit_slave << 3);
}

__INLINE uint8_t i2c_con__speed__getf(void)
{
    uint32_t localVal = I2C_CON_REG;
    return ((localVal & 0x00000006) >> 1);
}

__INLINE void i2c_con__speed__setf(uint8_t speed)
{
    ASSERT_ERR(((speed << 1) & ~0x00000006) == 0);
    I2C_CON_REG = (I2C_CON_REG & ~0x00000006) | (speed << 1);
}

__INLINE uint8_t i2c_con__master_mode__getf(void)
{
    uint32_t localVal = I2C_CON_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void i2c_con__master_mode__setf(uint8_t master_mode)
{
    ASSERT_ERR(((master_mode << 0) & ~0x00000001) == 0);
    I2C_CON_REG = (I2C_CON_REG & ~0x00000001) | (master_mode << 0);
}

/**
 * @brief I2C_TAR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     12   I2C_10BITADDR_MASTER   0
 *     11              SPECIAL   0
 *     10          GC_OR_START   0
 *  09:00              I2C_TAR   0x0
 * </pre>
 */
#define I2C_TAR_REG    (*(volatile uint32_t *)(0x40006004))
#define I2C_TAR_ADDR   0x40006004
#define I2C_TAR_OFFSET 0x00000004

__INLINE uint32_t i2c_tar_get(void)
{
    return I2C_TAR_REG;
}

__INLINE void i2c_tar_set(uint32_t value)
{
    I2C_TAR_REG = value;
}

// field definitions
#define I2C_10BITADDR_MASTER_BIT    0x00001000
#define I2C_10BITADDR_MASTER_POS    12
#define SPECIAL_BIT                 0x00000800
#define SPECIAL_POS                 11
#define GC_OR_START_BIT             0x00000400
#define GC_OR_START_POS             10
#define I2C_TAR_MASK                0x000003FF
#define I2C_TAR_LSB                 0
#define I2C_TAR_WIDTH               0x0000000A

#define I2C_10BITADDR_MASTER_RST    0x0
#define SPECIAL_RST                 0x0
#define GC_OR_START_RST             0x0
#define I2C_TAR_RST                 0x0

__INLINE void i2c_tar_pack(uint8_t i2c_10bitaddr_master, uint8_t special, uint8_t gc_or_start, uint16_t i2c_tar)
{
    ASSERT_ERR(((i2c_10bitaddr_master << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((special << 11) & ~0x00000800) == 0);
    ASSERT_ERR(((gc_or_start << 10) & ~0x00000400) == 0);
    ASSERT_ERR(((i2c_tar << 0) & ~0x000003FF) == 0);
    I2C_TAR_REG =  (i2c_10bitaddr_master << 12) | (special << 11) | (gc_or_start << 10) | (i2c_tar << 0);
}

__INLINE void i2c_tar_unpack(uint8_t* i2c_10bitaddr_master, uint8_t* special, uint8_t* gc_or_start, uint16_t* i2c_tar)
{
    uint32_t localVal = I2C_TAR_REG;

    *i2c_10bitaddr_master = (localVal & 0x00001000) >> 12;
    *special = (localVal & 0x00000800) >> 11;
    *gc_or_start = (localVal & 0x00000400) >> 10;
    *i2c_tar = (localVal & 0x000003FF) >> 0;
}

__INLINE uint8_t i2c_tar__i2c_10bitaddr_master__getf(void)
{
    uint32_t localVal = I2C_TAR_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void i2c_tar__i2c_10bitaddr_master__setf(uint8_t i2c_10bitaddr_master)
{
    ASSERT_ERR(((i2c_10bitaddr_master << 12) & ~0x00001000) == 0);
    I2C_TAR_REG = (I2C_TAR_REG & ~0x00001000) | (i2c_10bitaddr_master << 12);
}

__INLINE uint8_t i2c_tar__special__getf(void)
{
    uint32_t localVal = I2C_TAR_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE void i2c_tar__special__setf(uint8_t special)
{
    ASSERT_ERR(((special << 11) & ~0x00000800) == 0);
    I2C_TAR_REG = (I2C_TAR_REG & ~0x00000800) | (special << 11);
}

__INLINE uint8_t i2c_tar__gc_or_start__getf(void)
{
    uint32_t localVal = I2C_TAR_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE void i2c_tar__gc_or_start__setf(uint8_t gc_or_start)
{
    ASSERT_ERR(((gc_or_start << 10) & ~0x00000400) == 0);
    I2C_TAR_REG = (I2C_TAR_REG & ~0x00000400) | (gc_or_start << 10);
}

__INLINE uint16_t i2c_tar__i2c_tar__getf(void)
{
    uint32_t localVal = I2C_TAR_REG;
    return ((localVal & 0x000003FF) >> 0);
}

__INLINE void i2c_tar__i2c_tar__setf(uint16_t i2c_tar)
{
    ASSERT_ERR(((i2c_tar << 0) & ~0x000003FF) == 0);
    I2C_TAR_REG = (I2C_TAR_REG & ~0x000003FF) | (i2c_tar << 0);
}

/**
 * @brief I2C_SAR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  09:00              I2C_SAR   0x0
 * </pre>
 */
#define I2C_SAR_REG    (*(volatile uint32_t *)(0x40006008))
#define I2C_SAR_ADDR   0x40006008
#define I2C_SAR_OFFSET 0x00000008

__INLINE uint32_t i2c_sar_get(void)
{
    return I2C_SAR_REG;
}

__INLINE void i2c_sar_set(uint32_t value)
{
    I2C_SAR_REG = value;
}

// field definitions
#define I2C_SAR_MASK   0x000003FF
#define I2C_SAR_LSB    0
#define I2C_SAR_WIDTH  0x0000000A

#define I2C_SAR_RST    0x0

__INLINE uint16_t i2c_sar__getf(void)
{
    uint32_t localVal = I2C_SAR_REG;
    ASSERT_ERR((localVal & ~0x000003FF) == 0);
    return (localVal >> 0);
}

__INLINE void i2c_sar__setf(uint16_t i2c_sar)
{
    ASSERT_ERR(((i2c_sar << 0) & ~0x000003FF) == 0);
    I2C_SAR_REG = i2c_sar << 0;
}

/**
 * @brief I2C_DATA_CMD register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     10              RESTART   0
 *     09             i2c_STOP   0
 *     08                  CMD   0
 *  07:00                  DAT   0x0
 * </pre>
 */
#define I2C_DATA_CMD_REG    (*(volatile uint32_t *)(0x40006010))
#define I2C_DATA_CMD_ADDR   0x40006010
#define I2C_DATA_CMD_OFFSET 0x00000010

__INLINE uint32_t i2c_data_cmd_get(void)
{
    return I2C_DATA_CMD_REG;
}

__INLINE void i2c_data_cmd_set(uint32_t value)
{
    I2C_DATA_CMD_REG = value;
}

// field definitions
#define RESTART_BIT      0x00000400
#define RESTART_POS      10
#define I2C_STOP_BIT     0x00000200
#define I2C_STOP_POS     9
#define CMD_BIT          0x00000100
#define CMD_POS          8
#define DAT_MASK         0x000000FF
#define DAT_LSB          0
#define DAT_WIDTH        0x00000008

#define RESTART_RST      0x0
#define I_2C_STOP_RST    0x0
#define CMD_RST          0x0
#define DAT_RST          0x0

__INLINE void i2c_data_cmd_pack(uint8_t restart, uint8_t i2c_stop, uint8_t cmd, uint8_t dat)
{
    ASSERT_ERR(((restart << 10) & ~0x00000400) == 0);
    ASSERT_ERR(((i2c_stop << 9) & ~0x00000200) == 0);
    ASSERT_ERR(((cmd << 8) & ~0x00000100) == 0);
    ASSERT_ERR(((dat << 0) & ~0x000000FF) == 0);
    I2C_DATA_CMD_REG =  (restart << 10) | (i2c_stop << 9) | (cmd << 8) | (dat << 0);
}

__INLINE void i2c_data_cmd_unpack(uint8_t* restart, uint8_t* i2c_stop, uint8_t* cmd, uint8_t* dat)
{
    uint32_t localVal = I2C_DATA_CMD_REG;

    *restart = (localVal & 0x00000400) >> 10;
    *i2c_stop = (localVal & 0x00000200) >> 9;
    *cmd = (localVal & 0x00000100) >> 8;
    *dat = (localVal & 0x000000FF) >> 0;
}

__INLINE void i2c_data_cmd__restart__setf(uint8_t restart)
{
    ASSERT_ERR(((restart << 10) & ~0x00000400) == 0);
    I2C_DATA_CMD_REG = (I2C_DATA_CMD_REG & ~0x00000400) | (restart << 10);
}

__INLINE void i2c_data_cmd__i2c_stop__setf(uint8_t i2c_stop)
{
    ASSERT_ERR(((i2c_stop << 9) & ~0x00000200) == 0);
    I2C_DATA_CMD_REG = (I2C_DATA_CMD_REG & ~0x00000200) | (i2c_stop << 9);
}

__INLINE uint8_t i2c_data_cmd__cmd__getf(void)
{
    uint32_t localVal = I2C_DATA_CMD_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE void i2c_data_cmd__cmd__setf(uint8_t cmd)
{
    ASSERT_ERR(((cmd << 8) & ~0x00000100) == 0);
    I2C_DATA_CMD_REG = (I2C_DATA_CMD_REG & ~0x00000100) | (cmd << 8);
}

__INLINE uint8_t i2c_data_cmd__dat__getf(void)
{
    uint32_t localVal = I2C_DATA_CMD_REG;
    return ((localVal & 0x000000FF) >> 0);
}

__INLINE void i2c_data_cmd__dat__setf(uint8_t dat)
{
    ASSERT_ERR(((dat << 0) & ~0x000000FF) == 0);
    I2C_DATA_CMD_REG = (I2C_DATA_CMD_REG & ~0x000000FF) | (dat << 0);
}

/**
 * @brief I2C_SS_SCL_HCNT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00          SS_SCL_HCNT   0x0
 * </pre>
 */
#define I2C_SS_SCL_HCNT_REG    (*(volatile uint32_t *)(0x40006014))
#define I2C_SS_SCL_HCNT_ADDR   0x40006014
#define I2C_SS_SCL_HCNT_OFFSET 0x00000014

__INLINE uint32_t i2c_ss_scl_hcnt_get(void)
{
    return I2C_SS_SCL_HCNT_REG;
}

__INLINE void i2c_ss_scl_hcnt_set(uint32_t value)
{
    I2C_SS_SCL_HCNT_REG = value;
}

// field definitions
#define SS_SCL_HCNT_MASK   0x0000FFFF
#define SS_SCL_HCNT_LSB    0
#define SS_SCL_HCNT_WIDTH  0x00000010

#define SS_SCL_HCNT_RST    0x0

__INLINE uint16_t i2c_ss_scl_hcnt__ss_scl_hcnt__getf(void)
{
    uint32_t localVal = I2C_SS_SCL_HCNT_REG;
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

__INLINE void i2c_ss_scl_hcnt__ss_scl_hcnt__setf(uint16_t ss_scl_hcnt)
{
    ASSERT_ERR(((ss_scl_hcnt << 0) & ~0x0000FFFF) == 0);
    I2C_SS_SCL_HCNT_REG = ss_scl_hcnt << 0;
}

/**
 * @brief I2C_SS_SCL_LCNT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00          SS_SCL_LCNT   0x0
 * </pre>
 */
#define I2C_SS_SCL_LCNT_REG    (*(volatile uint32_t *)(0x40006018))
#define I2C_SS_SCL_LCNT_ADDR   0x40006018
#define I2C_SS_SCL_LCNT_OFFSET 0x00000018

__INLINE uint32_t i2c_ss_scl_lcnt_get(void)
{
    return I2C_SS_SCL_LCNT_REG;
}

__INLINE void i2c_ss_scl_lcnt_set(uint32_t value)
{
    I2C_SS_SCL_LCNT_REG = value;
}

// field definitions
#define SS_SCL_LCNT_MASK   0x0000FFFF
#define SS_SCL_LCNT_LSB    0
#define SS_SCL_LCNT_WIDTH  0x00000010

#define SS_SCL_LCNT_RST    0x0

__INLINE uint16_t i2c_ss_scl_lcnt__ss_scl_lcnt__getf(void)
{
    uint32_t localVal = I2C_SS_SCL_LCNT_REG;
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

__INLINE void i2c_ss_scl_lcnt__ss_scl_lcnt__setf(uint16_t ss_scl_lcnt)
{
    ASSERT_ERR(((ss_scl_lcnt << 0) & ~0x0000FFFF) == 0);
    I2C_SS_SCL_LCNT_REG = ss_scl_lcnt << 0;
}

/**
 * @brief I2C_FS_SCL_HCNT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00          FS_SCL_HCNT   0x0
 * </pre>
 */
#define I2C_FS_SCL_HCNT_REG    (*(volatile uint32_t *)(0x4000601C))
#define I2C_FS_SCL_HCNT_ADDR   0x4000601C
#define I2C_FS_SCL_HCNT_OFFSET 0x0000001C

__INLINE uint32_t i2c_fs_scl_hcnt_get(void)
{
    return I2C_FS_SCL_HCNT_REG;
}

__INLINE void i2c_fs_scl_hcnt_set(uint32_t value)
{
    I2C_FS_SCL_HCNT_REG = value;
}

// field definitions
#define FS_SCL_HCNT_MASK   0x0000FFFF
#define FS_SCL_HCNT_LSB    0
#define FS_SCL_HCNT_WIDTH  0x00000010

#define FS_SCL_HCNT_RST    0x0

__INLINE uint16_t i2c_fs_scl_hcnt__fs_scl_hcnt__getf(void)
{
    uint32_t localVal = I2C_FS_SCL_HCNT_REG;
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

__INLINE void i2c_fs_scl_hcnt__fs_scl_hcnt__setf(uint16_t fs_scl_hcnt)
{
    ASSERT_ERR(((fs_scl_hcnt << 0) & ~0x0000FFFF) == 0);
    I2C_FS_SCL_HCNT_REG = fs_scl_hcnt << 0;
}

/**
 * @brief I2C_FS_SCL_LCNT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00          FS_SCL_LCNT   0x0
 * </pre>
 */
#define I2C_FS_SCL_LCNT_REG    (*(volatile uint32_t *)(0x40006020))
#define I2C_FS_SCL_LCNT_ADDR   0x40006020
#define I2C_FS_SCL_LCNT_OFFSET 0x00000020

__INLINE uint32_t i2c_fs_scl_lcnt_get(void)
{
    return I2C_FS_SCL_LCNT_REG;
}

__INLINE void i2c_fs_scl_lcnt_set(uint32_t value)
{
    I2C_FS_SCL_LCNT_REG = value;
}

// field definitions
#define FS_SCL_LCNT_MASK   0x0000FFFF
#define FS_SCL_LCNT_LSB    0
#define FS_SCL_LCNT_WIDTH  0x00000010

#define FS_SCL_LCNT_RST    0x0

__INLINE uint16_t i2c_fs_scl_lcnt__fs_scl_lcnt__getf(void)
{
    uint32_t localVal = I2C_FS_SCL_LCNT_REG;
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

__INLINE void i2c_fs_scl_lcnt__fs_scl_lcnt__setf(uint16_t fs_scl_lcnt)
{
    ASSERT_ERR(((fs_scl_lcnt << 0) & ~0x0000FFFF) == 0);
    I2C_FS_SCL_LCNT_REG = fs_scl_lcnt << 0;
}

/**
 * @brief I2C_INTR_STAT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     11             GEN_CALL   0
 *     10            START_DET   0
 *     09             STOP_DET   0
 *     08             ACTIVITY   0
 *     07              RX_DONE   0
 *     06              TX_ABRT   0
 *     05               RD_REQ   0
 *     04             TX_EMPTY   0
 *     03              TX_OVER   0
 *     02              RX_FULL   0
 *     01              RX_OVER   0
 *     00             RX_UNDER   0
 * </pre>
 */
#define I2C_INTR_STAT_REG    (*(volatile uint32_t *)(0x4000602C))
#define I2C_INTR_STAT_ADDR   0x4000602C
#define I2C_INTR_STAT_OFFSET 0x0000002C

__INLINE uint32_t i2c_intr_stat_get(void)
{
    return I2C_INTR_STAT_REG;
}

// field definitions
#define GEN_CALL_BIT     0x00000800
#define GEN_CALL_POS     11
#define START_DET_BIT    0x00000400
#define START_DET_POS    10
#define STOP_DET_BIT     0x00000200
#define STOP_DET_POS     9
#define ACTIVITY_BIT     0x00000100
#define ACTIVITY_POS     8
#define RX_DONE_BIT      0x00000080
#define RX_DONE_POS      7
#define TX_ABRT_BIT      0x00000040
#define TX_ABRT_POS      6
#define RD_REQ_BIT       0x00000020
#define RD_REQ_POS       5
#define TX_EMPTY_BIT     0x00000010
#define TX_EMPTY_POS     4
#define TX_OVER_BIT      0x00000008
#define TX_OVER_POS      3
#define RX_FULL_BIT      0x00000004
#define RX_FULL_POS      2
#define RX_OVER_BIT      0x00000002
#define RX_OVER_POS      1
#define RX_UNDER_BIT     0x00000001
#define RX_UNDER_POS     0

#define GEN_CALL_RST     0x0
#define START_DET_RST    0x0
#define STOP_DET_RST     0x0
#define ACTIVITY_RST     0x0
#define RX_DONE_RST      0x0
#define TX_ABRT_RST      0x0
#define RD_REQ_RST       0x0
#define TX_EMPTY_RST     0x0
#define TX_OVER_RST      0x0
#define RX_FULL_RST      0x0
#define RX_OVER_RST      0x0
#define RX_UNDER_RST     0x0

__INLINE void i2c_intr_stat_unpack(uint8_t* gen_call, uint8_t* start_det, uint8_t* stop_det, uint8_t* activity, uint8_t* rx_done, uint8_t* tx_abrt, uint8_t* rd_req, uint8_t* tx_empty, uint8_t* tx_over, uint8_t* rx_full, uint8_t* rx_over, uint8_t* rx_under)
{
    uint32_t localVal = I2C_INTR_STAT_REG;

    *gen_call = (localVal & 0x00000800) >> 11;
    *start_det = (localVal & 0x00000400) >> 10;
    *stop_det = (localVal & 0x00000200) >> 9;
    *activity = (localVal & 0x00000100) >> 8;
    *rx_done = (localVal & 0x00000080) >> 7;
    *tx_abrt = (localVal & 0x00000040) >> 6;
    *rd_req = (localVal & 0x00000020) >> 5;
    *tx_empty = (localVal & 0x00000010) >> 4;
    *tx_over = (localVal & 0x00000008) >> 3;
    *rx_full = (localVal & 0x00000004) >> 2;
    *rx_over = (localVal & 0x00000002) >> 1;
    *rx_under = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t i2c_intr_stat__gen_call__getf(void)
{
    uint32_t localVal = I2C_INTR_STAT_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE uint8_t i2c_intr_stat__start_det__getf(void)
{
    uint32_t localVal = I2C_INTR_STAT_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE uint8_t i2c_intr_stat__stop_det__getf(void)
{
    uint32_t localVal = I2C_INTR_STAT_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE uint8_t i2c_intr_stat__activity__getf(void)
{
    uint32_t localVal = I2C_INTR_STAT_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE uint8_t i2c_intr_stat__rx_done__getf(void)
{
    uint32_t localVal = I2C_INTR_STAT_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE uint8_t i2c_intr_stat__tx_abrt__getf(void)
{
    uint32_t localVal = I2C_INTR_STAT_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE uint8_t i2c_intr_stat__rd_req__getf(void)
{
    uint32_t localVal = I2C_INTR_STAT_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE uint8_t i2c_intr_stat__tx_empty__getf(void)
{
    uint32_t localVal = I2C_INTR_STAT_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE uint8_t i2c_intr_stat__tx_over__getf(void)
{
    uint32_t localVal = I2C_INTR_STAT_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE uint8_t i2c_intr_stat__rx_full__getf(void)
{
    uint32_t localVal = I2C_INTR_STAT_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE uint8_t i2c_intr_stat__rx_over__getf(void)
{
    uint32_t localVal = I2C_INTR_STAT_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t i2c_intr_stat__rx_under__getf(void)
{
    uint32_t localVal = I2C_INTR_STAT_REG;
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief I2C_INTR_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     11          EN_GEN_CALL   0
 *     10         EN_START_DET   0
 *     09          EN_STOP_DET   0
 *     08          EN_ACTIVITY   0
 *     07           EN_RX_DONE   0
 *     06           EN_TX_ABRT   0
 *     05            EN_RD_REQ   0
 *     04          EN_TX_EMPTY   0
 *     03           EN_TX_OVER   0
 *     02           EN_RX_FULL   0
 *     01           EN_RX_OVER   0
 *     00          EN_RX_UNDER   0
 * </pre>
 */
#define I2C_INTR_EN_REG    (*(volatile uint32_t *)(0x40006030))
#define I2C_INTR_EN_ADDR   0x40006030
#define I2C_INTR_EN_OFFSET 0x00000030

__INLINE uint32_t i2c_intr_en_get(void)
{
    return I2C_INTR_EN_REG;
}

__INLINE void i2c_intr_en_set(uint32_t value)
{
    I2C_INTR_EN_REG = value;
}

// field definitions
#define EN_GEN_CALL_BIT     0x00000800
#define EN_GEN_CALL_POS     11
#define EN_START_DET_BIT    0x00000400
#define EN_START_DET_POS    10
#define EN_STOP_DET_BIT     0x00000200
#define EN_STOP_DET_POS     9
#define EN_ACTIVITY_BIT     0x00000100
#define EN_ACTIVITY_POS     8
#define EN_RX_DONE_BIT      0x00000080
#define EN_RX_DONE_POS      7
#define EN_TX_ABRT_BIT      0x00000040
#define EN_TX_ABRT_POS      6
#define EN_RD_REQ_BIT       0x00000020
#define EN_RD_REQ_POS       5
#define EN_TX_EMPTY_BIT     0x00000010
#define EN_TX_EMPTY_POS     4
#define EN_TX_OVER_BIT      0x00000008
#define EN_TX_OVER_POS      3
#define EN_RX_FULL_BIT      0x00000004
#define EN_RX_FULL_POS      2
#define EN_RX_OVER_BIT      0x00000002
#define EN_RX_OVER_POS      1
#define EN_RX_UNDER_BIT     0x00000001
#define EN_RX_UNDER_POS     0

#define EN_GEN_CALL_RST     0x0
#define EN_START_DET_RST    0x0
#define EN_STOP_DET_RST     0x0
#define EN_ACTIVITY_RST     0x0
#define EN_RX_DONE_RST      0x0
#define EN_TX_ABRT_RST      0x0
#define EN_RD_REQ_RST       0x0
#define EN_TX_EMPTY_RST     0x0
#define EN_TX_OVER_RST      0x0
#define EN_RX_FULL_RST      0x0
#define EN_RX_OVER_RST      0x0
#define EN_RX_UNDER_RST     0x0

__INLINE void i2c_intr_en_pack(uint8_t en_gen_call, uint8_t en_start_det, uint8_t en_stop_det, uint8_t en_activity, uint8_t en_rx_done, uint8_t en_tx_abrt, uint8_t en_rd_req, uint8_t en_tx_empty, uint8_t en_tx_over, uint8_t en_rx_full, uint8_t en_rx_over, uint8_t en_rx_under)
{
    ASSERT_ERR(((en_gen_call << 11) & ~0x00000800) == 0);
    ASSERT_ERR(((en_start_det << 10) & ~0x00000400) == 0);
    ASSERT_ERR(((en_stop_det << 9) & ~0x00000200) == 0);
    ASSERT_ERR(((en_activity << 8) & ~0x00000100) == 0);
    ASSERT_ERR(((en_rx_done << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((en_tx_abrt << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((en_rd_req << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((en_tx_empty << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((en_tx_over << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((en_rx_full << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((en_rx_over << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((en_rx_under << 0) & ~0x00000001) == 0);
    I2C_INTR_EN_REG =  (en_gen_call << 11) | (en_start_det << 10) | (en_stop_det << 9) | (en_activity << 8) | (en_rx_done << 7) | (en_tx_abrt << 6) | (en_rd_req << 5) | (en_tx_empty << 4) | (en_tx_over << 3) | (en_rx_full << 2) | (en_rx_over << 1) | (en_rx_under << 0);
}

__INLINE void i2c_intr_en_unpack(uint8_t* en_gen_call, uint8_t* en_start_det, uint8_t* en_stop_det, uint8_t* en_activity, uint8_t* en_rx_done, uint8_t* en_tx_abrt, uint8_t* en_rd_req, uint8_t* en_tx_empty, uint8_t* en_tx_over, uint8_t* en_rx_full, uint8_t* en_rx_over, uint8_t* en_rx_under)
{
    uint32_t localVal = I2C_INTR_EN_REG;

    *en_gen_call = (localVal & 0x00000800) >> 11;
    *en_start_det = (localVal & 0x00000400) >> 10;
    *en_stop_det = (localVal & 0x00000200) >> 9;
    *en_activity = (localVal & 0x00000100) >> 8;
    *en_rx_done = (localVal & 0x00000080) >> 7;
    *en_tx_abrt = (localVal & 0x00000040) >> 6;
    *en_rd_req = (localVal & 0x00000020) >> 5;
    *en_tx_empty = (localVal & 0x00000010) >> 4;
    *en_tx_over = (localVal & 0x00000008) >> 3;
    *en_rx_full = (localVal & 0x00000004) >> 2;
    *en_rx_over = (localVal & 0x00000002) >> 1;
    *en_rx_under = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t i2c_intr_en__en_gen_call__getf(void)
{
    uint32_t localVal = I2C_INTR_EN_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE void i2c_intr_en__en_gen_call__setf(uint8_t en_gen_call)
{
    ASSERT_ERR(((en_gen_call << 11) & ~0x00000800) == 0);
    I2C_INTR_EN_REG = (I2C_INTR_EN_REG & ~0x00000800) | (en_gen_call << 11);
}

__INLINE uint8_t i2c_intr_en__en_start_det__getf(void)
{
    uint32_t localVal = I2C_INTR_EN_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE void i2c_intr_en__en_start_det__setf(uint8_t en_start_det)
{
    ASSERT_ERR(((en_start_det << 10) & ~0x00000400) == 0);
    I2C_INTR_EN_REG = (I2C_INTR_EN_REG & ~0x00000400) | (en_start_det << 10);
}

__INLINE uint8_t i2c_intr_en__en_stop_det__getf(void)
{
    uint32_t localVal = I2C_INTR_EN_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE void i2c_intr_en__en_stop_det__setf(uint8_t en_stop_det)
{
    ASSERT_ERR(((en_stop_det << 9) & ~0x00000200) == 0);
    I2C_INTR_EN_REG = (I2C_INTR_EN_REG & ~0x00000200) | (en_stop_det << 9);
}

__INLINE uint8_t i2c_intr_en__en_activity__getf(void)
{
    uint32_t localVal = I2C_INTR_EN_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE void i2c_intr_en__en_activity__setf(uint8_t en_activity)
{
    ASSERT_ERR(((en_activity << 8) & ~0x00000100) == 0);
    I2C_INTR_EN_REG = (I2C_INTR_EN_REG & ~0x00000100) | (en_activity << 8);
}

__INLINE uint8_t i2c_intr_en__en_rx_done__getf(void)
{
    uint32_t localVal = I2C_INTR_EN_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void i2c_intr_en__en_rx_done__setf(uint8_t en_rx_done)
{
    ASSERT_ERR(((en_rx_done << 7) & ~0x00000080) == 0);
    I2C_INTR_EN_REG = (I2C_INTR_EN_REG & ~0x00000080) | (en_rx_done << 7);
}

__INLINE uint8_t i2c_intr_en__en_tx_abrt__getf(void)
{
    uint32_t localVal = I2C_INTR_EN_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void i2c_intr_en__en_tx_abrt__setf(uint8_t en_tx_abrt)
{
    ASSERT_ERR(((en_tx_abrt << 6) & ~0x00000040) == 0);
    I2C_INTR_EN_REG = (I2C_INTR_EN_REG & ~0x00000040) | (en_tx_abrt << 6);
}

__INLINE uint8_t i2c_intr_en__en_rd_req__getf(void)
{
    uint32_t localVal = I2C_INTR_EN_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void i2c_intr_en__en_rd_req__setf(uint8_t en_rd_req)
{
    ASSERT_ERR(((en_rd_req << 5) & ~0x00000020) == 0);
    I2C_INTR_EN_REG = (I2C_INTR_EN_REG & ~0x00000020) | (en_rd_req << 5);
}

__INLINE uint8_t i2c_intr_en__en_tx_empty__getf(void)
{
    uint32_t localVal = I2C_INTR_EN_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void i2c_intr_en__en_tx_empty__setf(uint8_t en_tx_empty)
{
    ASSERT_ERR(((en_tx_empty << 4) & ~0x00000010) == 0);
    I2C_INTR_EN_REG = (I2C_INTR_EN_REG & ~0x00000010) | (en_tx_empty << 4);
}

__INLINE uint8_t i2c_intr_en__en_tx_over__getf(void)
{
    uint32_t localVal = I2C_INTR_EN_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void i2c_intr_en__en_tx_over__setf(uint8_t en_tx_over)
{
    ASSERT_ERR(((en_tx_over << 3) & ~0x00000008) == 0);
    I2C_INTR_EN_REG = (I2C_INTR_EN_REG & ~0x00000008) | (en_tx_over << 3);
}

__INLINE uint8_t i2c_intr_en__en_rx_full__getf(void)
{
    uint32_t localVal = I2C_INTR_EN_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void i2c_intr_en__en_rx_full__setf(uint8_t en_rx_full)
{
    ASSERT_ERR(((en_rx_full << 2) & ~0x00000004) == 0);
    I2C_INTR_EN_REG = (I2C_INTR_EN_REG & ~0x00000004) | (en_rx_full << 2);
}

__INLINE uint8_t i2c_intr_en__en_rx_over__getf(void)
{
    uint32_t localVal = I2C_INTR_EN_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void i2c_intr_en__en_rx_over__setf(uint8_t en_rx_over)
{
    ASSERT_ERR(((en_rx_over << 1) & ~0x00000002) == 0);
    I2C_INTR_EN_REG = (I2C_INTR_EN_REG & ~0x00000002) | (en_rx_over << 1);
}

__INLINE uint8_t i2c_intr_en__en_rx_under__getf(void)
{
    uint32_t localVal = I2C_INTR_EN_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void i2c_intr_en__en_rx_under__setf(uint8_t en_rx_under)
{
    ASSERT_ERR(((en_rx_under << 0) & ~0x00000001) == 0);
    I2C_INTR_EN_REG = (I2C_INTR_EN_REG & ~0x00000001) | (en_rx_under << 0);
}

/**
 * @brief I2C_RAW_INTR_STAT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     11           R_GEN_CALL   0
 *     10          R_START_DET   0
 *     09           R_STOP_DET   0
 *     08           R_ACTIVITY   0
 *     07            R_RX_DONE   0
 *     06            R_TX_ABRT   0
 *     05             R_RD_REQ   0
 *     04           R_TX_EMPTY   0
 *     03            R_TX_OVER   0
 *     02            R_RX_FULL   0
 *     01            R_RX_OVER   0
 *     00           R_RX_UNDER   0
 * </pre>
 */
#define I2C_RAW_INTR_STAT_REG    (*(volatile uint32_t *)(0x40006034))
#define I2C_RAW_INTR_STAT_ADDR   0x40006034
#define I2C_RAW_INTR_STAT_OFFSET 0x00000034

__INLINE uint32_t i2c_raw_intr_stat_get(void)
{
    return I2C_RAW_INTR_STAT_REG;
}

// field definitions
#define R_GEN_CALL_BIT     0x00000800
#define R_GEN_CALL_POS     11
#define R_START_DET_BIT    0x00000400
#define R_START_DET_POS    10
#define R_STOP_DET_BIT     0x00000200
#define R_STOP_DET_POS     9
#define R_ACTIVITY_BIT     0x00000100
#define R_ACTIVITY_POS     8
#define R_RX_DONE_BIT      0x00000080
#define R_RX_DONE_POS      7
#define R_TX_ABRT_BIT      0x00000040
#define R_TX_ABRT_POS      6
#define R_RD_REQ_BIT       0x00000020
#define R_RD_REQ_POS       5
#define R_TX_EMPTY_BIT     0x00000010
#define R_TX_EMPTY_POS     4
#define R_TX_OVER_BIT      0x00000008
#define R_TX_OVER_POS      3
#define R_RX_FULL_BIT      0x00000004
#define R_RX_FULL_POS      2
#define R_RX_OVER_BIT      0x00000002
#define R_RX_OVER_POS      1
#define R_RX_UNDER_BIT     0x00000001
#define R_RX_UNDER_POS     0

#define R_GEN_CALL_RST     0x0
#define R_START_DET_RST    0x0
#define R_STOP_DET_RST     0x0
#define R_ACTIVITY_RST     0x0
#define R_RX_DONE_RST      0x0
#define R_TX_ABRT_RST      0x0
#define R_RD_REQ_RST       0x0
#define R_TX_EMPTY_RST     0x0
#define R_TX_OVER_RST      0x0
#define R_RX_FULL_RST      0x0
#define R_RX_OVER_RST      0x0
#define R_RX_UNDER_RST     0x0

__INLINE void i2c_raw_intr_stat_unpack(uint8_t* r_gen_call, uint8_t* r_start_det, uint8_t* r_stop_det, uint8_t* r_activity, uint8_t* r_rx_done, uint8_t* r_tx_abrt, uint8_t* r_rd_req, uint8_t* r_tx_empty, uint8_t* r_tx_over, uint8_t* r_rx_full, uint8_t* r_rx_over, uint8_t* r_rx_under)
{
    uint32_t localVal = I2C_RAW_INTR_STAT_REG;

    *r_gen_call = (localVal & 0x00000800) >> 11;
    *r_start_det = (localVal & 0x00000400) >> 10;
    *r_stop_det = (localVal & 0x00000200) >> 9;
    *r_activity = (localVal & 0x00000100) >> 8;
    *r_rx_done = (localVal & 0x00000080) >> 7;
    *r_tx_abrt = (localVal & 0x00000040) >> 6;
    *r_rd_req = (localVal & 0x00000020) >> 5;
    *r_tx_empty = (localVal & 0x00000010) >> 4;
    *r_tx_over = (localVal & 0x00000008) >> 3;
    *r_rx_full = (localVal & 0x00000004) >> 2;
    *r_rx_over = (localVal & 0x00000002) >> 1;
    *r_rx_under = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t i2c_raw_intr_stat__r_gen_call__getf(void)
{
    uint32_t localVal = I2C_RAW_INTR_STAT_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE uint8_t i2c_raw_intr_stat__r_start_det__getf(void)
{
    uint32_t localVal = I2C_RAW_INTR_STAT_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE uint8_t i2c_raw_intr_stat__r_stop_det__getf(void)
{
    uint32_t localVal = I2C_RAW_INTR_STAT_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE uint8_t i2c_raw_intr_stat__r_activity__getf(void)
{
    uint32_t localVal = I2C_RAW_INTR_STAT_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE uint8_t i2c_raw_intr_stat__r_rx_done__getf(void)
{
    uint32_t localVal = I2C_RAW_INTR_STAT_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE uint8_t i2c_raw_intr_stat__r_tx_abrt__getf(void)
{
    uint32_t localVal = I2C_RAW_INTR_STAT_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE uint8_t i2c_raw_intr_stat__r_rd_req__getf(void)
{
    uint32_t localVal = I2C_RAW_INTR_STAT_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE uint8_t i2c_raw_intr_stat__r_tx_empty__getf(void)
{
    uint32_t localVal = I2C_RAW_INTR_STAT_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE uint8_t i2c_raw_intr_stat__r_tx_over__getf(void)
{
    uint32_t localVal = I2C_RAW_INTR_STAT_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE uint8_t i2c_raw_intr_stat__r_rx_full__getf(void)
{
    uint32_t localVal = I2C_RAW_INTR_STAT_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE uint8_t i2c_raw_intr_stat__r_rx_over__getf(void)
{
    uint32_t localVal = I2C_RAW_INTR_STAT_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t i2c_raw_intr_stat__r_rx_under__getf(void)
{
    uint32_t localVal = I2C_RAW_INTR_STAT_REG;
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief I2C_RX_TL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:00                RX_TL   0x0
 * </pre>
 */
#define I2C_RX_TL_REG    (*(volatile uint32_t *)(0x40006038))
#define I2C_RX_TL_ADDR   0x40006038
#define I2C_RX_TL_OFFSET 0x00000038

__INLINE uint32_t i2c_rx_tl_get(void)
{
    return I2C_RX_TL_REG;
}

__INLINE void i2c_rx_tl_set(uint32_t value)
{
    I2C_RX_TL_REG = value;
}

// field definitions
#define RX_TL_MASK   0x000000FF
#define RX_TL_LSB    0
#define RX_TL_WIDTH  0x00000008

#define RX_TL_RST    0x0

__INLINE uint8_t i2c_rx_tl__rx_tl__getf(void)
{
    uint32_t localVal = I2C_RX_TL_REG;
    ASSERT_ERR((localVal & ~0x000000FF) == 0);
    return (localVal >> 0);
}

__INLINE void i2c_rx_tl__rx_tl__setf(uint8_t rx_tl)
{
    ASSERT_ERR(((rx_tl << 0) & ~0x000000FF) == 0);
    I2C_RX_TL_REG = rx_tl << 0;
}

/**
 * @brief I2C_TX_TL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:00                TX_TL   0x0
 * </pre>
 */
#define I2C_TX_TL_REG    (*(volatile uint32_t *)(0x4000603C))
#define I2C_TX_TL_ADDR   0x4000603C
#define I2C_TX_TL_OFFSET 0x0000003C

__INLINE uint32_t i2c_tx_tl_get(void)
{
    return I2C_TX_TL_REG;
}

__INLINE void i2c_tx_tl_set(uint32_t value)
{
    I2C_TX_TL_REG = value;
}

// field definitions
#define TX_TL_MASK   0x000000FF
#define TX_TL_LSB    0
#define TX_TL_WIDTH  0x00000008

#define TX_TL_RST    0x0

__INLINE uint8_t i2c_tx_tl__tx_tl__getf(void)
{
    uint32_t localVal = I2C_TX_TL_REG;
    ASSERT_ERR((localVal & ~0x000000FF) == 0);
    return (localVal >> 0);
}

__INLINE void i2c_tx_tl__tx_tl__setf(uint8_t tx_tl)
{
    ASSERT_ERR(((tx_tl << 0) & ~0x000000FF) == 0);
    I2C_TX_TL_REG = tx_tl << 0;
}

/**
 * @brief I2C_CLR_INTR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00             CLR_INTR   0
 * </pre>
 */
#define I2C_CLR_INTR_REG    (*(volatile uint32_t *)(0x40006040))
#define I2C_CLR_INTR_ADDR   0x40006040
#define I2C_CLR_INTR_OFFSET 0x00000040

__INLINE uint32_t i2c_clr_intr_get(void)
{
    return I2C_CLR_INTR_REG;
}

// field definitions
#define CLR_INTR_BIT    0x00000001
#define CLR_INTR_POS    0

#define CLR_INTR_RST    0x0

__INLINE uint8_t i2c_clr_intr__clr_intr__getf(void)
{
    uint32_t localVal = I2C_CLR_INTR_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief I2C_CLR_RX_UNDER register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00         CLR_RX_UNDER   0
 * </pre>
 */
#define I2C_CLR_RX_UNDER_REG    (*(volatile uint32_t *)(0x40006044))
#define I2C_CLR_RX_UNDER_ADDR   0x40006044
#define I2C_CLR_RX_UNDER_OFFSET 0x00000044

__INLINE uint32_t i2c_clr_rx_under_get(void)
{
    return I2C_CLR_RX_UNDER_REG;
}

// field definitions
#define CLR_RX_UNDER_BIT    0x00000001
#define CLR_RX_UNDER_POS    0

#define CLR_RX_UNDER_RST    0x0

__INLINE uint8_t i2c_clr_rx_under__clr_rx_under__getf(void)
{
    uint32_t localVal = I2C_CLR_RX_UNDER_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief I2C_CLR_RX_OVER register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00          CLR_RX_OVER   0
 * </pre>
 */
#define I2C_CLR_RX_OVER_REG    (*(volatile uint32_t *)(0x40006048))
#define I2C_CLR_RX_OVER_ADDR   0x40006048
#define I2C_CLR_RX_OVER_OFFSET 0x00000048

__INLINE uint32_t i2c_clr_rx_over_get(void)
{
    return I2C_CLR_RX_OVER_REG;
}

// field definitions
#define CLR_RX_OVER_BIT    0x00000001
#define CLR_RX_OVER_POS    0

#define CLR_RX_OVER_RST    0x0

__INLINE uint8_t i2c_clr_rx_over__clr_rx_over__getf(void)
{
    uint32_t localVal = I2C_CLR_RX_OVER_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief I2C_CLR_TX_OVER register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00          CLR_TX_OVER   0
 * </pre>
 */
#define I2C_CLR_TX_OVER_REG    (*(volatile uint32_t *)(0x4000604C))
#define I2C_CLR_TX_OVER_ADDR   0x4000604C
#define I2C_CLR_TX_OVER_OFFSET 0x0000004C

__INLINE uint32_t i2c_clr_tx_over_get(void)
{
    return I2C_CLR_TX_OVER_REG;
}

// field definitions
#define CLR_TX_OVER_BIT    0x00000001
#define CLR_TX_OVER_POS    0

#define CLR_TX_OVER_RST    0x0

__INLINE uint8_t i2c_clr_tx_over__clr_tx_over__getf(void)
{
    uint32_t localVal = I2C_CLR_TX_OVER_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief I2C_CLR_RD_REQ register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00           CLR_RD_REQ   0
 * </pre>
 */
#define I2C_CLR_RD_REQ_REG    (*(volatile uint32_t *)(0x40006050))
#define I2C_CLR_RD_REQ_ADDR   0x40006050
#define I2C_CLR_RD_REQ_OFFSET 0x00000050

__INLINE uint32_t i2c_clr_rd_req_get(void)
{
    return I2C_CLR_RD_REQ_REG;
}

// field definitions
#define CLR_RD_REQ_BIT    0x00000001
#define CLR_RD_REQ_POS    0

#define CLR_RD_REQ_RST    0x0

__INLINE uint8_t i2c_clr_rd_req__clr_rd_req__getf(void)
{
    uint32_t localVal = I2C_CLR_RD_REQ_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief I2C_CLR_TX_ABRT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00          CLR_TX_ABRT   0
 * </pre>
 */
#define I2C_CLR_TX_ABRT_REG    (*(volatile uint32_t *)(0x40006054))
#define I2C_CLR_TX_ABRT_ADDR   0x40006054
#define I2C_CLR_TX_ABRT_OFFSET 0x00000054

__INLINE uint32_t i2c_clr_tx_abrt_get(void)
{
    return I2C_CLR_TX_ABRT_REG;
}

// field definitions
#define CLR_TX_ABRT_BIT    0x00000001
#define CLR_TX_ABRT_POS    0

#define CLR_TX_ABRT_RST    0x0

__INLINE uint8_t i2c_clr_tx_abrt__clr_tx_abrt__getf(void)
{
    uint32_t localVal = I2C_CLR_TX_ABRT_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief I2C_CLR_RX_DONE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00          CLR_RX_DONE   0
 * </pre>
 */
#define I2C_CLR_RX_DONE_REG    (*(volatile uint32_t *)(0x40006058))
#define I2C_CLR_RX_DONE_ADDR   0x40006058
#define I2C_CLR_RX_DONE_OFFSET 0x00000058

__INLINE uint32_t i2c_clr_rx_done_get(void)
{
    return I2C_CLR_RX_DONE_REG;
}

// field definitions
#define CLR_RX_DONE_BIT    0x00000001
#define CLR_RX_DONE_POS    0

#define CLR_RX_DONE_RST    0x0

__INLINE uint8_t i2c_clr_rx_done__clr_rx_done__getf(void)
{
    uint32_t localVal = I2C_CLR_RX_DONE_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief I2C_CLR_ACTIVITY register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00         CLR_ACTIVITY   0
 * </pre>
 */
#define I2C_CLR_ACTIVITY_REG    (*(volatile uint32_t *)(0x4000605C))
#define I2C_CLR_ACTIVITY_ADDR   0x4000605C
#define I2C_CLR_ACTIVITY_OFFSET 0x0000005C

__INLINE uint32_t i2c_clr_activity_get(void)
{
    return I2C_CLR_ACTIVITY_REG;
}

// field definitions
#define CLR_ACTIVITY_BIT    0x00000001
#define CLR_ACTIVITY_POS    0

#define CLR_ACTIVITY_RST    0x0

__INLINE uint8_t i2c_clr_activity__clr_activity__getf(void)
{
    uint32_t localVal = I2C_CLR_ACTIVITY_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief I2C_CLR_STOP_DET register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00         CLR_STOP_DET   0
 * </pre>
 */
#define I2C_CLR_STOP_DET_REG    (*(volatile uint32_t *)(0x40006060))
#define I2C_CLR_STOP_DET_ADDR   0x40006060
#define I2C_CLR_STOP_DET_OFFSET 0x00000060

__INLINE uint32_t i2c_clr_stop_det_get(void)
{
    return I2C_CLR_STOP_DET_REG;
}

// field definitions
#define CLR_STOP_DET_BIT    0x00000001
#define CLR_STOP_DET_POS    0

#define CLR_STOP_DET_RST    0x0

__INLINE uint8_t i2c_clr_stop_det__clr_stop_det__getf(void)
{
    uint32_t localVal = I2C_CLR_STOP_DET_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief I2C_CLR_START_DET register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00        CLR_START_DET   0
 * </pre>
 */
#define I2C_CLR_START_DET_REG    (*(volatile uint32_t *)(0x40006064))
#define I2C_CLR_START_DET_ADDR   0x40006064
#define I2C_CLR_START_DET_OFFSET 0x00000064

__INLINE uint32_t i2c_clr_start_det_get(void)
{
    return I2C_CLR_START_DET_REG;
}

// field definitions
#define CLR_START_DET_BIT    0x00000001
#define CLR_START_DET_POS    0

#define CLR_START_DET_RST    0x0

__INLINE uint8_t i2c_clr_start_det__clr_start_det__getf(void)
{
    uint32_t localVal = I2C_CLR_START_DET_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief I2C_CLR_GEN_CALL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00         CLR_GEN_CALL   0
 * </pre>
 */
#define I2C_CLR_GEN_CALL_REG    (*(volatile uint32_t *)(0x40006068))
#define I2C_CLR_GEN_CALL_ADDR   0x40006068
#define I2C_CLR_GEN_CALL_OFFSET 0x00000068

__INLINE uint32_t i2c_clr_gen_call_get(void)
{
    return I2C_CLR_GEN_CALL_REG;
}

// field definitions
#define CLR_GEN_CALL_BIT    0x00000001
#define CLR_GEN_CALL_POS    0

#define CLR_GEN_CALL_RST    0x0

__INLINE uint8_t i2c_clr_gen_call__clr_gen_call__getf(void)
{
    uint32_t localVal = I2C_CLR_GEN_CALL_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

/**
 * @brief I2C_ENABLE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00               ENABLE   0
 * </pre>
 */
#define I2C_ENABLE_REG    (*(volatile uint32_t *)(0x4000606C))
#define I2C_ENABLE_ADDR   0x4000606C
#define I2C_ENABLE_OFFSET 0x0000006C

__INLINE uint32_t i2c_enable_get(void)
{
    return I2C_ENABLE_REG;
}

__INLINE void i2c_enable_set(uint32_t value)
{
    I2C_ENABLE_REG = value;
}

// field definitions
#define ENABLE_BIT    0x00000001
#define ENABLE_POS    0

#define ENABLE_RST    0x0

__INLINE uint8_t i2c_enable__enable__getf(void)
{
    uint32_t localVal = I2C_ENABLE_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void i2c_enable__enable__setf(uint8_t enable)
{
    ASSERT_ERR(((enable << 0) & ~0x00000001) == 0);
    I2C_ENABLE_REG = enable << 0;
}

/**
 * @brief I2C_STATUS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04                  RFF   0
 *     03                 RFNE   0
 *     02                  TFE   0
 *     01                 TFNF   0
 *     00         i2c_ACTIVITY   0
 * </pre>
 */
#define I2C_STATUS_REG    (*(volatile uint32_t *)(0x40006070))
#define I2C_STATUS_ADDR   0x40006070
#define I2C_STATUS_OFFSET 0x00000070

__INLINE uint32_t i2c_status_get(void)
{
    return I2C_STATUS_REG;
}

// field definitions
#define RFF_BIT              0x00000010
#define RFF_POS              4
#define RFNE_BIT             0x00000008
#define RFNE_POS             3
#define TFE_BIT              0x00000004
#define TFE_POS              2
#define TFNF_BIT             0x00000002
#define TFNF_POS             1
#define I2C_ACTIVITY_BIT     0x00000001
#define I2C_ACTIVITY_POS     0

#define RFF_RST              0x0
#define RFNE_RST             0x0
#define TFE_RST              0x0
#define TFNF_RST             0x0
#define I_2C_ACTIVITY_RST    0x0

__INLINE void i2c_status_unpack(uint8_t* rff, uint8_t* rfne, uint8_t* tfe, uint8_t* tfnf, uint8_t* i2c_activity)
{
    uint32_t localVal = I2C_STATUS_REG;

    *rff = (localVal & 0x00000010) >> 4;
    *rfne = (localVal & 0x00000008) >> 3;
    *tfe = (localVal & 0x00000004) >> 2;
    *tfnf = (localVal & 0x00000002) >> 1;
    *i2c_activity = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t i2c_status__rff__getf(void)
{
    uint32_t localVal = I2C_STATUS_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE uint8_t i2c_status__rfne__getf(void)
{
    uint32_t localVal = I2C_STATUS_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE uint8_t i2c_status__tfe__getf(void)
{
    uint32_t localVal = I2C_STATUS_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE uint8_t i2c_status__tfnf__getf(void)
{
    uint32_t localVal = I2C_STATUS_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t i2c_status__i_2c_activity__getf(void)
{
    uint32_t localVal = I2C_STATUS_REG;
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief I2C_TXFLR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  04:00                TXFLR   0x0
 * </pre>
 */
#define I2C_TXFLR_REG    (*(volatile uint32_t *)(0x40006074))
#define I2C_TXFLR_ADDR   0x40006074
#define I2C_TXFLR_OFFSET 0x00000074

__INLINE uint32_t i2c_txflr_get(void)
{
    return I2C_TXFLR_REG;
}

// field definitions
#define TXFLR_MASK   0x0000001F
#define TXFLR_LSB    0
#define TXFLR_WIDTH  0x00000005

#define TXFLR_RST    0x0

__INLINE uint8_t i2c_txflr__txflr__getf(void)
{
    uint32_t localVal = I2C_TXFLR_REG;
    ASSERT_ERR((localVal & ~0x0000001F) == 0);
    return (localVal >> 0);
}

/**
 * @brief I2C_RXFLR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  04:00                RXFLR   0x0
 * </pre>
 */
#define I2C_RXFLR_REG    (*(volatile uint32_t *)(0x40006078))
#define I2C_RXFLR_ADDR   0x40006078
#define I2C_RXFLR_OFFSET 0x00000078

__INLINE uint32_t i2c_rxflr_get(void)
{
    return I2C_RXFLR_REG;
}

// field definitions
#define RXFLR_MASK   0x0000001F
#define RXFLR_LSB    0
#define RXFLR_WIDTH  0x00000005

#define RXFLR_RST    0x0

__INLINE uint8_t i2c_rxflr__rxflr__getf(void)
{
    uint32_t localVal = I2C_RXFLR_REG;
    ASSERT_ERR((localVal & ~0x0000001F) == 0);
    return (localVal >> 0);
}

/**
 * @brief I2C_SDA_HOLD register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00         I2C_SDA_HOLD   0x0
 * </pre>
 */
#define I2C_SDA_HOLD_REG    (*(volatile uint32_t *)(0x4000607C))
#define I2C_SDA_HOLD_ADDR   0x4000607C
#define I2C_SDA_HOLD_OFFSET 0x0000007C

__INLINE uint32_t i2c_sda_hold_get(void)
{
    return I2C_SDA_HOLD_REG;
}

__INLINE void i2c_sda_hold_set(uint32_t value)
{
    I2C_SDA_HOLD_REG = value;
}

// field definitions
#define I2C_SDA_HOLD_MASK   0x0000FFFF
#define I2C_SDA_HOLD_LSB    0
#define I2C_SDA_HOLD_WIDTH  0x00000010

#define I2C_SDA_HOLD_RST    0x0

__INLINE uint16_t i2c_sda_hold__getf(void)
{
    uint32_t localVal = I2C_SDA_HOLD_REG;
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

__INLINE void i2c_sda_hold__setf(uint16_t i2c_sda_hold)
{
    ASSERT_ERR(((i2c_sda_hold << 0) & ~0x0000FFFF) == 0);
    I2C_SDA_HOLD_REG = i2c_sda_hold << 0;
}

/**
 * @brief I2C_TX_ABRT_SOURCE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     12            ABRT_LOST   0
 *     11      ABRT_MASTER_DIS   0
 *     10   ABRT_10B_RD_NORSTRT   0
 *     09   ABRT_SBYTE_NORSTRT   0
 *     07    ABRT_SBYTE_ACKDET   0
 *     05      ABRT_GCALL_READ   0
 *     04     ABRT_GCALL_NOACK   0
 *     03    ABRT_TXDATA_NOACK   0
 *     02   ABRT_10ADDR2_NOACK   0
 *     01   ABRT_10ADDR1_NOACK   0
 *     00   ABRT_7B_ADDR_NOACK   0
 * </pre>
 */
#define I2C_TX_ABRT_SOURCE_REG    (*(volatile uint32_t *)(0x40006080))
#define I2C_TX_ABRT_SOURCE_ADDR   0x40006080
#define I2C_TX_ABRT_SOURCE_OFFSET 0x00000080

__INLINE uint32_t i2c_tx_abrt_source_get(void)
{
    return I2C_TX_ABRT_SOURCE_REG;
}

__INLINE void i2c_tx_abrt_source_set(uint32_t value)
{
    I2C_TX_ABRT_SOURCE_REG = value;
}

// field definitions
#define ABRT_LOST_BIT              0x00001000
#define ABRT_LOST_POS              12
#define ABRT_MASTER_DIS_BIT        0x00000800
#define ABRT_MASTER_DIS_POS        11
#define ABRT_10B_RD_NORSTRT_BIT    0x00000400
#define ABRT_10B_RD_NORSTRT_POS    10
#define ABRT_SBYTE_NORSTRT_BIT     0x00000200
#define ABRT_SBYTE_NORSTRT_POS     9
#define ABRT_SBYTE_ACKDET_BIT      0x00000080
#define ABRT_SBYTE_ACKDET_POS      7
#define ABRT_GCALL_READ_BIT        0x00000020
#define ABRT_GCALL_READ_POS        5
#define ABRT_GCALL_NOACK_BIT       0x00000010
#define ABRT_GCALL_NOACK_POS       4
#define ABRT_TXDATA_NOACK_BIT      0x00000008
#define ABRT_TXDATA_NOACK_POS      3
#define ABRT_10ADDR2_NOACK_BIT     0x00000004
#define ABRT_10ADDR2_NOACK_POS     2
#define ABRT_10ADDR1_NOACK_BIT     0x00000002
#define ABRT_10ADDR1_NOACK_POS     1
#define ABRT_7B_ADDR_NOACK_BIT     0x00000001
#define ABRT_7B_ADDR_NOACK_POS     0

#define ABRT_LOST_RST              0x0
#define ABRT_MASTER_DIS_RST        0x0
#define ABRT_10B_RD_NORSTRT_RST    0x0
#define ABRT_SBYTE_NORSTRT_RST     0x0
#define ABRT_SBYTE_ACKDET_RST      0x0
#define ABRT_GCALL_READ_RST        0x0
#define ABRT_GCALL_NOACK_RST       0x0
#define ABRT_TXDATA_NOACK_RST      0x0
#define ABRT_10ADDR2_NOACK_RST     0x0
#define ABRT_10ADDR1_NOACK_RST     0x0
#define ABRT_7B_ADDR_NOACK_RST     0x0

__INLINE void i2c_tx_abrt_source_pack(uint8_t abrt_lost, uint8_t abrt_master_dis, uint8_t abrt_10b_rd_norstrt, uint8_t abrt_sbyte_norstrt, uint8_t abrt_sbyte_ackdet, uint8_t abrt_gcall_read, uint8_t abrt_gcall_noack, uint8_t abrt_txdata_noack, uint8_t abrt_10addr2_noack, uint8_t abrt_10addr1_noack, uint8_t abrt_7b_addr_noack)
{
    ASSERT_ERR(((abrt_lost << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((abrt_master_dis << 11) & ~0x00000800) == 0);
    ASSERT_ERR(((abrt_10b_rd_norstrt << 10) & ~0x00000400) == 0);
    ASSERT_ERR(((abrt_sbyte_norstrt << 9) & ~0x00000200) == 0);
    ASSERT_ERR(((abrt_sbyte_ackdet << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((abrt_gcall_read << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((abrt_gcall_noack << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((abrt_txdata_noack << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((abrt_10addr2_noack << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((abrt_10addr1_noack << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((abrt_7b_addr_noack << 0) & ~0x00000001) == 0);
    I2C_TX_ABRT_SOURCE_REG =  (abrt_lost << 12) | (abrt_master_dis << 11) | (abrt_10b_rd_norstrt << 10) | (abrt_sbyte_norstrt << 9) | (abrt_sbyte_ackdet << 7) | (abrt_gcall_read << 5) | (abrt_gcall_noack << 4) | (abrt_txdata_noack << 3) | (abrt_10addr2_noack << 2) | (abrt_10addr1_noack << 1) | (abrt_7b_addr_noack << 0);
}

__INLINE void i2c_tx_abrt_source_unpack(uint8_t* abrt_lost, uint8_t* abrt_master_dis, uint8_t* abrt_10b_rd_norstrt, uint8_t* abrt_sbyte_norstrt, uint8_t* abrt_sbyte_ackdet, uint8_t* abrt_gcall_read, uint8_t* abrt_gcall_noack, uint8_t* abrt_txdata_noack, uint8_t* abrt_10addr2_noack, uint8_t* abrt_10addr1_noack, uint8_t* abrt_7b_addr_noack)
{
    uint32_t localVal = I2C_TX_ABRT_SOURCE_REG;

    *abrt_lost = (localVal & 0x00001000) >> 12;
    *abrt_master_dis = (localVal & 0x00000800) >> 11;
    *abrt_10b_rd_norstrt = (localVal & 0x00000400) >> 10;
    *abrt_sbyte_norstrt = (localVal & 0x00000200) >> 9;
    *abrt_sbyte_ackdet = (localVal & 0x00000080) >> 7;
    *abrt_gcall_read = (localVal & 0x00000020) >> 5;
    *abrt_gcall_noack = (localVal & 0x00000010) >> 4;
    *abrt_txdata_noack = (localVal & 0x00000008) >> 3;
    *abrt_10addr2_noack = (localVal & 0x00000004) >> 2;
    *abrt_10addr1_noack = (localVal & 0x00000002) >> 1;
    *abrt_7b_addr_noack = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t i2c_tx_abrt_source__abrt_lost__getf(void)
{
    uint32_t localVal = I2C_TX_ABRT_SOURCE_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void i2c_tx_abrt_source__abrt_lost__setf(uint8_t abrt_lost)
{
    ASSERT_ERR(((abrt_lost << 12) & ~0x00001000) == 0);
    I2C_TX_ABRT_SOURCE_REG = (I2C_TX_ABRT_SOURCE_REG & ~0x00001000) | (abrt_lost << 12);
}

__INLINE uint8_t i2c_tx_abrt_source__abrt_master_dis__getf(void)
{
    uint32_t localVal = I2C_TX_ABRT_SOURCE_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE void i2c_tx_abrt_source__abrt_master_dis__setf(uint8_t abrt_master_dis)
{
    ASSERT_ERR(((abrt_master_dis << 11) & ~0x00000800) == 0);
    I2C_TX_ABRT_SOURCE_REG = (I2C_TX_ABRT_SOURCE_REG & ~0x00000800) | (abrt_master_dis << 11);
}

__INLINE uint8_t i2c_tx_abrt_source__abrt_10b_rd_norstrt__getf(void)
{
    uint32_t localVal = I2C_TX_ABRT_SOURCE_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE void i2c_tx_abrt_source__abrt_10b_rd_norstrt__setf(uint8_t abrt_10b_rd_norstrt)
{
    ASSERT_ERR(((abrt_10b_rd_norstrt << 10) & ~0x00000400) == 0);
    I2C_TX_ABRT_SOURCE_REG = (I2C_TX_ABRT_SOURCE_REG & ~0x00000400) | (abrt_10b_rd_norstrt << 10);
}

__INLINE uint8_t i2c_tx_abrt_source__abrt_sbyte_norstrt__getf(void)
{
    uint32_t localVal = I2C_TX_ABRT_SOURCE_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE void i2c_tx_abrt_source__abrt_sbyte_norstrt__setf(uint8_t abrt_sbyte_norstrt)
{
    ASSERT_ERR(((abrt_sbyte_norstrt << 9) & ~0x00000200) == 0);
    I2C_TX_ABRT_SOURCE_REG = (I2C_TX_ABRT_SOURCE_REG & ~0x00000200) | (abrt_sbyte_norstrt << 9);
}

__INLINE uint8_t i2c_tx_abrt_source__abrt_sbyte_ackdet__getf(void)
{
    uint32_t localVal = I2C_TX_ABRT_SOURCE_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void i2c_tx_abrt_source__abrt_sbyte_ackdet__setf(uint8_t abrt_sbyte_ackdet)
{
    ASSERT_ERR(((abrt_sbyte_ackdet << 7) & ~0x00000080) == 0);
    I2C_TX_ABRT_SOURCE_REG = (I2C_TX_ABRT_SOURCE_REG & ~0x00000080) | (abrt_sbyte_ackdet << 7);
}

__INLINE uint8_t i2c_tx_abrt_source__abrt_gcall_read__getf(void)
{
    uint32_t localVal = I2C_TX_ABRT_SOURCE_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void i2c_tx_abrt_source__abrt_gcall_read__setf(uint8_t abrt_gcall_read)
{
    ASSERT_ERR(((abrt_gcall_read << 5) & ~0x00000020) == 0);
    I2C_TX_ABRT_SOURCE_REG = (I2C_TX_ABRT_SOURCE_REG & ~0x00000020) | (abrt_gcall_read << 5);
}

__INLINE uint8_t i2c_tx_abrt_source__abrt_gcall_noack__getf(void)
{
    uint32_t localVal = I2C_TX_ABRT_SOURCE_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void i2c_tx_abrt_source__abrt_gcall_noack__setf(uint8_t abrt_gcall_noack)
{
    ASSERT_ERR(((abrt_gcall_noack << 4) & ~0x00000010) == 0);
    I2C_TX_ABRT_SOURCE_REG = (I2C_TX_ABRT_SOURCE_REG & ~0x00000010) | (abrt_gcall_noack << 4);
}

__INLINE uint8_t i2c_tx_abrt_source__abrt_txdata_noack__getf(void)
{
    uint32_t localVal = I2C_TX_ABRT_SOURCE_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void i2c_tx_abrt_source__abrt_txdata_noack__setf(uint8_t abrt_txdata_noack)
{
    ASSERT_ERR(((abrt_txdata_noack << 3) & ~0x00000008) == 0);
    I2C_TX_ABRT_SOURCE_REG = (I2C_TX_ABRT_SOURCE_REG & ~0x00000008) | (abrt_txdata_noack << 3);
}

__INLINE uint8_t i2c_tx_abrt_source__abrt_10addr2_noack__getf(void)
{
    uint32_t localVal = I2C_TX_ABRT_SOURCE_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void i2c_tx_abrt_source__abrt_10addr2_noack__setf(uint8_t abrt_10addr2_noack)
{
    ASSERT_ERR(((abrt_10addr2_noack << 2) & ~0x00000004) == 0);
    I2C_TX_ABRT_SOURCE_REG = (I2C_TX_ABRT_SOURCE_REG & ~0x00000004) | (abrt_10addr2_noack << 2);
}

__INLINE uint8_t i2c_tx_abrt_source__abrt_10addr1_noack__getf(void)
{
    uint32_t localVal = I2C_TX_ABRT_SOURCE_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void i2c_tx_abrt_source__abrt_10addr1_noack__setf(uint8_t abrt_10addr1_noack)
{
    ASSERT_ERR(((abrt_10addr1_noack << 1) & ~0x00000002) == 0);
    I2C_TX_ABRT_SOURCE_REG = (I2C_TX_ABRT_SOURCE_REG & ~0x00000002) | (abrt_10addr1_noack << 1);
}

__INLINE uint8_t i2c_tx_abrt_source__abrt_7b_addr_noack__getf(void)
{
    uint32_t localVal = I2C_TX_ABRT_SOURCE_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void i2c_tx_abrt_source__abrt_7b_addr_noack__setf(uint8_t abrt_7b_addr_noack)
{
    ASSERT_ERR(((abrt_7b_addr_noack << 0) & ~0x00000001) == 0);
    I2C_TX_ABRT_SOURCE_REG = (I2C_TX_ABRT_SOURCE_REG & ~0x00000001) | (abrt_7b_addr_noack << 0);
}


#endif // _xl_REG_I2C_H_

