/*!J
 * \file      rf_2_4g.c
 *
 * \brief     Target RF 2.4g implementation
 *
 * \copyright Revised BSD License, see section \ref LICENSE.
 *
 *
 *
 *
 *
 * \author     深圳市芯岭技术有限公司
 *
 * \author     ( xinlinggo.com )
 */

/*-----------------------------------------------------------------------------------
                                   INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "XL24xx_rf_2_4g.h"
#if defined(xl2417D)
#include "xl24xx.h"
#elif defined(xl24XX)
#include "xl24xx.h"
#else
#error "Please select first the target XL24xx device used in your application (in XL24xx.h file)"
#endif
#if RF_MOUSE
#include "rf_mouse.h"
#endif
#ifdef RF_ADV_INTER
#include "rf_adv_config.h"
#endif
/*------------------------------------------------------------------------------------
                                         Macros
 -------------------------------------------------------------------------------------*/
const uint16_t CHANNELTABLE1[] = {2402, 2476,  2422};

#define AD_RCCAL_FINISH_VAL 0x8000
#define RX_ON               0x01

#define PIPE0_LEN           XINCX_2_4G_PIPE0_LEN
#define PIPE1_LEN           XINCX_2_4G_PIPE1_LEN
#define PIPE2_LEN           XINCX_2_4G_PIPE2_LEN
#define PIPE3_LEN           XINCX_2_4G_PIPE3_LEN
#define PIPE4_LEN           XINCX_2_4G_PIPE4_LEN
#define PIPE5_LEN           XINCX_2_4G_PIPE5_LEN

#define TX_ADDR_L_VAL       XINCX_2_4G_ADDR_L
#define TX_ADDR_H_VAL       XINCX_2_4G_ADDR_H
#define RX_ADDR_L_VAL       TX_ADDR_L_VAL
#define RX_ADDR_H_VAL       TX_ADDR_H_VAL

#ifdef RF_ADV_INTER
extern uint8_t recv_adv_buf[XINCX_ADV_PIPE0_LEN];
#endif

uint16_t recv_len        = 0;
uint8_t recv_buf[256]   = {0};
bool rf24g_handler_flag = false;

#if (XINCX_RF_MODE == RX_MODE)
bool rf24g_tx_irq_flag = false;
#else
bool rf24g_tx_irq_flag = true;
#endif
bool rf24g_rx_irq_flag = true;

uint8_t tx_stat        = TX_DATA_INVALID;

uint16_t RX_gRFChnl = 0;
/*------------------------------------------------------------------------------------
                                        Functions
 -------------------------------------------------------------------------------------*/
void nop_cnt(uint32_t cnt)
{
    for (uint32_t i = 0; i < cnt; i++)
        __nop();
}

/**
 * @brief       Set rf cmd
 * @param       uint8_t - cmd
 * @retval      void
 */
void rf_wr_cmd(uint8_t cmd)
{
    switch (cmd) {
    case R_RX_PLOAD:
        xl_RF_2_4G->CMD_CFG = cmd;
        break;

    default:
        xl_RF_2_4G->CMD_CFG = cmd;
        xl_RF_2_4G->CMD_CFG = CMD_DONE | cmd;
        break;
    }
}

/**
 * @brief       Reverse bits
 * @param       uint8_t - input
 * @retval      uint8_t - temp
 */
uint8_t reverseBits(uint8_t input)
{
    uint8_t i = 0, temp = 0;
    for (; i < 8; i++) {
        temp <<= 1;
        temp   = ((input >> i) & 0x01) ? (temp | 0x01) : (temp | 0x00);
    }
    return temp;
}

/**
 * @brief       Ble whiten channel
 * @param       uint16_t - fre
 * @retval      uint8_t - temp | 2
 */
uint8_t bleWhitenStart(uint16_t Fre)
{
    uint8_t chan = (Fre == 2426) ? 38 : ((Fre == 2402) ? 37 : 39);
    return reverseBits(chan) | 2;
}

/**
 * @brief       Ble whiten
 * @param       uint8_t * - data
 * @param       uint8_t - len
 * @param       uint8_t - whitenCoeff
 * @retval      void
 */
void ble_whiten(uint8_t *data, uint8_t len, uint8_t whitenCoeff)
{
    uint8_t m;
    while (len--) {
        for (m = 1; m; m <<= 1) {
            if (whitenCoeff & 0x80) {
                whitenCoeff ^= 0x11;
                (*data)     ^= m;
            }
            whitenCoeff <<= 1;
        }
        // Flip variables
        *data = reverseBits(*data);
        data++;
    }
}

/**
 * @brief
 * @param       void
 * @retval      void
 */
void ble_crc(uint8_t *data, uint8_t len, uint8_t *dst)
{
    // calculating the CRC based on a LFSR
    uint8_t i, temp, tempData;
    while (len--) {
        tempData = *data++;
        for (i = 0; i < 8; i++, tempData >>= 1) {
            temp     = dst[0] >> 7;

            dst[0] <<= 1;
            if (dst[1] & 0x80) {
                dst[0] |= 1;
            }
            dst[1] <<= 1;
            if (dst[2] & 0x80) {
                dst[1] |= 1;
            }
            dst[2] <<= 1;

            if (temp != (tempData & 1)) {
                dst[2] ^= 0x5B;
                dst[1] ^= 0x06;
            }
        }
    }
    dst[2] = reverseBits(dst[2]);
    dst[1] = reverseBits(dst[1]);
    dst[0] = reverseBits(dst[0]);
}
/**
 * @brief       RF rc calibration
 * @param       void
 * @retval      void
 */
void rf_rc_calib(void)
{
    static uint8_t calib_flag = false;
    uint8_t delay_cnt         = 20;
    if (calib_flag)
        return;

    uint16_t r_val         = 0;
    // RG_ RCCAL_ CTRL (Rccal output code value control) def"101"
    xl_BT_RF->rccal_reg_l &= ~(0x7 << 8);
    xl_BT_RF->rccal_reg_l |= (0x5 << 8);
    delay_us(delay_cnt);
    // RG_RCCAL_RESETN = 1
    xl_BT_RF->rccal_reg_l |= (0x1 << 5);
    delay_us(delay_cnt);
    // RG_RCCAL_SEL = 0
    xl_BT_RF->rccal_reg_l &= ~(0x1 << 3);
    delay_us(delay_cnt);
    // RG_RCCAL_EN = 1
    xl_BT_RF->rccal_reg_l |= (0x1 << 2);
    delay_us(delay_cnt);
    // RG_RCCAL_START = 1
    xl_BT_RF->rccal_reg_l |= (0x1 << 4);
    delay_us(delay_cnt);
    r_val = xl_BT_RF->rccal_rslt_l;
    // Waiting for AD_ RCCAL_ FINISH raises the calibration value AD_ RCCAL_
    // CTRIM
    while (!(r_val & AD_RCCAL_FINISH_VAL)) {
        r_val = xl_BT_RF->rccal_rslt_l;
    }
    r_val                  = (xl_BT_RF->rccal_rslt_l & 0x7FFF) >> 10;
    // RG_RCCAL_SEL = 1
    xl_BT_RF->rccal_reg_l |= (0x1 << 3);
    // RG_RCCAL_EN = 0
    xl_BT_RF->rccal_reg_l &= ~(0x1 << 2);
    // RG_RCCAL_START = 0
    xl_BT_RF->rccal_reg_l &= ~(0x1 << 4);
    xl_BT_RF->rccal_reg_l &= ~(0x1F << 11);
    xl_BT_RF->rccal_reg_l |= r_val << 11;
    calib_flag             = true;
}

