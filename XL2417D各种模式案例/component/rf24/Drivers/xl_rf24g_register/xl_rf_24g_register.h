/*

 * \author     深圳市芯岭技术有限公司
 *
 * \author     ( xinlinggo.com )
 */
#ifndef __xl_RF_24G_REGISTER_H__
#define __xl_RF_24G_REGISTER_H__
#if defined(xl2417D)
#include "xl24xx.h"
#elif defined(xl24XX)
#include "xl24xx.h"
#else
#error "Please select first the target XL24xx device used in your application (in XL24xx.h file)"
#endif
#include <stdint.h>

/* ===========================================================================================================================
 */
/* ================                                           BT RF ================ */
/* ===========================================================================================================================
 */
/* BT RF Register Typedef */
typedef struct
{
    __IOM uint16_t ana0_reg_l; /* RF analog0 Reg      (0x000) */
    __IOM uint16_t ana0_reg_h;
    __IOM uint16_t ana1_reg_l; /* RF analog1 Reg      (0x004) */
    __IOM uint16_t ana1_reg_h;
    __IOM uint16_t ana2_reg_l; /* RF analog2 Reg      (0x008) */
    __IOM uint16_t ana2_reg_h;
    __IOM uint16_t ana3_reg_l; /* RF analog3 Reg      (0x00C) */
    __IOM uint16_t ana3_reg_h;
    __IOM uint16_t ana4_reg_l; /* RF analog4 Reg      (0x010) */
    __IOM uint16_t ana4_reg_h;
    __IOM uint16_t ana5_reg_l; /* RF analog5 Reg      (0x014) */
    __IOM uint16_t ana5_reg_h;
    __IOM uint16_t ana6_reg_l; /* RF analog6 Reg      (0x018) */
    __IOM uint16_t ana6_reg_h;
    __IOM uint16_t ana7_reg_l; /* RF analog7 Reg      (0x01C) */
    __IOM uint16_t ana7_reg_h;
    __IOM uint16_t ana8_reg_l; /* RF analog8 Reg      (0x020) */
    __IOM uint16_t ana8_reg_h;
    __IOM uint16_t ana9_reg_l; /* RF analog9 Reg      (0x024) */
    __IOM uint16_t ana9_reg_h;
    __IOM uint16_t ana10_reg_l; /* RF analog10 Reg      (0x028) */
    __IOM uint16_t ana10_reg_h;
    __IOM uint16_t ana11_reg_l; /* RF analog11 Reg      (0x02C) */
    __IOM uint16_t ana11_reg_h;
    __IOM uint16_t ana12_reg_l; /* RF analog12 Reg      (0x030) */
    __IOM uint16_t ana12_reg_h;
    __IOM uint16_t ana13_reg_l; /* RF analog13 Reg      (0x034) */
    __IOM uint16_t ana13_reg_h;
    __IOM uint16_t ana14_reg_l; /* RF analog14 Reg      (0x038) */
    __IOM uint16_t ana14_reg_h;
    __IOM uint16_t ana15_reg_l; /* RF analog15 Reg      (0x03C) */
    __IOM uint16_t ana15_reg_h;
    __IOM uint16_t ana16_reg_l; /* RF analog16 Reg      (0x040) */
    __IOM uint16_t ana16_reg_h;
    __IOM uint16_t ana17_reg_l; /* RF analog17 Reg      (0x044) */
    __IOM uint16_t ana17_reg_h;
    __IOM uint16_t ana18_reg_l; /* RF analog18 Reg      (0x048) */
    __IOM uint16_t ana18_reg_h;
    __IOM uint16_t ana19_reg_l; /* RF analog19 Reg      (0x04C) */
    __IOM uint16_t ana19_reg_h;
    __IOM uint16_t ana20_reg_l; /* RF analog20 Reg      (0x050) */
    __IOM uint16_t ana20_reg_h;
    __IOM uint16_t ana21_reg_l; /* RF analog21 Reg      (0x054) */
    __IOM uint16_t ana21_reg_h;
    __IOM uint32_t reserved1[1]; /* Reserved   (0x058) - (0x05c) */
    __IOM uint16_t ana23_reg_l;
    __IOM uint16_t ana23_reg_h;
    __IOM uint16_t ana24_reg_l;  /* RF analog24 Reg      (0x060) */
    __IOM uint16_t ana24_reg_h;
    __IOM uint16_t ana25_reg_l; /* RF analog25 Reg      (0x064) */
    __IOM uint16_t ana25_reg_h;
    __IOM uint16_t ana26_reg_l; /* RF analog26 Reg      (0x068) */
    __IOM uint16_t ana26_reg_h;
    __IOM uint16_t ana27_reg_l; /* RF analog27 Reg      (0x06C) */
    __IOM uint16_t ana27_reg_h;
    __IOM uint16_t ana28_reg_l; /* RF analog28 Reg      (0x070) */
    __IOM uint16_t ana28_reg_h;
    __IOM uint16_t ana29_reg_l; /* RF analog29 Reg      (0x074) */
    __IOM uint16_t ana29_reg_h;
    __IOM uint16_t ana30_reg_l; /* RF analog30 Reg      (0x078) */
    __IOM uint16_t ana30_reg_h;
    __IOM uint16_t ana31_reg_l; /* RF analog31 Reg      (0x07C) */
    __IOM uint16_t ana31_reg_h;
    __IOM uint16_t rccal_reg_l; /* RF rccal Reg         (0x080) */
    __IOM uint16_t rccal_reg_h;
    __IOM uint16_t rccal_rslt_l; /* RF rccal result Reg  (0x084) */
    __IOM uint16_t rccal_rslt_h;
    struct
    {
        __IOM uint16_t rx_lna_map0_l; /* BT rx lna map0 Reg   (0x088) */
        __IOM uint16_t rx_lna_map0_h;
        __IOM uint16_t rx_lna_map1_l; /* BT rx lna map1 Reg   (0x08C) */
        __IOM uint16_t rx_lna_map1_h;
        __IOM uint16_t rx_vga_map0_l; /* BT rx vga map0 Reg   (0x090) */
        __IOM uint16_t rx_vga_map0_h;
        __IOM uint16_t rx_vga_map1_l; /* BT rx vga map1 Reg   (0x094) */
        __IOM uint16_t rx_vga_map1_h;
        __IOM uint16_t rx_vga_map2_l; /* BT rx vga map2 Reg   (0x098) */
        __IOM uint16_t rx_vga_map2_h;
        __IOM uint16_t rx_vga_map3_l; /* BT rx vga map3 Reg   (0x09C) */
        __IOM uint16_t rx_vga_map3_h;
        __IOM uint16_t rx_vga_map4_l; /* BT rx vga map4 Reg   (0x0A0) */
        __IOM uint16_t rx_vga_map4_h;
        __IOM uint16_t rx_vga_map5_l; /* BT rx vga map5 Reg   (0x0A4) */
        __IOM uint16_t rx_vga_map5_h;
        __IOM uint16_t rx_vga_map6_l; /* BT rx vga map6 Reg   (0x0A8) */
        __IOM uint16_t rx_vga_map6_h;
        __IOM uint16_t rx_vga_map7_l; /* BT rx vga map7 Reg   (0x0AC) */
        __IOM uint16_t rx_vga_map7_h;
        __IOM uint16_t rx_pm_reg_l; /* BT rx pm Reg         (0x0B0) */
        __IOM uint16_t rx_pm_reg_h;
        __IOM uint16_t rx_chan_reg_l; /* BT rx chan Reg       (0x0B4) */
        __IOM uint16_t rx_chan_reg_h;
        __IOM uint16_t rx_ctrl_sel_l; /* BT rx control select Reg  (0x0B8) */
        __IOM uint16_t rx_ctrl_sel_h;
        __IOM uint16_t rf_ctrl1_l;
        __IOM uint16_t rf_ctrl1_h;
    } BT;
} BT_RF_TypeDef;

