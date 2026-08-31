#ifndef _BSP_CALIB_RC16M_H_
#define _BSP_CALIB_RC16M_H_

 
  
typedef struct
{
	uint32_t USB_RET1N:1;
	uint32_t AES_RET1N:1;
	uint32_t NA2:1;
	uint32_t NA3:1;
	uint32_t BB_PLL1_64M_EN:1;
	uint32_t BB_PLL2_480M_EN:1;
	uint32_t BB_WB_SEL:1;
	uint32_t BB_WFRX_MODE_SEL:1;
	uint32_t BB_BT_AGC_MODE:1;
	uint32_t sel_24g_iq_hwpin:1;
	uint32_t sel_24g_agc:1;
	uint32_t usbphy_debug:1;
	uint32_t rom_pd:1;
	uint32_t rom_ls:1;
	uint32_t rf24g_hwagc_en:1;
	uint32_t rf24g_dac_sample_edge:1;
	uint32_t rc16m_en_soft:1;
	uint32_t rc16m_ctune:2;
	uint32_t NA19:1;
	uint32_t rc16m_rtune:8;
	uint32_t boot_done:1;
	uint32_t rc16m_disalbe:1;
	uint32_t RESERVED:2;
}CPR_RF_REG0_T;





#endif