/**
 * @brief       Reset rf 2.4g modem
 * @param       void
 * @retval      void
 */
void reset_rf2_4g(void)
{
    uint32_t value = 0;
    value          = cpr_rf_reg1_get();
    cpr_rf_reg1_set(value & ~(1 << 21));
    delay_ms(2);
    cpr_rf_reg1_set(value | (1 << 21));
    delay_ms(1);
}

/**
 * @brief       Frequency offset tune
 * @param       uint8_t - val
 * @retval      void
 */
void freq_ctune(uint8_t val)
{
    uint32_t value = 0;
    value          = cprao_aon_rf_aonreg_get();
    cprao_aon_rf_aonreg_set((value & (~(0x3f << 20))) | ((val & 0x3f) << 20));
}

/**
 * @brief       Rf modem init
 * @param       void
 * @retval      void
 */
void rf24g_modem_init(void)
{
    // open bt clock
    /* BT_CLK clock control register */
    cpr_bt_clk_ctl__bt_clk_en__setf(ENABLE);

    /* BT_ MODEM_ CLK clock control register */
    cpr_bt_modem_clk_ctl__bt_modem_clk_en__setf(ENABLE);

    /* Configure BT_ PCLK_ EN enable */
    cpr_ctlapbclken_grctl__bt_pclk_en__setf(ENABLE);
    // CPR_AO BB_CORELDORF_EN
    cprao_aon_coreldo_en_set(ENABLE);

    /* detrefbias */
    xl_BT_RF->ana18_reg_l &= ~((0x7 << 3) | (0x7));
    xl_BT_RF->ana18_reg_l |= (0x1 << 3);
}

/**
 * @brief       Config 2.4g rf parameters
 * @param       void
 * @retval      void
 */
void rf24g_config(void)
{
    // Set sel_24G_rfchan, sel_24G_rfldoen, sel_24G_rampout regs to use 2.4G signal
    xl_BT_RF->BT.rx_ctrl_sel_l |= 0xE000;

#if (XINCX_RF_TRANS_RATE == DR_1M)
    xl_BT_RF->ana21_reg_l = (xl_BT_RF->ana21_reg_l & (0xFFFF8FFF)) | 0x3000;
#elif (XINCX_RF_TRANS_RATE == DR_2M)
    xl_BT_RF->ana21_reg_l  = (xl_BT_RF->ana21_reg_l & (0xFFFF8FFF)) | 0x2000;
    xl_BT_RF->ana3_reg_l  |= 0x01;
#else
    xl_BT_RF->ana21_reg_l = (xl_BT_RF->ana21_reg_l & (0xFFFF8FFF)) | 0x6000;
#endif
    // Manual afc
    xl_BT_RF->ana29_reg_l |= 0x02;
    // Afc pulse
    xl_BT_RF->ana28_reg_l |= 0x01;

    reset_rf2_4g();
    // enable 2.4G_mclk 2.4G_hclk  2div of 32MHz
    cpr_rf_reg1__rf24g_mclk_div__setf(1);
    cpr_rf_reg1__rf24g_hclk_en__setf(ENABLE);
    cpr_rf_reg1__rf24g_mclk_en__setf(ENABLE);
    // set 2.4G agc and iq from 2.4 modem
    cpr_rf_reg0__sel__24g_agc__setf(ENABLE);
    cpr_rf_reg0__sel__24g_hwpin__setf(ENABLE);

    *BLE_COMN_RF24G_CTRL    |= 0x700;

    xl_BT_RF->BT.rf_ctrl1_l |= (1 << 13);
    xl_BT_RF->BT.rf_ctrl1_l &= ~(1 << 12);

    xl_BT_RF->ana2_reg_l    &= ~((0xf << 5) | (0x7 << 13));
    xl_BT_RF->ana2_reg_l    |= (0x9 << 5) | (0x3 << 13);
}

/**
 * @brief       Set rf dynpd
 * @param       uint8_t - dynpd
 * @retval      void
 */
void set_rf_dynpd(uint8_t dynpd) { xl_RF_2_4G->DYNPD = dynpd; }

/**
 * @brief       Set rf tx power
 * @param       uint8_t - tx_pwr
 * @retval      void
 */
void set_rf_power(uint8_t tx_pwr)
{

    xl_BT_RF->ana21_reg_l  = (xl_BT_RF->ana21_reg_l & (~0xfc0)) | ((tx_pwr & 0x3f) << 6);
    xl_RF_2_4G->RF_CH &= ~(0x3f << 16);
    xl_RF_2_4G->RF_CH |= (tx_pwr << 16);
}

/**
 * @brief       Set rf afc
 * @param       void
 * @retval      void
 */
void set_rf_afc(void)
{
    nop_cnt(4);
    xl_BT_RF->ana28_reg_l &= (~0x1); // Afc pulse
    nop_cnt(4);
    xl_BT_RF->ana28_reg_l |= 0x1; // Afc pulse
    nop_cnt(4);
}

/**
 * @brief       Set rf channel
 * @param       uint16_t - channel
 * @retval      void
 */
void set_rf_channel(uint16_t channel)
{
    xl_RF_2_4G->RF_CH &= ~(0x3fff);

#ifdef xl24XX_MCU
//if (channel / 16) { // 32M 1.5倍频
//	rf_chan_mult_1p5_soften_on();
//	rf_chan_mult_1p5_soft_on();
//	rf_clk_div23_en_soften_on();
//	rf_clk_div23_en_soft_on();
//	channel = (channel * 3) / 2;
//} 
//else {
//	rf_chan_mult_1p5_soften_off();
//	rf_chan_mult_1p5_soft_off();
//	rf_clk_div23_en_soften_off();
//	rf_clk_div23_en_soft_off();
//}
#endif
#if (XINCX_RF_TRANS_RATE == RATE_2M)
    xl_RF_2_4G->RF_CH |= ((xl_RF_2_4G->CFG_TOP & RX_ON) ? (channel - 2) : channel);
#else
    xl_RF_2_4G->RF_CH |= ((xl_RF_2_4G->CFG_TOP & RX_ON) ? (channel - 1) : channel);
#endif // XINCX_RF_TRANS_RATE
}

/**
 * @brief       Set rf tx addr
 * @param       uint32_t - addr_l
 *              uint32_t - addr_h
 * @retval      void
 */
void set_rf_txaddr(uint32_t addr_l, uint32_t addr_h)
{
    xl_RF_2_4G->TX_ADDR_L = addr_l;
    xl_RF_2_4G->TX_ADDR_H = (xl_RF_2_4G->TX_ADDR_H & 0xFF00) | (addr_h & 0xFF);
}

/**
 * @brief       Set rf pipe0 tx addr
 * @param       uint32_t - addr_l
 *              uint32_t - addr_h
 * @retval      void
 */
void set_rf_pipe0_rxaddr(uint32_t addr_l, uint32_t addr_h)
{
    xl_RF_2_4G->RX_ADDR_P0_L = addr_l;
    xl_RF_2_4G->RX_ADDR_P0_H = addr_h & 0xff;
}

/**
 * @brief       Set rf tx addr width
 * @param       uint8_t - bytes
 *
 * @retval      void
 */
