#ifndef _xl_REG_GPIO_H_
#define _xl_REG_GPIO_H_

#include <stdint.h>

#define xl_REG_GPIO_BASE_ADDR 0x40001000

#define xl_REG_GPIO_DECODING_MASK 0x000003FF
#define GPIO_REG_SIZE 0x04

/**
 * @brief GPIO_PORT_DR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:16                DR_WE   0x0
 *  15:00                   DR   0x0
 * </pre>
 */
#define GPIO_PORT_DR_REG(i)    (*(volatile uint32_t *)(0x40001000 + i*GPIO_REG_SIZE))
#define GPIO_PORT_DR_ADDR(i)   (0x40001000 + i*GPIO_REG_SIZE)
#define GPIO_PORT_DR_OFFSET 0x00000000

__INLINE uint32_t gpio_port_dr_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    return GPIO_PORT_DR_REG(reg_idx);
}

__INLINE void gpio_port_dr_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 1);
    GPIO_PORT_DR_REG(reg_idx) = value;
}

// field definitions
#define DR_WE_MASK   0xFFFF0000
#define DR_WE_LSB    16
#define DR_WE_WIDTH  0x00000010
#define DR_MASK      0x0000FFFF
#define DR_LSB       0
#define DR_WIDTH     0x00000010

#define DR_WE_RST    0x0
#define DR_RST       0x0

__INLINE void gpio_port_dr_pack(uint32_t reg_idx, uint16_t drwe, uint16_t dr)
{
    ASSERT_ERR(reg_idx <= 1);
    ASSERT_ERR(((drwe << 16) & ~0xFFFF0000) == 0);
    ASSERT_ERR(((dr << 0) & ~0x0000FFFF) == 0);
    GPIO_PORT_DR_REG(reg_idx) =  (drwe << 16) | (dr << 0);
}

__INLINE void gpio_port_dr_unpack(uint32_t reg_idx, uint16_t* drwe, uint16_t* dr)
{
    ASSERT_ERR(reg_idx <= 1);
    uint32_t localVal = GPIO_PORT_DR_REG(reg_idx);

    *drwe = (localVal & 0xFFFF0000) >> 16;
    *dr = (localVal & 0x0000FFFF) >> 0;
}

__INLINE void gpio_port_dr__dr_we__setf(uint32_t reg_idx, uint16_t drwe)
{
    ASSERT_ERR(reg_idx <= 1);
    ASSERT_ERR(((drwe << 16) & ~0xFFFF0000) == 0);
    GPIO_PORT_DR_REG(reg_idx) = (GPIO_PORT_DR_REG(reg_idx) & ~0xFFFF0000) | (drwe << 16);
}

__INLINE uint16_t gpio_port_dr__dr__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    uint32_t localVal = GPIO_PORT_DR_REG(reg_idx);
    return ((localVal & 0x0000FFFF) >> 0);
}

__INLINE void gpio_port_dr__dr__setf(uint32_t reg_idx, uint16_t dr)
{
    ASSERT_ERR(reg_idx <= 1);
    ASSERT_ERR(((dr << 0) & ~0x0000FFFF) == 0);
    GPIO_PORT_DR_REG(reg_idx) = (GPIO_PORT_DR_REG(reg_idx) & ~0x0000FFFF) | (dr << 0);
}

/**
 * @brief GPIO_PORT_DDR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:16               DDR_WE   0x0
 *  15:00                  DDR   0x0
 * </pre>
 */
#define GPIO_PORT_DDR_REG(i)    (*(volatile uint32_t *)(0x40001020 + i*GPIO_REG_SIZE))
#define GPIO_PORT_DDR_ADDR(i)   (0x40001020 + i*GPIO_REG_SIZE)
#define GPIO_PORT_DDR_OFFSET 0x00000020

__INLINE uint32_t gpio_port_ddr_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    return GPIO_PORT_DDR_REG(reg_idx);
}

