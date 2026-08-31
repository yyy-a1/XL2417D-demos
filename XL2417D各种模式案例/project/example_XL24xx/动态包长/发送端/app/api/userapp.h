#ifndef	_USERAPP_
#define	_USERAPP_

#define	C_COMMAND_APP    0X06
#define	C_COMMAND_REQ    0X08
#define	C_COMMAND_RES    0X02 

#define	C_PAIR_CHANNEL      61
#define	C_PAIR_CHANNEL_RX   60

#define	LED_ON()      xl_gpio_write_pin(GPIO_1,GPIO_PIN_RESET)
#define	LED_OFF()     xl_gpio_write_pin(GPIO_1,GPIO_PIN_SET)

#define	RF_PACKET_SIZE   11

#define	C_SLEEP_TMR		    6000  //10分钟
//#define	C_SLEEP_TMR		    60  //6s钟

extern uint8_t 		gLoopTime;
extern uint8_t    gSleepTime;
extern uint8_t 		gLedPwm;
extern uint8_t 		gLoopTime0;
extern uint8_t 		gTimrBase;
extern uint16_t  	gTimrBase2;
extern uint16_t   gMatchTime;

void rf_switch_mode(uint8_t mode, uint16_t channel);
void KeyScanhandle(void);
void SleepCheckHandle(void);
void KeyScan(void);
void TxrxHandler(void);
void mcu_Screening(void);
void LvdDetect(void);
void RxLostDetect(void);
void ledhandler(void);
void IoInit(void);
void TestSleep(void);
void SleepTest(void);
void matchtimehanler(void);
void SleepHandler(void);
void DeepSleep_Demo(void);
void timer_init(uint8_t timer_id, uint32_t timer_cnt);
#endif
