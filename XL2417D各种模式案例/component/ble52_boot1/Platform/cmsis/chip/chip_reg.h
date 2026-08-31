#ifndef		__XINC_HW_H
#define		__XINC_HW_H

#include    "chip_map.h"

typedef		short 				int16_t;
typedef		int 				int32_t;
typedef		long long 			int64_t;
typedef		unsigned char 		uint8_t;
typedef 	unsigned short 		uint16_t;
typedef 	unsigned int 		uint32_t;
typedef 	unsigned long long 	uint64_t;

#define     DMAS_CHx_SAR(a)     ((volatile unsigned *)(DMAS_BASE + 0x40 + (a * 0x20)))
#define     DMAS_CHx_DAR(a)     ((volatile unsigned *)(DMAS_BASE + 0x44 + (a * 0x20)))
#define     DMAS_CHx_CTL0(a)    ((volatile unsigned *)(DMAS_BASE + 0x48 + (a * 0x20)))
#define     DMAS_CHx_CTL1(a)    ((volatile unsigned *)(DMAS_BASE + 0x4C + (a * 0x20)))
#define     DMAS_CHx_CA(a)      ((volatile unsigned *)(DMAS_BASE + 0x50 + (a * 0x20)))


#define     DMAC_SAR(a)     	((volatile unsigned *)(DMAC_BASE + 0x00 + (a * 0x58)))
#define     DMAC_DAR(a)     	((volatile unsigned *)(DMAC_BASE + 0x08 + (a * 0x58)))
#define     DMAC_LLP(a)    		((volatile unsigned *)(DMAC_BASE + 0x10 + (a * 0x58)))
#define     DMAC_CTL_L(a)   	((volatile unsigned *)(DMAC_BASE + 0x18 + (a * 0x58)))
#define     DMAC_CTL_H(a)   	((volatile unsigned *)(DMAC_BASE + 0x1c + (a * 0x58)))
#define     DMAC_CFG_L(a)   	((volatile unsigned *)(DMAC_BASE + 0x40 + (a * 0x58)))
#define     DMAC_CFG_H(a)   	((volatile unsigned *)(DMAC_BASE + 0x44 + (a * 0x58)))
#define     DMAC_SGR(a)   		((volatile unsigned *)(DMAC_BASE + 0x48 + (a * 0x58)))
#define     DMAC_DSR(a)   		((volatile unsigned *)(DMAC_BASE + 0x50 + (a * 0x58)))


#define     __write_hw_reg32(reg,val)  ((*reg) = (val))
#define     __read_hw_reg32(reg, val)  ((val) = (*reg))  


#endif
