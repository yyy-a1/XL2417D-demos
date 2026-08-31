#ifndef	_USERAPP_
#define	_USERAPP_

#define	RF_PACKET_SIZE   32

void rf_switch_mode(uint8_t mode, uint16_t channel);
uint8_t RxHandler(void);
#endif