void set_rf_tx_addr_width(uint8_t bytes)
{
    xl_RF_2_4G->SETUP_AW &= ~0xff;
    switch (bytes) {
    case 3:
        xl_RF_2_4G->SETUP_AW |= 0xa5;
        break;

    case 4:
        xl_RF_2_4G->SETUP_AW |= 0xaa;
        break;

    case 5:
        xl_RF_2_4G->SETUP_AW |= 0xaf;
        break;
    }
}

/**
 * @brief       Set rf data rate
 * @param       uint8_t - rate
 *
 * @retval      void
 */
void set_rf_DR(uint8_t rate) { xl_RF_2_4G->SETUP_RF = rate; }

/**
 * @brief       Set rf feature
 * @param       uint8_t - long_pld
 *              uint8_t - fec
 *              uint8_t - whiten
 *              uint8_t - dpl
 *              uint8_t - ack_pay
 *              uint8_t - dyn_ack
 * @retval      void
 */
void set_rf_feature(uint8_t long_pld, uint8_t fec, uint8_t whiten, uint8_t dpl, uint8_t ack_pay, uint8_t dyn_ack)
{
    xl_RF_2_4G->FEATURE = (long_pld << 5) | (fec << 4) | (whiten << 3) | (dpl << 2) | (ack_pay << 1) | dyn_ack;
}

/**
 * @brief       Set rf compatility feature
 * @param       uint8_t - guard_cfg
 *              uint8_t - long_pld_type
 *              uint8_t - preamble_num
 *              uint8_t - preamble_type
 *              uint8_t - crc_scope_header
 *              uint8_t - crc_scope_addr
 * @retval      void
 */
void set_rf_compatility_featue(uint8_t guard_cfg, uint8_t long_pld_type, uint8_t preamble_num, uint8_t preamble_type,
                               uint8_t crc_scope_header, uint8_t crc_scope_addr)
{
    xl_RF_2_4G->FEATURE = (xl_RF_2_4G->FEATURE & ~(0xff << 8)) | (guard_cfg << 15) | (long_pld_type << 14) |
                          (preamble_num << 12) | (preamble_type << 11) | (crc_scope_header << 9) |
                          (crc_scope_addr << 8);
}

/**
 * @brief       Set rf preamble
 * @param       uint8_t - preamble_word
 *
 * @retval      void
 */
uint8_t set_rf_preamble(uint32_t preamble_word)
{
    if (!(xl_RF_2_4G->FEATURE & ~(1 << 11)))
        return 1;
    xl_RF_2_4G->PREAMBLE = preamble_word;
    return 0;
}

/**
 * @brief       Set rf guard woard
 * @param       uint8_t - guard_word
 *
 * @retval      void
 */
void set_rf_guard_woard(uint16_t guard_word) { xl_RF_2_4G->GUARD = guard_word; }

/**
 * @brief       Set rf mode
 * @param       uint8_t - mode
 *
 * @retval      void
 */
void set_rf_mode(uint8_t mode)
{
#if (XINCX_RF_TRANS_RATE == RATE_2M)
    xl_RF_2_4G->CFG_TOP = (xl_RF_2_4G->CFG_TOP & (~0x1ffff3)) | (mode & 0x01) | 0x1b8672;
#else
    xl_RF_2_4G->CFG_TOP = (xl_RF_2_4G->CFG_TOP & (~0x1ffff3)) | (mode & 0x01) | 0x0b8072;
#endif
}

/**
 * @brief       Set rf crc
 * @param       uint8_t - crc_bit
 * @retval      void
 */
void set_rf_crc(uint8_t crc_byte)
{
    uint32_t val = 0x0c;
    switch (crc_byte) {
    case CRC_0BYTE:
        val                  = 0x08;
        xl_RF_2_4G->CFG_TOP &= ~val;
        break;

    case CRC_1BYTE:
        xl_RF_2_4G->CFG_TOP |= ~val;
        xl_RF_2_4G->CFG_TOP |= 0x08;
        break;
	
    case CRC_2BYTE:
        xl_RF_2_4G->CFG_TOP |= val;
        break;
	
    default:
        LOGI("The parameter is incorrect\n");
        break;
    }
}
#ifdef xl24XX_MCU
/**
 * @brief       Set rf pipe rx payload len
 * @param       uint8_t - p0_len
 *              uint8_t - p1_len
 *              uint8_t - p2_len
 *              uint8_t - p3_len
 *              uint8_t - p4_len
 *              uint8_t - p5_len
 * @retval      void
 */
void set_rf_pipe_rx_payLen(uint16_t p0_len, uint16_t p1_len, uint16_t p2_len, uint16_t p3_len, uint16_t p4_len,
                           uint16_t p5_len)
{
    uint8_t rx_pw_px_h = ((p0_len >> 8) << 0) | ((p1_len >> 8) << 1) | ((p2_len >> 8) << 2) | ((p3_len >> 8) << 3) |
                         ((p4_len >> 8) << 4) | ((p5_len >> 8) << 5);
	
    xl_RF_2_4G->RX_PW_Px_L =
        (p0_len & 0xff) | ((p1_len & 0xff) << 8) | ((p2_len & 0xff) << 16) | ((p3_len & 0xff) << 24);
    xl_RF_2_4G->RX_PW_Px_H = (p4_len & 0xff) | ((p5_len & 0xff) << 8) | ((rx_pw_px_h & 0x3f) << 16);
}

#else
/**
 * @brief       Set rf pipe rx payload len
 * @param       uint8_t - p0_len
 *              uint8_t - p1_len
 *              uint8_t - p2_len
 *              uint8_t - p3_len
 *              uint8_t - p4_len
 *              uint8_t - p5_len
 * @retval      void
 */
void set_rf_pipe_rx_payLen(uint8_t p0_len, uint8_t p1_len, uint8_t p2_len, uint8_t p3_len, uint8_t p4_len,
                           uint8_t p5_len)
{
    xl_RF_2_4G->RX_PW_Px_L = p0_len | (p1_len << 8) | (p2_len << 16) | (p3_len << 24);
    xl_RF_2_4G->RX_PW_Px_H = p4_len | (p5_len << 8);
}

#endif
/**
 * @brief       Set rf retry parameters
 * @param       uint8_t - cnt
 *              uint8_t - delay
 * @retval      void
 */
void set_rf_retr(uint8_t cnt, uint8_t delay) { xl_RF_2_4G->SETUP_RETR = cnt | (delay << 4); }

/**
 * @brief       Set rf pipe en_aa
 * @param       uint8_t - pipe0_enaa
 *              uint8_t - pipe1_enaa
 *              uint8_t - pipe2_enaa
 *              uint8_t - pipe3_enaa
 *              uint8_t - pipe4_enaa
 *              uint8_t - pipe5_enaa
 * @retval      void
 */
void set_rf_enaa(uint8_t pipe0_enaa, uint8_t pipe1_enaa, uint8_t pipe2_enaa, uint8_t pipe3_enaa, uint8_t pipe4_enaa,
                 uint8_t pipe5_enaa)
{

    xl_RF_2_4G->EN_AA = (pipe0_enaa << 0) | (pipe1_enaa << 1) | (pipe2_enaa << 2) | (pipe3_enaa << 3) |
                        (pipe4_enaa << 4) | (pipe5_enaa << 5);
    xl_RF_2_4G->EN_AA = pipe0_enaa;

    xl_RF_2_4G->EN_RXADDR == (pipe0_enaa << 0) | (pipe1_enaa << 1) | (pipe2_enaa << 2) | (pipe3_enaa << 3) |
        (pipe4_enaa << 4) | (pipe5_enaa << 5);
}