__INLINE void gpio_port_ddr_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 1);
    GPIO_PORT_DDR_REG(reg_idx) = value;
}

// field definitions
#define DDR_WE_MASK   0xFFFF0000
#define DDR_WE_LSB    16
#define DDR_WE_WIDTH  0x00000010
#define DDR_MASK      0x0000FFFF
#define DDR_LSB       0
#define DDR_WIDTH     0x00000010

#define DDR_WE_RST    0x0
#define DDR_RST       0x0

__INLINE void gpio_port_ddr_pack(uint32_t reg_idx, uint16_t ddrwe, uint16_t ddr)
{
    ASSERT_ERR(reg_idx <= 1);
    ASSERT_ERR(((ddrwe << 16) & ~0xFFFF0000) == 0);
    ASSERT_ERR(((ddr << 0) & ~0x0000FFFF) == 0);
    GPIO_PORT_DDR_REG(reg_idx) =  (ddrwe << 16) | (ddr << 0);
}

__INLINE void gpio_port_ddr_unpack(uint32_t reg_idx, uint16_t* ddrwe, uint16_t* ddr)
{
    ASSERT_ERR(reg_idx <= 1);
    uint32_t localVal = GPIO_PORT_DDR_REG(reg_idx);

    *ddrwe = (localVal & 0xFFFF0000) >> 16;
    *ddr = (localVal & 0x0000FFFF) >> 0;
}

__INLINE void gpio_port_ddr__ddr_we__setf(uint32_t reg_idx, uint16_t ddrwe)
{
    ASSERT_ERR(reg_idx <= 1);
    ASSERT_ERR(((ddrwe << 16) & ~0xFFFF0000) == 0);
    GPIO_PORT_DDR_REG(reg_idx) = (GPIO_PORT_DDR_REG(reg_idx) & ~0xFFFF0000) | (ddrwe << 16);
}

__INLINE uint16_t gpio_port_ddr__ddr__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    uint32_t localVal = GPIO_PORT_DDR_REG(reg_idx);
    return ((localVal & 0x0000FFFF) >> 0);
}

__INLINE void gpio_port_ddr__ddr__setf(uint32_t reg_idx, uint16_t ddr)
{
    ASSERT_ERR(reg_idx <= 1);
    ASSERT_ERR(((ddr << 0) & ~0x0000FFFF) == 0);
    GPIO_PORT_DDR_REG(reg_idx) = (GPIO_PORT_DDR_REG(reg_idx) & ~0x0000FFFF) | (ddr << 0);
}

/**
 * @brief GPIO_EXT_PORT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00                  DIN   0x0
 * </pre>
 */
#define GPIO_EXT_PORT_REG(i)    (*(volatile uint32_t *)(0x40001040 + i*GPIO_REG_SIZE))
#define GPIO_EXT_PORT_ADDR(i)   (0x40001040 + i*GPIO_REG_SIZE)
#define GPIO_EXT_PORT_OFFSET 0x00000040

__INLINE uint32_t gpio_ext_port_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    return GPIO_EXT_PORT_REG(reg_idx);
}

// field definitions
#define DIN_MASK   0xFFFFFFFF
#define DIN_LSB    0
#define DIN_WIDTH  0x00000020

#define DIN_RST    0x0

__INLINE uint32_t gpio_ext_port__din__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    uint32_t localVal = GPIO_EXT_PORT_REG(reg_idx);
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

/**
 * @brief GPIO_INTR_CTRL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  19:16              MODE_WE   0x0
 *  15:13                MODE3   0x0
 *     12             MODE_EN3   0
 *  11:09                MODE2   0x0
 *     08             MODE_EN2   0
 *  07:05                MODE1   0x0
 *     04             MODE_EN1   0
 *  03:01                MODE0   0x0
 *     00             MODE_EN0   0
 * </pre>
 */
