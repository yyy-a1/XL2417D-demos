/*!
 * \file      xl_hal_usb.h
 *
 * \brief     The header of xl_hal_usb.c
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

#ifndef	__xl_HAL_USB_H_
#define	__xl_HAL_USB_H_


/*-----------------------------------------------------------------------------------
	                               INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include <stdint.h>

/*------------------------------------------------------------------------------------
	                                    Macros
 -------------------------------------------------------------------------------------*/
//#define SET_REG_BIT(REG, BIT)     ((REG) |= (BIT))

//#define CLEAR_REG_BIT(REG, BIT)   ((REG) &= ~(BIT))

//#define READ_BIT(REG, BIT)        ((REG) & (BIT))

//#define CLEAR_REG(REG)            ((REG) = (0x0))

//#define WRITE_REG(REG, VAL)       ((REG) = (VAL))

//#define READ_REG(REG)             ((REG))

#define PULL_UP                       1U
#define PULL_DOWN                     0U

/*------------------------------------------------------------------------------------
	                                Exported Functions
 ------------------------------------------- -----------------------------------------*/
void USB_Phy_DM_Oprt(uint32_t bit);
void USB_Phy_DP_Oprt(uint32_t bit);
void USB_Phy_Enable( void );
void USB_Phy_Disable( void );
void USB_PLL_Enable( void );
void USB_PLL_Disable( void );
void USB_Phy_Init( void );
void USB_Phy_Deinit( void );
void USB_Phy_Reset( void );
void USB_Current_Ctrl( uint8_t val );


#endif /* __xl_HAL_USB_H_ */