/* ===========================================================================================================================
 */
/* ================                                            2.4G ================ */
/* ===========================================================================================================================
 */


//#define xl24XX_MCU
/* RF 2.4G Module Register Typedef */
typedef struct
{
    __IOM uint32_t CFG_TOP;        /*!< Top-level configuration        (0x000) */
    __IOM uint32_t EN_AA;          /*!< Auto-acknowledgement settings  (0x004) */
    __IOM uint32_t EN_RXADDR;      /*!< Enable RX addresses            (0x008) */
    __IOM uint32_t SETUP_AW;       /*!< Address width & timing stup    (0x00C) */
    __IOM uint32_t SETUP_RETR;     /*!< Automatic retransmission setup (0x010) */
    __IOM uint32_t RF_CH;          /*!< RF channel                     (0x014) */
    __IOM uint32_t SETUP_RF;       /*!< RF settings                    (0x018) */
    __IOM uint32_t STATUS;         /*!< Status, SDO output may be adjusted  (0x01C) */
    __IOM uint32_t OBSERVE_TX;     /*!< Transmission observation       (0x020) */
    __IOM uint32_t RSSI;           /*!< TSSI and RSSI indicator/control (0x024) */
    __IOM uint32_t RX_ADDR_P0_L;   /*!< RX address low 32bit for data pipe 0 (0x028) */
    __IOM uint32_t RX_ADDR_P0_H;   /*!< RX address high 8bit for data pipe 0 (0x02C) */
    __IOM uint32_t RX_ADDR_P1_L;   /*!< RX address low 32bit for data pipe 1 (0x030) */
    __IOM uint32_t RX_ADDR_P1_H;   /*!< RX address high 8bit for data pipe 1 (0x034) */
    __IOM uint32_t RX_ADDR_P2TOP5; /*!< Only LSB are set, MSB use RX_ADDR_P1 (0x038) */
    __IOM uint32_t BER_RECV_CNT;   /*!< Receive total Bit Counter for BER Test (0x03C) */
    __IOM uint32_t BER_ERR_CNT;    /*!< Receive error Bit Counter for BER Test (0x040) */
    __IOM uint32_t AGC_SETTING;    /*!< AGC setting                    (0x044) */
    __IOM uint32_t PGA_SETTING;    /*!< PGA setting                    (0x048) */
    __IOM uint32_t TX_ADDR_L;      /*!< TX address low 32bit           (0x04C) */
    __IOM uint32_t TX_ADDR_H;      /*!< TX address high 8bit           (0x050) */
    __IOM uint32_t RX_PW_Px_L;     /*!< Number of bytes in data pipe0~3 (0x054) */
    __IOM uint32_t RX_PW_Px_H;     /*!< Number of bytes in data pipe4~5 (0x058) */
    __IOM uint32_t ANALOG_CFG0_L;  /*!< Analog register 0 low 32bit    (0x05C) */
    __IOM uint32_t ANALOG_CFG0_H;  /*!< Analog register 0 high 32bit   (0x060) */
    __IOM uint32_t ANALOG_CFG1_L;  /*!< Analog register 1 low 32bit    (0x064) */
    __IOM uint32_t ANALOG_CFG1_H;  /*!< Analog register 1 high 32bit   (0x068) */
    __IOM uint32_t ANALOG_CFG2_L;  /*!< Analog register 2 low 32bit    (0x06C) */
    __IOM uint32_t ANALOG_CFG2_H;  /*!< Analog register 2 high 32bit   (0x070) */
    __IOM uint32_t ANALOG_CFG3_L;  /*!< Analog register 3 low 32bit    (0x074) */
    __IOM uint32_t ANALOG_CFG3_H;  /*!< Analog register 3 high 32bit   (0x078) */
    __IM uint32_t Reserved1;       /*!< Reserved1                      (0x07C) */
    __IOM uint32_t STATUS_FIFO;    /*!< FIFO status                    (0x080) */
    __IOM uint32_t RSSIREC;        /*!< RSSI recorder feature          (0x084) */
    __IOM uint32_t TXPROC_CFG;     /*!< TX Process configuration       (0x088) */
    __IOM uint32_t RXPROC_CFG_L;   /*!< RX Process configuration       (0x08C) */
    __IM uint32_t Reserved2;       /*!< Reserved2                      (0x090) */
    __IOM uint32_t DYNPD;          /*!< Dynamic payload length         (0x094) */
    __IOM uint32_t FEATURE;        /*!< Features                       (0x098) */
    __IM uint32_t Reserved3[3];    /*!< Reserved3              (0x09C - 0x0A4) */
    __IOM uint32_t RXPROC_CFG_H;   /*!< PA Ramp Configuration          (0x0A8) */
    __IOM uint32_t Reserved4;      /*!< Reserved4                      (0x0AC) */
    __IOM uint32_t PREAMBLE;       /*!< PREAMBLE                       (0x0B0) */
    __IOM uint32_t GUARD;          /*!< PA Ramp Configuration          (0x0B4) */
    __IM uint32_t Reserved5[2];    /*!< Reserved4              (0x0B8 - 0x0BC) */
    __IOM uint32_t CMD_CFG;        /*!< Command Configuration          (0x0C0) */
    __IOM uint32_t TX_FIFO_DATA;   /*!< Tx Fifo Data                   (0x0C4) */
    __IOM uint32_t RX_FIFO_DATA;   /*!< Rx Fifo Data                   (0x0C8) */
    __IOM uint32_t RX_FIFO_LEN;    /*!< Tx Fifo Data Len               (0x0CC) */
#ifdef XL24XX_MCU 
	__IOM uint32_t HW_CONFIG;      /*!< FIFO256 hardware version       (0x0D0) */
	__IOM uint32_t PBT_CONFIG;     /*!< Pseudo-Bluetooth configuration (0x0D4) */
	__IOM uint32_t PBT_TIMER;      /*!< Pseudo Bluetooth timer               (0x0D8) */
	__IOM uint32_t PBT_SYNC_TIME;  /*!< Pseudo Bluetooth timer count value               (0x0DC) */
	__IOM uint32_t PBT_TX_HEAD;    /*!< Pseudo bluetooth emission control word              (0x0E0) */
	__IOM uint32_t PBT_RX_HEAD;    /*!< Pseudo Bluetooth receives the control word               (0x0E4) */
	__IOM uint32_t PBT_AUTO_TRX_TIME;  /*!< Pseudo Bluetooth TRX switching time configuration               (0x0E8) */
#endif
} RF_2_4G_TypeDef;

#define xl_BT_RF_BASE       0x53021000UL
#define xl_RF_2_4G_BASE     0x53023000UL

#define xl_BT_RF            ((BT_RF_TypeDef *)xl_BT_RF_BASE)
#define xl_RF_2_4G          ((RF_2_4G_TypeDef *)xl_RF_2_4G_BASE)

#define BLE_COMMON_BASE     0x53022000UL
#define BLE_COMN_RF24G_CTRL ((volatile uint32_t *)(BLE_COMMON_BASE + 0x40))

#endif //__xl_RF_24G_REGISTER_H__