#define GPIO_INTR_CTRL_REG(i)    (*(volatile uint32_t *)(0x40001100 + i*GPIO_REG_SIZE))
#define GPIO_INTR_CTRL_ADDR(i)   (0x40001100 + i*GPIO_REG_SIZE)
#define GPIO_INTR_CTRL_OFFSET 0x00000100

__INLINE uint32_t gpio_intr_ctrl_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 7);
    return GPIO_INTR_CTRL_REG(reg_idx);
}

__INLINE void gpio_intr_ctrl_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 7);
    GPIO_INTR_CTRL_REG(reg_idx) = value;
}

// field definitions
#define MODE_WE_MASK    0x000F0000
#define MODE_WE_LSB     16
#define MODE_WE_WIDTH   0x00000004
#define MODE3_MASK      0x0000E000
#define MODE3_LSB       13
#define MODE3_WIDTH     0x00000003
#define MODE_EN3_BIT    0x00001000
#define MODE_EN3_POS    12
#define MODE2_MASK      0x00000E00
#define MODE2_LSB       9
#define MODE2_WIDTH     0x00000003
#define MODE_EN2_BIT    0x00000100
#define MODE_EN2_POS    8
#define MODE1_MASK      0x000000E0
#define MODE1_LSB       5
#define MODE1_WIDTH     0x00000003
#define MODE_EN1_BIT    0x00000010
#define MODE_EN1_POS    4
#define MODE0_MASK      0x0000000E
#define MODE0_LSB       1
#define MODE0_WIDTH     0x00000003
#define MODE_EN0_BIT    0x00000001
#define MODE_EN0_POS    0

#define MODE_WE_RST     0x0
#define MODE3_RST       0x0
#define MODE_EN3_RST    0x0
#define MODE2_RST       0x0
#define MODE_EN2_RST    0x0
#define MODE1_RST       0x0
#define MODE_EN1_RST    0x0
#define MODE0_RST       0x0
#define MODE_EN0_RST    0x0

