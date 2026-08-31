/* ---------------------------------------------------------------------------------------------------
@@ File  : hw_otp.c
@@ ---------------------------------------------------------------------------------------------------
@@ useage: spi flash boot process.
----------------------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------------------
	INCLUDE HEADE FILES
----------------------------------------------------------------------------------------------------*/
#include    "Platform.h"

#define OTP_REGS_BASE                0x1004F000
	
#define OTP_CTRL                ((volatile unsigned *)(OTP_REGS_BASE + 0x00))
#define OTP_TIMING_LP                ((volatile unsigned *)(OTP_REGS_BASE + 0x04))
#define OTP_TIMING_READ                ((volatile unsigned *)(OTP_REGS_BASE + 0x08))
#define OTP_TIMING_PROG1                  ((volatile unsigned *)(OTP_REGS_BASE + 0x0c))
#define OTP_TIMING_PROG2                   ((volatile unsigned *)(OTP_REGS_BASE + 0x10))
#define OTP_PROG_ADDR                 ((volatile unsigned *)(OTP_REGS_BASE + 0x14))
#define OTP_PROG_DATA                ((volatile unsigned *)(OTP_REGS_BASE + 0x18))	
#define OTP_PROG_START                ((volatile unsigned *)(OTP_REGS_BASE + 0x1c))	
#define OTP_PROG_STATE                 ((volatile unsigned *)(OTP_REGS_BASE + 0x20))
#define OTP_SOFT_CTRL                 ((volatile unsigned *)(OTP_REGS_BASE + 0x24))
#define OTP_STATUS                    ((volatile unsigned *)(OTP_REGS_BASE + 0x28))	

#define OPT_CTL                  ((volatile unsigned *)(0x40000000 + 0x274))
	
#define OTP_MEMORY              ((volatile unsigned *)(0x10040000))

#define setbit(x,y) ((x) |= (1<<(y)))
#define clrbit(x,y) ((x) &= ~(1<<(y)))

#define FLAG_H  'X'
#define FLAG_L  'C'
#define JUMP_OFFSET_MIN 0x10
#define JUMP_OFFSET_MAM 0x1000

uint8_t otp_index_buf[4] = {0};
uint32_t test = 0;
void otp_read_word(uint16_t	OffsetAddR, uint32_t *buff)
{
	  *buff = *(uint32_t*)(OTP_MEMORY+OffsetAddR);
}	
__asm   void jmp_FW_code(uint32_t jmp_addR);
/* ---------------------------------------------------------------------------------------------------
- 函数名称: Boot_startup_otp
- 函数功能: 外部功能接口
----------------------------------------------------------------------------------------------------*/
char	Boot_startup_otp(void)
{
	 uint32_t    val;
	 int32_t    status_cnt = 0x9100; //timeout to run flash_code
	 uint16_t    index;
	 __read_hw_reg32(OTP_CTRL, val);
	 clrbit(val,1); clrbit(val,0);
	 __write_hw_reg32(OTP_CTRL , val);
	
	do
	{  
	   status_cnt--;
	   __read_hw_reg32(OTP_STATUS, val);
	}while((!(val &0x02))&&(status_cnt>1));	
	
	if(status_cnt <= 1) return -1;
	
	__read_hw_reg32(OTP_CTRL, val);
	setbit(val,3);
	__write_hw_reg32(OTP_CTRL , val);//PCE_HW_EN=1
	for(int i=0;i<400;i++); //delay 100us
	setbit(val,5);
	__write_hw_reg32(OTP_CTRL , val);//OTP_PCLK_GATE=1
	for(int i=0;i<40;i++); //delay 10us
	
	otp_read_word(0, (uint32_t*)otp_index_buf);
	
	if((otp_index_buf[3] != FLAG_H)||(otp_index_buf[2] != FLAG_L))
	{
	   return -1;
	}	
	
	index = otp_index_buf[1]*0x100 + otp_index_buf[0];
	if((index<JUMP_OFFSET_MIN)||(index>JUMP_OFFSET_MAM))
	{
	   return -1;
	}	
	
	jmp_FW_code(0x10040000+index);
}