void set_rf_en_pipe(uint8_t user_pipe)
{
    xl_RF_2_4G->EN_AA = user_pipe;
#if (XINCX_RF_EMHAMCED_PACKET_MODE)
    xl_RF_2_4G->EN_RXADDR = user_pipe;
#else
    xl_RF_2_4G->EN_RXADDR = user_pipe | 0x1;
#endif
}

/**
 * @brief       Rf tx packet
 * @param       uint8_t * - data
 *              uint8_t - len
 * @retval      uint8_t - ret = 0 or 1
 */
__RAM_CODE uint8_t rf_tx_packet(uint8_t *data, uint16_t len)
{
    uint8_t ret;

    rf_wr_cmd(FLUSH_TX);
    xl_RF_2_4G->STATUS |= MASK_TX_DS | MASK_MAX_RT;
    if ((xl_RF_2_4G->STATUS_FIFO & STAT_TX_EMPTY)) {
        rf_wr_cmd(W_TX_PLOAD);
        for (uint8_t i = 0; i < len; i++)
            xl_RF_2_4G->TX_FIFO_DATA = data[i];
        CE_CTL_HIGH;
#ifdef xl_RF_ENHANCED
        /* txlo spi en,1=work,Ĭ��0 */
        xl_BT_RF->ana31_reg_l |= (1 << 5);
#endif                 // xl_RF_ENHANCED
        delay_us(100); // 100
#ifdef xl_RF_ENHANCED
        /* txlo spi en,1=work,Ĭ��0 */
        xl_BT_RF->ana31_reg_l |= (1 << 4);
#endif // xl_RF_ENHANCED
        CE_CTL_LOW;
        ret = false;
    } else {
        rf_wr_cmd(FLUSH_TX);
        ret = true;
    }
    return ret;
}

/**
 * @brief       Rf rx packet
 * @param       uint8_t * - buff
 *
 * @retval      uint8_t - len
 */
__RAM_CODE uint16_t rf_rx_packet(uint8_t *buff)
{
    uint16_t len = 0;
    if ((xl_RF_2_4G->STATUS & MASK_RX_DR) == MASK_RX_DR) {
        CE_CTL_LOW;
#ifdef xl24XX_MCU
        len = xl_RF_2_4G->RX_FIFO_LEN & 0x1ff;
#else
        len = xl_RF_2_4G->RX_FIFO_LEN & 0xff;
#endif
        if (len) {
            rf_wr_cmd(R_RX_PLOAD);

            for (uint8_t i = 0; i < len; i++) {
                buff[i] = xl_RF_2_4G->RX_FIFO_DATA;
            }
        }


        rf_wr_cmd(FLUSH_RX);
        xl_RF_2_4G->STATUS = MASK_RX_DR;
				CE_CTL_HIGH;
    }
    return len;
}

/**
 * @brief       Rf set channel
 * @param       uint16_t - channel
 *
 * @retval      void
 */
void rf_set_channel(uint16_t channel)
{
    set_rf_channel(channel);
    set_rf_afc();
}

/**
 * @brief       Rf set channel
 * @param       uint16_t - channel
 *
 * @retval      void
 */
void RFAPIChannelNext(void)
{
	static uint8_t gChannelIndex;
	static uint16_t gRFChnl;
	
	if(gChannelIndex < 2)
	{
	  gChannelIndex++ ;
	}
	else
	{
	  gChannelIndex = 0;
	}
	
	gRFChnl = CHANNELTABLE1[gChannelIndex];
	
	RX_gRFChnl = gRFChnl;

	set_rf_channel(gRFChnl);
	
	
	//printf("Frequency hopping completed - Current index: %d, Channel value: %d\n", gChannelIndex, gRFChnl);
}
/**
 * @brief       Rf 2.4g Initialization
 * @param       void
 *
 * @retval      void
 */
// 2.4G射频模块初始化函数：完成射频相关硬件和参数的初始化配置
void rf24g_init(void)
{
    /* Rf modem init*/
    // 初始化射频调制解调器核心功能
    rf24g_modem_init();

    /* Set up 2.4G RF modem*/
    // 配置2.4G射频调制解调器的基础工作参数
    rf24g_config();

    /* Set up crystal oscillator capacitor array */
    // 配置晶体振荡器的电容阵列（用于微调振荡频率，保证时钟精度）
    freq_ctune(XINCX_2_4G_CRY_CPT_ARRAY);

	    /* Set data frame format */
    // 配置数据帧格式相关特性：
    // 长载荷使能、前向纠错（FEC）使能、数据白化使能、动态载荷长度使能、应答载荷使能、动态应答使能
    set_rf_feature(XINCX_2_4G_LONG_PLD, XINCX_2_4G_FEC, XINCX_2_4G_WHITEN, XINCX_2_4G_DPL, XINCX_2_4G_ACK_PAY,
                   XINCX_2_4G_DYN_ACK);
    /* Set up dynamic load */
    // 配置射频动态负载参数（优化不同负载下的射频性能）
    set_rf_dynpd(XINCX_2_4G_DYNPD);
	
	/* Set Payload */
    // 配置各接收管道（PIPE0~PIPE5）的载荷长度
    set_rf_pipe_rx_payLen(PIPE0_LEN, PIPE1_LEN, PIPE2_LEN, PIPE3_LEN, PIPE4_LEN, PIPE5_LEN);

    /* Set retransmission delay and retransmission frequency */
    // 设置数据重传参数：重传次数和重传延迟时间
    set_rf_retr(XINCX_2_4G_RETRANS_CNT, XINCX_2_4G_RETRANS_DELAY);
    /* Set address width */
    // 设置射频通信的地址宽度（定义设备地址的字节长度）
    set_rf_tx_addr_width(XINCX_RF_TX_ADDR_WIDTH);
    /* Set PTX address */
    // 设置发送模式（PTX）的设备地址（低字节和高字节）
    set_rf_txaddr(TX_ADDR_L_VAL, TX_ADDR_H_VAL);
    /* Set PRX address */
    // 设置接收模式（PRX）下管道0的接收地址（低字节和高字节）
    set_rf_pipe0_rxaddr(RX_ADDR_L_VAL, RX_ADDR_H_VAL);
    /* Set transfer rate */
    // 设置射频数据传输速率（如Mbps级别的通信速率）
    set_rf_DR(XINCX_RF_TRANS_RATE);
    /* Set CRC */
    // 配置CRC校验方式（指定校验的字节数，用于数据完整性校验）
    set_rf_crc(XINCX_2_4G_CRC_BYTE);

    // 配置兼容性相关特性：
    // 保护字段配置、长载荷类型、前导码数量、前导码类型、CRC校验范围（头部）、CRC校验范围（地址）
    set_rf_compatility_featue(XINCX_2_4G_GUARD_CFG, XINCX_2_4G_LONG_PLD_TYPE, XINCX_2_4G_PREAMBLE_NUM,
                              XINCX_2_4G_PREAMBLE_TYPE, XINCX_2_4G_CRC_SCOPE_HEADER, XINCX_2_4G_CRC_SCOPE_ADDR);
    /* Set the leading code */
    // 设置前导码（数据帧前的同步序列，用于接收端同步）
    set_rf_preamble(XINCX_2_4G_PREAMBLE);
    /* Set guard field */
    // 设置保护字段（用于信号抗干扰和同步调整）
    set_rf_guard_woard(XINCX_2_4G_GUARD);

    /* Set mode */
    // 设置射频工作模式（如发送模式、接收模式等）
    set_rf_mode(XINCX_RF_MODE);
    /* Set transmission power */
    // 配置射频发射功率（控制信号发射强度）
    set_rf_power(XINCX_POWER);
    /* Set ack pipe*/
    // 使能指定的接收管道（用于处理应答信号）
    set_rf_en_pipe(XINCX_RF_PIPE_ENABLE);
    /* RC filtering calibration */
    // 进行RC滤波器校准（优化滤波性能，保证信号稳定性）
    rf_rc_calib();
    /* pllldovout set 101. */
    // 配置24G模拟电路寄存器，设置pllldovout为101（PLL相关输出配置）
    rf_ana24_set();
//	/* Ina bias */
//	xl_BT_RF->ana23_reg_l = (xl_BT_RF->ana23_reg_l & 0xfffffff8) | 1;  // 注释掉的代码：配置Ina偏置参数
	
	// 配置模拟电路2寄存器低字节：清除bit13~15位后，设置该位段为6（对应特定模拟参数配置）
	xl_BT_RF->ana2_reg_l &= ~(0x7<<13);
	xl_BT_RF->ana2_reg_l |= (6 << 13);
	
	
	// 配置模拟电路2寄存器低字节：清除bit5~8位后，设置该位段为0x6（对应特定模拟参数配置）
	xl_BT_RF->ana2_reg_l &= ~(0xf<<5);
	xl_BT_RF->ana2_reg_l |= (0x6<<5);

#ifdef xl_RF_ENHANCED
    // 若定义xl_RF_ENHANCED宏，配置模拟电路1寄存器低字节：清除bit1位（增强模式下的特定配置）
    xl_BT_RF->ana1_reg_l &= ~(1 << 1);
#endif
}
/**
 * @brief       Rf 2.4g tx event
 * @param       uint8_t - buff
 *              uint8_t - len
 * @retval      eRF_Tx_Status - ret
 */