__INLINE void gpio_intr_ctrl_pack(uint32_t reg_idx, uint8_t modewe, uint8_t mode3, uint8_t modeen3, uint8_t mode2, uint8_t modeen2, uint8_t mode1, uint8_t modeen1, uint8_t mode0, uint8_t modeen0)
{
    ASSERT_ERR(reg_idx <= 7);
    ASSERT_ERR(((modewe << 16) & ~0x000F0000) == 0);
    ASSERT_ERR(((mode3 << 13) & ~0x0000E000) == 0);
    ASSERT_ERR(((modeen3 << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((mode2 << 9) & ~0x00000E00) == 0);
    ASSERT_ERR(((modeen2 << 8) & ~0x00000100) == 0);
    ASSERT_ERR(((mode1 << 5) & ~0x000000E0) == 0);
    ASSERT_ERR(((modeen1 << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((mode0 << 1) & ~0x0000000E) == 0);
    ASSERT_ERR(((modeen0 << 0) & ~0x00000001) == 0);
    GPIO_INTR_CTRL_REG(reg_idx) =  (modewe << 16) | (mode3 << 13) | (modeen3 << 12) | (mode2 << 9) | (modeen2 << 8) | (mode1 << 5) | (modeen1 << 4) | (mode0 << 1) | (modeen0 << 0);
}

__INLINE void gpio_intr_ctrl_unpack(uint32_t reg_idx, uint8_t* modewe, uint8_t* mode3, uint8_t* modeen3, uint8_t* mode2, uint8_t* modeen2, uint8_t* mode1, uint8_t* modeen1, uint8_t* mode0, uint8_t* modeen0)
{
    ASSERT_ERR(reg_idx <= 7);
    uint32_t localVal = GPIO_INTR_CTRL_REG(reg_idx);

    *modewe = (localVal & 0x000F0000) >> 16;
    *mode3 = (localVal & 0x0000E000) >> 13;
    *modeen3 = (localVal & 0x00001000) >> 12;
    *mode2 = (localVal & 0x00000E00) >> 9;
    *modeen2 = (localVal & 0x00000100) >> 8;
    *mode1 = (localVal & 0x000000E0) >> 5;
    *modeen1 = (localVal & 0x00000010) >> 4;
    *mode0 = (localVal & 0x0000000E) >> 1;
    *modeen0 = (localVal & 0x00000001) >> 0;
}

__INLINE void gpio_intr_ctrl__mode_we__setf(uint32_t reg_idx, uint8_t modewe)
{
    ASSERT_ERR(reg_idx <= 7);
    ASSERT_ERR(((modewe << 16) & ~0x000F0000) == 0);
    GPIO_INTR_CTRL_REG(reg_idx) = (GPIO_INTR_CTRL_REG(reg_idx) & ~0x000F0000) | (modewe << 16);
}

__INLINE uint8_t gpio_intr_ctrl__mode3__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 7);
    uint32_t localVal = GPIO_INTR_CTRL_REG(reg_idx);
    return ((localVal & 0x0000E000) >> 13);
}

__INLINE void gpio_intr_ctrl__mode3__setf(uint32_t reg_idx, uint8_t mode3)
{
    ASSERT_ERR(reg_idx <= 7);
    ASSERT_ERR(((mode3 << 13) & ~0x0000E000) == 0);
    GPIO_INTR_CTRL_REG(reg_idx) = (GPIO_INTR_CTRL_REG(reg_idx) & ~0x0000E000) | (mode3 << 13);
}

__INLINE uint8_t gpio_intr_ctrl__mode_en3__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 7);
    uint32_t localVal = GPIO_INTR_CTRL_REG(reg_idx);
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void gpio_intr_ctrl__mode_en3__setf(uint32_t reg_idx, uint8_t modeen3)
{
    ASSERT_ERR(reg_idx <= 7);
    ASSERT_ERR(((modeen3 << 12) & ~0x00001000) == 0);
    GPIO_INTR_CTRL_REG(reg_idx) = (GPIO_INTR_CTRL_REG(reg_idx) & ~0x00001000) | (modeen3 << 12);
}

__INLINE uint8_t gpio_intr_ctrl__mode2__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 7);
    uint32_t localVal = GPIO_INTR_CTRL_REG(reg_idx);
    return ((localVal & 0x00000E00) >> 9);
}

__INLINE void gpio_intr_ctrl__mode2__setf(uint32_t reg_idx, uint8_t mode2)
{
    ASSERT_ERR(reg_idx <= 7);
    ASSERT_ERR(((mode2 << 9) & ~0x00000E00) == 0);
    GPIO_INTR_CTRL_REG(reg_idx) = (GPIO_INTR_CTRL_REG(reg_idx) & ~0x00000E00) | (mode2 << 9);
}

__INLINE uint8_t gpio_intr_ctrl__mode_en2__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 7);
    uint32_t localVal = GPIO_INTR_CTRL_REG(reg_idx);
    return ((localVal & 0x00000100) >> 8);
}

__INLINE void gpio_intr_ctrl__mode_en2__setf(uint32_t reg_idx, uint8_t modeen2)
{
    ASSERT_ERR(reg_idx <= 7);
    ASSERT_ERR(((modeen2 << 8) & ~0x00000100) == 0);
    GPIO_INTR_CTRL_REG(reg_idx) = (GPIO_INTR_CTRL_REG(reg_idx) & ~0x00000100) | (modeen2 << 8);
}

__INLINE uint8_t gpio_intr_ctrl__mode1__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 7);
    uint32_t localVal = GPIO_INTR_CTRL_REG(reg_idx);
    return ((localVal & 0x000000E0) >> 5);
}

