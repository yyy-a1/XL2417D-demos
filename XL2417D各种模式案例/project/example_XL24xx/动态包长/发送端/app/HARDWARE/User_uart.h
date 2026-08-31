#ifndef __USER_UART_H__
#define __USER_UART_H__

#include "main.h"
#include "xl_drv_uart.h"
#include "XL24xx_rf_2_4g.h"
#include "USERAPP.h"	

void uart_receive_cb(uint8_t *buff, uint16_t len);
void User_Uart_Init(void);



















#endif 