void rf24g_sleep(void)
{
	xl_RF_2_4G->CFG_TOP &= 0xfffd;
}
/**
 * @brief       Rf 2.4g tx event
 * @param       uint8_t - buff
 *              uint8_t - len
 * @retval      eRF_Tx_Status - ret
 */
__RAM_CODE eRF_Tx_Status rf_tx_event(uint8_t *buff, uint16_t len)
{
    eRF_Tx_Status ret = TX_DATA_INVALID;

    if (len == 0) {
        return ret;
    }

    while (rf_tx_packet(buff, len))
        ;
    do {
        if ((xl_RF_2_4G->STATUS & MASK_TX_DS) == MASK_TX_DS) {
            xl_RF_2_4G->STATUS |= MASK_TX_DS;
            rf_wr_cmd(FLUSH_TX);
            ret = TX_DATA_OK;
            break;
        } else if ((xl_RF_2_4G->STATUS & MASK_MAX_RT) == MASK_MAX_RT) {
            xl_RF_2_4G->STATUS |= MASK_MAX_RT;
            rf_wr_cmd(FLUSH_TX);
            ret = TX_RETRANS_MAX;
            break;
        }
    } while (1);

    return ret;
}

/**
 * @brief       Rf 2.4g rx event
 * @param       uint8_t * - buff
 *
 * @retval      uint8_t - len
 */
__RAM_CODE uint16_t rf_rx_event(uint8_t *buff) { return rf_rx_packet(buff); }

/**
 * @brief       Rf 2.4g rx handler
 * @param       void
 *
 * @retval      void
 */
__RAM_CODE void RF24G_Handler(void)
{
    xl_gpio_write_pin(GPIO_22, GPIO_PIN_SET);


    rf_24g_callback(NULL);
    xl_gpio_write_pin(GPIO_22, GPIO_PIN_RESET);
    /* The stable time of receiving dynamic ACK is interrupted  */
    nop_cnt(4);
}

__WEAK void rf_24g_callback(void *context)
{
    CE_CTL_LOW;
    uint16_t rf_stat = xl_RF_2_4G->STATUS;
#ifdef xl24XX_MCU
    if (rf_stat & MASK_RX_SYNC) {
        xl_RF_2_4G->STATUS |= MASK_RX_SYNC;
		LOGI("sync inter\n");
    }

    if (rf_stat & MASK_PBT_CRC_FAIL) {
        xl_RF_2_4G->STATUS |= MASK_PBT_CRC_FAIL;
		LOGI("pbt crc fail inter\n");
    }

#endif


    /* Reception is interrupted when it completes */
    if (rf_stat & MASK_RX_DR) {
        rf24g_rx_irq_flag = true;

#if (1 == XINCX_RF_ADV_NVIC_MODE)
        recv_len = rf_rx_event(recv_adv_buf);
#endif // XINCX_RF_ADV_NVIC_MODE

#if (1 == XINCX_RF_NVIC_MODE)
        recv_len = rf_rx_event(recv_buf);
#endif // XINCX_RF_NVIC_MODE
        xl_RF_2_4G->STATUS |= MASK_RX_DR;
    }

    /* The sending is interrupted when it completes */
    if (rf_stat & MASK_TX_DS) {
        rf24g_tx_irq_flag   = true;
        tx_stat             = TX_DATA_OK;
        xl_RF_2_4G->STATUS |= MASK_TX_DS;
    }

    /* The launch timeout is interrupted */
    if (rf_stat & MASK_MAX_RT) {
        rf24g_tx_irq_flag   = true;
        tx_stat             = TX_RETRANS_MAX;
        xl_RF_2_4G->STATUS |= MASK_MAX_RT;
    }
}

/**
 * @brief       rf_2M_config
 * @param       void
 * @return      void
 */
void rf_2M_config(void)
{
    xl_BT_RF->BT.rf_ctrl1_l |= (1 << 12) | (1 << 13);
    /* 2M Frequency select */
    xl_RF_2_4G->CFG_TOP      = (xl_RF_2_4G->CFG_TOP & 0xFFFFFFFF) | (1 << 10) | (1 << 20);
    xl_RF_2_4G->TXPROC_CFG   = ((xl_RF_2_4G->TXPROC_CFG & (~0x1FF)) | 0x158); // 0x158

    xl_BT_RF->ana5_reg_l    &= ~(0x1f);
    xl_BT_RF->ana5_reg_l    |= 0x06;

    xl_BT_RF->ana19_reg_l   &= ~((0x7 << 11) | (0xf << 4));
    xl_BT_RF->ana19_reg_l   |= (3 << 11);

    uint8_t agc_buff[5]      = {0};
    for (uint8_t i = 0; i < 5; i++) {
        agc_buff[i] = 0x42 - 10 * i;
        if (i == 4) {
            agc_buff[i] = agc_buff[i - 1] - 12;
        }
    }
    xl_RF_2_4G->PGA_SETTING  = (agc_buff[0] << 0) | (agc_buff[1] << 8) | (agc_buff[2] << 16) | (agc_buff[3] << 24);
    xl_RF_2_4G->TX_ADDR_H    = (xl_RF_2_4G->TX_ADDR_H & ~(0xff << 8)) | (agc_buff[4] << 8);

    xl_BT_RF->ana24_reg_l   &= ~(0x7);
    xl_BT_RF->ana24_reg_l   |= (0x2);

    xl_BT_RF->ana19_reg_l   &= ~(0xf);
    xl_BT_RF->ana19_reg_l   |= 0x4;

    xl_BT_RF->ana8_reg_l    &= ~(0x3 << 2);

    xl_BT_RF->ana11_reg_l   &= ~(0x1f << 6);
    xl_BT_RF->ana11_reg_l   |= (0x7 << 6);
}