__INLINE void gpio_intr_ctrl__mode1__setf(uint32_t reg_idx, uint8_t mode1)
{
    ASSERT_ERR(reg_idx <= 7);
    ASSERT_ERR(((mode1 << 5) & ~0x000000E0) == 0);
    GPIO_INTR_CTRL_REG(reg_idx) = (GPIO_INTR_CTRL_REG(reg_idx) & ~0x000000E0) | (mode1 << 5);
}

__INLINE uint8_t gpio_intr_ctrl__mode_en1__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 7);
    uint32_t localVal = GPIO_INTR_CTRL_REG(reg_idx);
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void gpio_intr_ctrl__mode_en1__setf(uint32_t reg_idx, uint8_t modeen1)
{
    ASSERT_ERR(reg_idx <= 7);
    ASSERT_ERR(((modeen1 << 4) & ~0x00000010) == 0);
    GPIO_INTR_CTRL_REG(reg_idx) = (GPIO_INTR_CTRL_REG(reg_idx) & ~0x00000010) | (modeen1 << 4);
}

__INLINE uint8_t gpio_intr_ctrl__mode0__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 7);
    uint32_t localVal = GPIO_INTR_CTRL_REG(reg_idx);
    return ((localVal & 0x0000000E) >> 1);
}

__INLINE void gpio_intr_ctrl__mode0__setf(uint32_t reg_idx, uint8_t mode0)
{
    ASSERT_ERR(reg_idx <= 7);
    ASSERT_ERR(((mode0 << 1) & ~0x0000000E) == 0);
    GPIO_INTR_CTRL_REG(reg_idx) = (GPIO_INTR_CTRL_REG(reg_idx) & ~0x0000000E) | (mode0 << 1);
}

__INLINE uint8_t gpio_intr_ctrl__mode_en0__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 7);
    uint32_t localVal = GPIO_INTR_CTRL_REG(reg_idx);
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void gpio_intr_ctrl__mode_en0__setf(uint32_t reg_idx, uint8_t modeen0)
{
    ASSERT_ERR(reg_idx <= 7);
    ASSERT_ERR(((modeen0 << 0) & ~0x00000001) == 0);
    GPIO_INTR_CTRL_REG(reg_idx) = (GPIO_INTR_CTRL_REG(reg_idx) & ~0x00000001) | (modeen0 << 0);
}

/**
 * @brief GPIO_DEBOUNCE register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:16             DEBEN_WE   0x0
 *  15:00                DEBEN   0x0
 * </pre>
 */
#define GPIO_DEBOUNCE_REG(i)    (*(volatile uint32_t *)(0x40001180 + i*GPIO_REG_SIZE))
#define GPIO_DEBOUNCE_ADDR(i)   (0x40001180 + i*GPIO_REG_SIZE)
#define GPIO_DEBOUNCE_OFFSET 0x00000180

__INLINE uint32_t gpio_debounce_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    return GPIO_DEBOUNCE_REG(reg_idx);
}

__INLINE void gpio_debounce_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 1);
    GPIO_DEBOUNCE_REG(reg_idx) = value;
}

// field definitions
#define DEBEN_WE_MASK   0xFFFF0000
#define DEBEN_WE_LSB    16
#define DEBEN_WE_WIDTH  0x00000010
#define DEBEN_MASK      0x0000FFFF
#define DEBEN_LSB       0
#define DEBEN_WIDTH     0x00000010

#define DEBEN_WE_RST    0x0
#define DEBEN_RST       0x0

__INLINE void gpio_debounce_pack(uint32_t reg_idx, uint16_t debenwe, uint16_t deben)
{
    ASSERT_ERR(reg_idx <= 1);
    ASSERT_ERR(((debenwe << 16) & ~0xFFFF0000) == 0);
    ASSERT_ERR(((deben << 0) & ~0x0000FFFF) == 0);
    GPIO_DEBOUNCE_REG(reg_idx) =  (debenwe << 16) | (deben << 0);
}

