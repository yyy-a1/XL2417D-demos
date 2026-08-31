/*!
 * \file      xl_reg_offset.h
 *
 * \brief     The header of xc registers offset index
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

#ifndef _xl_REG_OFFSET_H_
#define _xl_REG_OFFSET_H_

#define AOTIMER0_IDX              0U
#define AOTIMER1_IDX              1U
// #define AOTIMER_OFFSET            {0x00, 0x14}
#define TIMER0_IDX              0U
#define TIMER1_IDX              1U
#define TIMER2_IDX              2U
#define TIMER3_IDX              3U

#define PWM0_IDX                0U
#define PWM1_IDX                1U
#define PWM2_IDX                2U
#define PWM3_IDX                3U
#define PWM4_IDX                4U
#define PWM5_IDX                5U

#define UART0_IDX                (uint8_t)0U
#define UART1_IDX                (uint8_t)1U
#define UART2_IDX                (uint8_t)2U

#define PWM_TIMER0_IDX          0U
#define PWM_TIMER1_IDX          1U
#define PWM_TIMER2_IDX          2U
#define PWM_TIMER3_IDX          3U
#define PWM_TIMER4_IDX          4U
#define PWM_TIMER5_IDX          5U

#if (USE_XIP == 0)
#define SPI0_IDX                  0U
#endif
#define SPI1_IDX                  1U
#define SPI2_IDX                  2U

const static unsigned char aotimer_offset[2] = {0x00, 0x14};
const static unsigned char timer_offset[4] = {0x00, 0x14, 0x28, 0x3C};
const static unsigned short pwm_offset[6] = {0x00, 0x40, 0x400, 0x440, 0x800, 0x840};
const static unsigned short uart_offset[3] ={0x00, 0x1000, 0x1400};
const static unsigned short spi_offset[3] ={0x00, 0x1000, 0x1800};

//#include "XL24xx.h"
#endif // _xl_REG_OFFSET_H_