void rf_ana24_set(void)
{
    /* Ana24<5:3>pllldovout, default 100 changed to 101 */
    xl_BT_RF->ana24_reg_l &= ~(0x7 << 3);
    xl_BT_RF->ana24_reg_l |= (0x5 << 3);
}

/**
 * @name        rf_rssi_init
 * @details     RSSI initialization
 * @param       void
 * @retval      void
 * @author      mahaitao
 * @date        2025-01-09
 */
void rf_rssi_init(void)
{
    uint8_t agc_map[5]       = {0x44, 0x3a, 0x30, 0x26, 0x1c};

    xl_RF_2_4G->RSSI         = 1 << 6;

    xl_RF_2_4G->AGC_SETTING &= ~(0xf << 16);
    xl_RF_2_4G->AGC_SETTING |= (2 << 16);

    xl_RF_2_4G->PGA_SETTING  = agc_map[0] | (agc_map[1] << 8) | (agc_map[2] << 16) | (agc_map[3] << 24);
    xl_RF_2_4G->TX_ADDR_H   &= ~(0xFF << 8);
    xl_RF_2_4G->TX_ADDR_H   |= (agc_map[4] << 8);
}

/**
 * @name        rf_get_rssi
 * @details     Obtain the RSSI value
 * @param       void
 * @retval      int16_t rssi_dbm
 * @author      mahaitao
 * @date        2025-01-09
 */
int16_t rf_get_rssi(void)
{
    int16_t rssi_dbm  = 0;
    int16_t esti_dbm  = (xl_RF_2_4G->RSSI >> 16) & 0xfff;
    uint16_t agc_gain = (xl_RF_2_4G->RSSI >> 8) & 0x7f;
    uint16_t agc      = ((agc_gain >> 4) + 1) * 6 + (agc_gain & 0xf) * 2;

    uint8_t loca_agc  = (xl_RF_2_4G->PGA_SETTING >> 24) & 0xff;

    if (loca_agc == agc) {
        rssi_dbm = ((esti_dbm * 100) / 16 - (87 + agc + 10) * 100) / 100;
    } else {
        rssi_dbm = ((esti_dbm * 100) / 16 - (87 + agc) * 100) / 100;
    }

    if (rssi_dbm <= (-93)) {
        rssi_dbm = rssi_dbm - (93 + rssi_dbm) / 2 - (93 + rssi_dbm) % 2;
    } else if (rssi_dbm <= (-90) && (rssi_dbm > (-93))) {
        rssi_dbm = rssi_dbm - (90 + rssi_dbm) / 2 - (90 + rssi_dbm) % 2;
    } else if (rssi_dbm <= (-85) && (rssi_dbm > (-90))) {
        rssi_dbm = rssi_dbm - (85 + rssi_dbm) / 2 - (85 + rssi_dbm) % 2;
    } else if ((rssi_dbm <= (-80)) && (rssi_dbm > (-85))) {
        rssi_dbm = rssi_dbm - (80 + rssi_dbm) / 2 - (80 + rssi_dbm) % 2;
    } else if ((rssi_dbm <= (-70)) && (rssi_dbm > (-80))) {
        rssi_dbm = rssi_dbm - (70 + rssi_dbm) / 2 - (70 + rssi_dbm) % 2;
    } else if ((rssi_dbm <= (-60)) && (rssi_dbm > (-70))) {
        rssi_dbm = rssi_dbm - (60 + rssi_dbm) / 2 - (60 + rssi_dbm) % 2;
    } else if ((rssi_dbm <= (-50)) && (rssi_dbm > (-60))) {
        rssi_dbm = rssi_dbm - (50 + rssi_dbm) / 2 - (50 + rssi_dbm) % 2;
    } else if (rssi_dbm <= (-40) && (rssi_dbm > (-50))) {
        rssi_dbm = rssi_dbm - (40 + rssi_dbm) / 2 - (40 + rssi_dbm) % 2;
    } else if (rssi_dbm <= (-30) && (rssi_dbm > (-40))) {
        rssi_dbm = rssi_dbm - (30 + rssi_dbm) / 2 - (30 + rssi_dbm) % 2;
    } else if (rssi_dbm <= (-20) && (rssi_dbm > (-30))) {
        rssi_dbm = rssi_dbm - (20 + rssi_dbm) / 2 - (20 + rssi_dbm) % 2;
    } else if (rssi_dbm <= (-10) && (rssi_dbm > (-20))) {
        rssi_dbm = rssi_dbm - (10 + rssi_dbm) / 2 - (10 + rssi_dbm) % 2;
    } else if (rssi_dbm <= (0) && (rssi_dbm > (-10))) {
        rssi_dbm = rssi_dbm - (0 + rssi_dbm) / 2 - (0 + rssi_dbm) % 2;
    }
    return rssi_dbm;
}

#ifdef xl24XX_MCU

/**
 * @name        rf_set_pbt_hl_ord
 * @details     Configure the sending order of the pseudo Bluetooth length field
 * @param       bool - ord: 0-LSB 1-MSB
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_hl_ord(bool ord)
{
    xl_RF_2_4G->FEATURE &= ~(1 << 27);
    xl_RF_2_4G->FEATURE |= (1 << 27);

    uint8_t ret          = (xl_RF_2_4G->FEATURE >> 27) & 0x1;

    if (ret == ord) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_hl_offset
 * @details     The pseudo-Bluetooth Length field is offset in the header
 * @param       uint16_t - hl_offset: 0-The length field is not offset after the access code
 *                                    1-The length field is offset by 1-bit after the access code
 *                                    ...
 *                                    16-The length field is offset by 16-bit after the access code
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_hl_offset(uint16_t hl_offset)
{

    if (hl_offset > 16) {
        LOGI("The parameter is incorrect\n");
        return 1;
    }

    xl_RF_2_4G->FEATURE &= ~(0x1f << 22);
    xl_RF_2_4G->FEATURE |= (hl_offset << 22);

    uint8_t ret          = (xl_RF_2_4G->FEATURE >> 22) & 0x1f;

    if (ret == hl_offset) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_h_len
 * @details     The number of bytes in the pseudo-Bluetooth header field
 * @param       uint8_t - handler_len: 0- 1 byte
 *                                     1- 2 bytes
 *                                     2- 3 bytes
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_h_len(uint8_t handler_len)
{
    if (handler_len > 2) {
        LOGI("The parameter is incorrect\n");
        return 1;
    }

    xl_RF_2_4G->FEATURE &= ~(0x3 << 20);
    xl_RF_2_4G->FEATURE |= (handler_len << 20);

    uint8_t ret          = (xl_RF_2_4G->FEATURE >> 20) & 0x3;

    if (ret == handler_len) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_en
 * @details     Pseudo-Bluetooth enabled
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_en(void)
{
    xl_RF_2_4G->FEATURE |= (1 << 19);

    uint8_t ret          = (xl_RF_2_4G->FEATURE >> 19) & 1;

    if (ret == 1) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_off
 * @details     Pseudo Bluetooth off
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_off(void)
{
    xl_RF_2_4G->FEATURE &= ~(1 << 19);

    uint8_t ret          = (xl_RF_2_4G->FEATURE >> 19) & 0x1;

    if (ret == 0) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_crc_bit_inv
 * @details     CRC bit negation
 * @param       bool - crc_inv:0 - Do not reverse  1-Counter
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_crc_bit_inv(bool crc_inv)
{
    if (crc_inv) {
        xl_RF_2_4G->FEATURE |= (1 << 18);
    } else {
        xl_RF_2_4G->FEATURE &= ~(1 << 18);
    }

    uint8_t ret = (xl_RF_2_4G->FEATURE >> 18) & 0x1;

    if (ret == crc_inv) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_ack_type
 * @details     Pseudo Bluetooth off
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_ack_type(bool ack_type)
{
    if (ack_type) {
        xl_RF_2_4G->FEATURE |= (1 << 17);
    } else {
        xl_RF_2_4G->FEATURE &= ~(1 << 17);
    }

    uint8_t ret = (xl_RF_2_4G->FEATURE >> 17) & 0x1;

    if (ret == ack_type) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pid_det
 * @details     Whether or not to check for PID
 * @param       bool - pin_en :0-Not detected 1-detect
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pid_det(bool pin_en)
{
    if (pin_en) {
        xl_RF_2_4G->FEATURE |= (1 << 16);
    } else {
        xl_RF_2_4G->FEATURE &= ~(1 << 16);
    }

    uint8_t ret = (xl_RF_2_4G->FEATURE >> 16) & 0x1;

    if (ret == pin_en) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_fifo_len
 * @details     FIFO depth configuration
 * @param       bool - length_fifo:0-The depth is 128 bytes
 *                                 1-The depth is 256 bytes
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_fifo_len(bool length_fifo)
{
    if (length_fifo) {
        xl_RF_2_4G->FEATURE |= (1 << 10);
    } else {
        xl_RF_2_4G->FEATURE &= ~(1 << 10);
    }

    uint8_t ret = (xl_RF_2_4G->FEATURE >> 10) & 0x1;

    if (ret == length_fifo) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_get_pend_rxfrem_len
 * @details     Obtain the length of the data
 * @param       void
 * @retval      uint16_t len
 * @author      mahaitao
 * @date        2025-01-07
 */