__INLINE void gpio_debounce_unpack(uint32_t reg_idx, uint16_t* debenwe, uint16_t* deben)
{
    ASSERT_ERR(reg_idx <= 1);
    uint32_t localVal = GPIO_DEBOUNCE_REG(reg_idx);

    *debenwe = (localVal & 0xFFFF0000) >> 16;
    *deben = (localVal & 0x0000FFFF) >> 0;
}

__INLINE void gpio_debounce__deben_we__setf(uint32_t reg_idx, uint16_t debenwe)
{
    ASSERT_ERR(reg_idx <= 1);
    ASSERT_ERR(((debenwe << 16) & ~0xFFFF0000) == 0);
    GPIO_DEBOUNCE_REG(reg_idx) = (GPIO_DEBOUNCE_REG(reg_idx) & ~0xFFFF0000) | (debenwe << 16);
}

__INLINE uint16_t gpio_debounce__deben__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    uint32_t localVal = GPIO_DEBOUNCE_REG(reg_idx);
    return ((localVal & 0x0000FFFF) >> 0);
}

__INLINE void gpio_debounce__deben__setf(uint32_t reg_idx, uint16_t deben)
{
    ASSERT_ERR(reg_idx <= 1);
    ASSERT_ERR(((deben << 0) & ~0x0000FFFF) == 0);
    GPIO_DEBOUNCE_REG(reg_idx) = (GPIO_DEBOUNCE_REG(reg_idx) & ~0x0000FFFF) | (deben << 0);
}

/**
 * @brief GPIO_INTR_RAW register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00                  RAW   0x0
 * </pre>
 */
#define GPIO_INTR_RAW_REG    (*(volatile uint32_t *)(0x400011A0))
#define GPIO_INTR_RAW_ADDR   0x400011A0
#define GPIO_INTR_RAW_OFFSET 0x000001A0

__INLINE uint32_t gpio_intr_raw_get(void)
{
    return GPIO_INTR_RAW_REG;
}

// field definitions
#define RAW_MASK   0xFFFFFFFF
#define RAW_LSB    0
#define RAW_WIDTH  0x00000020

#define RAW_RST    0x0

__INLINE uint32_t gpio_intr_raw__raw__getf(void)
{
    uint32_t localVal = GPIO_INTR_RAW_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

/**
 * @brief GPIO_INTR_CLR register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00                  CLR   0x0
 * </pre>
 */
#define GPIO_INTR_CLR_REG(i)    (*(volatile uint32_t *)(0x400011B0 + i*GPIO_REG_SIZE))
#define GPIO_INTR_CLR_ADDR(i)   (0x400011B0 + i*GPIO_REG_SIZE)
#define GPIO_INTR_CLR_OFFSET 0x000001B0

__INLINE void gpio_intr_clr_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 1);
    GPIO_INTR_CLR_REG(reg_idx) = value;
}

// field definitions
#define CLR_MASK   0xFFFFFFFF
#define CLR_LSB    0
#define CLR_WIDTH  0x00000020

#define CLR_RST    0x0

__INLINE void gpio_intr_clr__clr__setf(uint32_t reg_idx, uint32_t clr)
{
    ASSERT_ERR(reg_idx <= 1);
    ASSERT_ERR(((clr << 0) & ~0xFFFFFFFF) == 0);
    GPIO_INTR_CLR_REG(reg_idx) = clr << 0;
}

/**
 * @brief GPIO_INTR_MASK_C register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:16              MASK_WE   0x0
 *  15:00                 MASK   0x0
 * </pre>
 */
#define GPIO_INTR_MASK_C_REG(i)    (*(volatile uint32_t *)(0x40001200 + i*GPIO_REG_SIZE))
#define GPIO_INTR_MASK_C_ADDR(i)   (0x40001200 + i*GPIO_REG_SIZE)
#define GPIO_INTR_MASK_C_OFFSET 0x00000200

__INLINE uint32_t gpio_intr_mask_c_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    return GPIO_INTR_MASK_C_REG(reg_idx);
}

__INLINE void gpio_intr_mask_c_set(uint32_t reg_idx, uint32_t value)
{
    ASSERT_ERR(reg_idx <= 1);
    GPIO_INTR_MASK_C_REG(reg_idx) = value;
}

// field definitions
#define MASK_WE_MASK   0xFFFF0000
#define MASK_WE_LSB    16
#define MASK_WE_WIDTH  0x00000010
#define MASK_MASK      0x0000FFFF
#define MASK_LSB       0
#define MASK_WIDTH     0x00000010

#define MASK_WE_RST    0x0
#define MASK_RST       0x0

__INLINE void gpio_intr_mask_c_pack(uint32_t reg_idx, uint16_t maskwe, uint16_t mask)
{
    ASSERT_ERR(reg_idx <= 1);
    ASSERT_ERR(((maskwe << 16) & ~0xFFFF0000) == 0);
    ASSERT_ERR(((mask << 0) & ~0x0000FFFF) == 0);
    GPIO_INTR_MASK_C_REG(reg_idx) =  (maskwe << 16) | (mask << 0);
}

__INLINE void gpio_intr_mask_c_unpack(uint32_t reg_idx, uint16_t* maskwe, uint16_t* mask)
{
    ASSERT_ERR(reg_idx <= 1);
    uint32_t localVal = GPIO_INTR_MASK_C_REG(reg_idx);

    *maskwe = (localVal & 0xFFFF0000) >> 16;
    *mask = (localVal & 0x0000FFFF) >> 0;
}

__INLINE void gpio_intr_mask_c__mask_we__setf(uint32_t reg_idx, uint16_t maskwe)
{
    ASSERT_ERR(reg_idx <= 1);
    ASSERT_ERR(((maskwe << 16) & ~0xFFFF0000) == 0);
    GPIO_INTR_MASK_C_REG(reg_idx) = (GPIO_INTR_MASK_C_REG(reg_idx) & ~0xFFFF0000) | (maskwe << 16);
}

__INLINE uint16_t gpio_intr_mask_c__mask__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    uint32_t localVal = GPIO_INTR_MASK_C_REG(reg_idx);
    return ((localVal & 0x0000FFFF) >> 0);
}

__INLINE void gpio_intr_mask_c__mask__setf(uint32_t reg_idx, uint16_t mask)
{
    ASSERT_ERR(reg_idx <= 1);
    ASSERT_ERR(((mask << 0) & ~0x0000FFFF) == 0);
    GPIO_INTR_MASK_C_REG(reg_idx) = (GPIO_INTR_MASK_C_REG(reg_idx) & ~0x0000FFFF) | (mask << 0);
}

/**
 * @brief GPIO_INTR_STATUS_C register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00               STATUS   0x0
 * </pre>
 */
#define GPIO_INTR_STATUS_C_REG(i)    (*(volatile uint32_t *)(0x40001220 + i*GPIO_REG_SIZE))
#define GPIO_INTR_STATUS_C_ADDR(i)   (0x40001220 + i*GPIO_REG_SIZE)
#define GPIO_INTR_STATUS_C_OFFSET 0x00000220

__INLINE uint32_t gpio_intr_status_c_get(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    return GPIO_INTR_STATUS_C_REG(reg_idx);
}

// field definitions
#define STATUS_MASK   0xFFFFFFFF
#define STATUS_LSB    0
#define STATUS_WIDTH  0x00000020

#define STATUS_RST    0x0

__INLINE uint32_t gpio_intr_status_c__status__getf(uint32_t reg_idx)
{
    ASSERT_ERR(reg_idx <= 1);
    uint32_t localVal = GPIO_INTR_STATUS_C_REG(reg_idx);
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}


#endif // _xl_REG_GPIO_H_