uint16_t rf_get_pend_rxfrem_len(void)
{
    uint8_t fifo_len = (xl_RF_2_4G->FEATURE & 0x1) >> 10;
    if (fifo_len)
        return xl_RF_2_4G->RX_FIFO_LEN & 0x1ff;
    else
        return xl_RF_2_4G->RX_FIFO_LEN & 0xff;
}

/**
 * @name        rf_set_pbt_auto_trx
 * @details     Hardware automatic transceiver switching configuration
 * @param       bool - auto_trx: 0-disable 1-enable
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_auto_trx(bool auto_trx)
{
    if (auto_trx) {
        xl_RF_2_4G->PBT_CONFIG |= (1 << 29);
    } else {
        xl_RF_2_4G->PBT_CONFIG &= ~(1 << 29);
    }

    uint8_t ret = (xl_RF_2_4G->PBT_CONFIG >> 29) & 0x1;

    if (ret == auto_trx) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_pld_len_offset
 * @details     Pseudo Bluetooth Payload length offset, this value is a signed number, and the value range is
 * -16~+15
 * @param       uint8_t - offset : 0x10 deputies - 16
 *                                 0x00 stands for 0
 *                                 0x0F stands for +15
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_pld_len_offset(uint8_t offset)
{
    if (offset > 0x1f) {
        LOGI("The parameter is incorrect\n");
        return 1;
    }

    xl_RF_2_4G->PBT_CONFIG &= ~(0x1f << 20);
    xl_RF_2_4G->PBT_CONFIG |= (offset << 20);

    uint8_t ret             = (xl_RF_2_4G->PBT_CONFIG >> 20) & 0x1f;

    if (ret == offset) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_crc_init
 * @details     Pseudo Bluetooth CRC initial value configuration(24 bits)
 * @param       uint32_t init_val
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_crc_init(uint32_t init_val)
{
    xl_RF_2_4G->PBT_CONFIG &= ~(0xffffff);
    xl_RF_2_4G->PBT_CONFIG |= (init_val & 0xffffff);

    uint8_t ret             = (xl_RF_2_4G->PBT_CONFIG >> 0) & 0xffffff;

    if (ret == init_val) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_config
 * @details     Pseudo-Bluetooth-related configurations
 * @param       uint8_t pbt_auto_trx
 *              int len_offset
 *              uint32_t pbt_crc_init
 * @retval      void
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_config(uint8_t pbt_auto_trx, int len_offset, uint32_t pbt_crc_init)
{
    rf_set_pbt_auto_trx(pbt_auto_trx);
    rf_set_pbt_pld_len_offset(len_offset);
    rf_set_pbt_crc_init(pbt_crc_init);
    return 0;
}

/**
 * @name        rf_get_pbt_timer
 * @details     Pseudo Bluetooth timer, starts counting when PBT_EN=1, and clears 0 when PBT_EN=0
 *              The counter accuracy depends on the SOC AHB clock frequency, e.g. 15.625ns when the clock frequency is
 * 64MHz
 * @param       void
 * @retval      timer
 * @author      mahaitao
 * @date        2025-01-07
 */
uint32_t rf_get_pbt_timer(void) { return xl_RF_2_4G->PBT_TIMER; }

/**
 * @name        rf_get_pbt_sync_timer
 * @details     The pseudo-Bluetooth RX receives the value of the Bluetooth timer at the time of the synchronization
 * word
 * @param       void
 * @retval      timer
 * @author      mahaitao
 * @date        2025-01-07
 */
uint32_t rf_get_pbt_sync_timer(void) { return xl_RF_2_4G->PBT_SYNC_TIME; }

/**
 * @name        rf_set_pbt_tx_head
 * @details     Pseudo-Bluetooth Tx Packet header configuration, LSB transmits first
 * @param       uint8_t *hadnler_buff
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_tx_head(uint8_t *hadnler_buff)
{
    uint8_t handler_len = (xl_RF_2_4G->FEATURE >> 20) & (0x3);
    switch (handler_len) {
    case 0:
        xl_RF_2_4G->PBT_TX_HEAD = hadnler_buff[0];
        break;
    case 1:
        xl_RF_2_4G->PBT_TX_HEAD = (hadnler_buff[0] << 8) | hadnler_buff[1];
        break;
    case 2:
        xl_RF_2_4G->PBT_TX_HEAD = (hadnler_buff[0] << 16) | (hadnler_buff[1] << 8) | (hadnler_buff[0]);
        break;

    default:
        break;
    }
    return 0;
}

/**
 * @name        rf_set_pbt_rx_head
 * @details     pseudo-Bluetooth Rx Packet header configuration,
 * @param       uint8_t *hadnler_buff
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_rx_head(uint8_t *hadnler_buff)
{
    uint8_t handler_len = (xl_RF_2_4G->FEATURE >> 20) & (0x3);

    switch (handler_len) {
    case 0:
        xl_RF_2_4G->PBT_RX_HEAD = hadnler_buff[0];
        break;
    case 1:
        xl_RF_2_4G->PBT_RX_HEAD = (hadnler_buff[0] << 8) | hadnler_buff[1];
        break;
    case 2:
        xl_RF_2_4G->PBT_RX_HEAD = (hadnler_buff[0] << 16) | (hadnler_buff[1] << 8) | (hadnler_buff[0]);
        break;

    default:
        break;
    }
    return 0;
}

/**
 * @name        rf_set_pbt_rx2tx_timer
 * @details     Pseudo Bluetooth automatic transceiver mode RX to TX interval setting
 *              Accuracy: 62.5ns
 *              Time setting range: 0~255.9375us
 * @param       uint16_t timer
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_rx2tx_timer(uint16_t timer)
{
    xl_RF_2_4G->PBT_AUTO_TRX_TIME &= ~(0xfff << 12);
    xl_RF_2_4G->PBT_AUTO_TRX_TIME |= ((timer & 0xfff) << 12);

    uint8_t ret                    = (xl_RF_2_4G->PBT_CONFIG >> 12) & 0xfff;

    if (ret == timer) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_tx2rx_timer
 * @details     Pseudo Bluetooth automatic transceiver mode TX to RX interval time setting
 *              Accuracy: 62.5ns
 *              Time setting range: 0~255.9375us
 * @param       uint16_t timer
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_tx2rx_timer(uint16_t timer)
{
    xl_RF_2_4G->PBT_AUTO_TRX_TIME &= ~(0xfff << 0);
    xl_RF_2_4G->PBT_AUTO_TRX_TIME |= ((timer & 0xfff) << 0);

    uint8_t ret                    = (xl_RF_2_4G->PBT_CONFIG >> 0) & 0xfff;

    if (ret == timer) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_auto_trx_timer
 * @details     Pseudo Bluetooth automatic transceiver mode RX, TX interval time setting
 * @param       uint16_t pbt_rx2tx_timer
 *              uint16_t pbt_tx2rx_timer
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_auto_trx_timer(uint16_t pbt_rx2tx_timer, uint16_t pbt_tx2rx_timer)
{
    rf_set_pbt_rx2tx_timer(pbt_rx2tx_timer);
    rf_set_pbt_tx2rx_timer(pbt_tx2rx_timer);
    return 0;
}

/**
 * @name        rf_set_pbt_crc_fail_on
 * @details     reflect PBT_CRC_FAIL as active lowinterrupt on IRQ pin
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_crc_fail_on(void)
{
    xl_RF_2_4G->CFG_TOP |= (1UL << 31);

    uint8_t ret          = (xl_RF_2_4G->CFG_TOP >> 31) & 0x1;

    if (ret) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pbt_crc_fail_off
 * @details     interrupt not reflected on IRQ pin
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pbt_crc_fail_off(void)
{
    xl_RF_2_4G->CFG_TOP &= ~(1UL << 31);
    uint8_t ret          = (xl_RF_2_4G->CFG_TOP >> 31) & 0x1;

    if (!ret) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_sync_inter_on
 * @details     reflect RX_SYNC as active lowinterrupt on IRQ pin
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_sync_inter_on(void)
{
    xl_RF_2_4G->CFG_TOP |= (1 << 30);

    uint8_t ret          = (xl_RF_2_4G->CFG_TOP >> 30) & 0x1;

    if (ret) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_sync_inter_off
 * @details     interrupt not reflected on IRQ pin
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_sync_inter_off(void)
{
    xl_RF_2_4G->CFG_TOP &= ~(1 << 30);

    uint8_t ret          = (xl_RF_2_4G->CFG_TOP >> 30) & 0x1;

    if (!ret) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_whiten_value
 * @details     The whitening method of Panqi linear feedback shifts the initial value of the register
 *              Note: In pseudo-Bluetooth mode, this register is the initial value of pseudo-Bluetooth mode
 * whitening
 * @param       uint8_t - value
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_whiten_value(uint8_t value)
{
    xl_RF_2_4G->CFG_TOP &= ~(0xff << 23);
    xl_RF_2_4G->CFG_TOP |= (value << 23);

    uint8_t ret          = (xl_RF_2_4G->CFG_TOP >> 23) & 0x1;

    if (ret == value) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_panchip_whiten_on
 * @details     Adopt the whitening method of Panchip
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_panchip_whiten_on(void)
{
    xl_RF_2_4G->CFG_TOP |= (1 << 22);

    uint8_t ret          = (xl_RF_2_4G->CFG_TOP >> 22) & 0x1;

    if (ret) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_panchip_whiten_off
 * @details     The whitening option is controlled by bit[2] (WHITEN_OPT).
 * @param       void
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_panchip_whiten_off(void)
{
    xl_RF_2_4G->CFG_TOP &= ~(1 << 22);

    uint8_t ret          = (xl_RF_2_4G->CFG_TOP >> 22) & 0x1;

    if (!ret) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_whiten_opt
 * @details     Whiten option
 * @param       uint8_t whiten_opt :0-34B (ssv7241); 1-PN9 (CC2500)
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_whiten_opt(uint8_t whiten_opt)
{
    xl_RF_2_4G->CFG_TOP |= (1 << 12);

    uint8_t ret          = (xl_RF_2_4G->CFG_TOP >> 12) & 0x1;

    if (ret == whiten_opt) {
        return 0;
    } else {
        return 1;
    }
}

/**
 * @name        rf_set_pllon_lock_time
 * @details     PLL lock time configuration
 * @param       uint8_t pll_timer:0x0: 20us;
 *                                0x1: 27.5us;
 *                                ...
 *                                0xF: 132.5us
 * @retval      ret:0-successful 1-error
 * @author      mahaitao
 * @date        2025-01-07
 */
uint8_t rf_set_pllon_lock_time(uint8_t pll_timer)
{
    if (pll_timer > 0xf) {
        LOGI("The parameter is incorrect\n");
        return 1;
    }

    xl_RF_2_4G->SETUP_AW &= ~(0xf << 4);
    xl_RF_2_4G->SETUP_AW |= (pll_timer << 4);

    uint8_t ret           = (xl_RF_2_4G->SETUP_AW >> 4) & 0xf;

    if (ret == pll_timer) {
        return 0;
    } else {
        return 1;
    }
}

uint8_t rf_clk_div23_en_soften_on(void)
{
    xl_BT_RF->BT.rf_ctrl1_l |= (1 << 11);
    return 0;
}

uint8_t rf_clk_div23_en_soften_off(void)
{
    xl_BT_RF->BT.rf_ctrl1_l &= ~(1 << 11);
    return 0;
}

uint8_t rf_clk_div23_en_soft_on(void)
{
    xl_BT_RF->BT.rf_ctrl1_l |= (1 << 10);
    return 0;
}

uint8_t rf_clk_div23_en_soft_off(void)
{
    xl_BT_RF->BT.rf_ctrl1_l &= ~(1 << 10);
    return 0;
}

uint8_t rf_chan_mult_1p5_soften_on(void)
{
    *((volatile uint32_t *)(BLE_COMMON_BASE + 0x70)) |= (1 << 19);
    return 0;
}

uint8_t rf_chan_mult_1p5_soften_off(void)
{
    *((volatile uint32_t *)(BLE_COMMON_BASE + 0x70)) &= ~(1 << 19);
    return 0;
}

uint8_t rf_chan_mult_1p5_soft_on(void)
{
    *((volatile uint32_t *)(BLE_COMMON_BASE + 0x70)) |= (1 << 18);
    return 0;
}

uint8_t rf_chan_mult_1p5_soft_off(void)
{
    *((volatile uint32_t *)(BLE_COMMON_BASE + 0x70)) &= ~(1 << 18);
    return 0;
}

#endif
