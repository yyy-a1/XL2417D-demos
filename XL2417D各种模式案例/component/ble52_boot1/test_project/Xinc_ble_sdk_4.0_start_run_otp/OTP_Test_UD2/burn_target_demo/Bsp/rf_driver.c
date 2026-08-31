
#include <string.h>
#include    "stdint.h"
#include "xinc_reg.h"

#include "hhw_register.h"
#include "hhw_jal_defs.h"

#define RF_BASE 0X4002F000

//#define QFN32
#define SSOP16


static mHWreg_Create_Cache_Register(JAL_SER_ESER_CTRL_REG) = 0;

#define mHWreg_Logical_OR_With_Cache_Register(Register, Value) \
       ( Cache_##Register |= Value )

#define mHWreg_Logical_AND_With_Cache_Register(Register, Value) \
       ( Cache_##Register &= Value )


void HWdelay_Wait_For_Serial_Interface_Busy_us(u_int32 units_of_u_secs)
{
    u_int32 i, delay_time;
    delay_time = 1 * units_of_u_secs;
    for (i = 0; i < delay_time; i++)
    {
        if (mHWreg_Get_Register(JAL_SER_CFG_REG) & BIT31)
            break;
    }
	
}

void HWdelay_Wait_For_Serial_Interface_Idle(void)
{
   /* 
     * Poll the Busy bit on JAL_SER_CFG to ensure fully written 
     */
    while (mHWreg_Get_Register(JAL_SER_CFG_REG) & BIT31)
    {
		if (mGetHWEntry(JAL_SPI_NOW_CONFLICT))
		{
			//HW_set_spi_now_conflict_clr(1);
			mSetHWEntry(JAL_SPI_NOW_CONFLICT_CLR, 1);
			//HW_set_ser0_wr_clr(1);
			mSetHWEntry(JAL_SER0_WR_CLR, 1); 
		}
		//TRAhcit_Call_Poll_Rx();/* Stay here until the busy bit goes low.*/
    }
	
}








void _HWradio_ProgNow_xinc(uint32_t in_val)
{
	/* must wait if SPI bus is busy */
	HWdelay_Wait_For_Serial_Interface_Idle();
		

	/* specify data to write */
	mHWreg_Assign_Register(JAL_SER_ESER_DATA_0, in_val);
	
	/* specify NOW mode */
	mHWreg_Assert_Cache_Bit(JAL_SER_ESER_CTRL_REG, JAL_SER_NOW);
	mHWreg_Store_Cache_Register(JAL_SER_ESER_CTRL_REG);	
	
	/* must wait until SPI transition to busy or timeout */
	HWdelay_Wait_For_Serial_Interface_Busy_us(5);
	/*while (!(mHWreg_Get_Register(JAL_SER_CFG_REG) & BIT31))
		{
		};*/
	
	
	/* must wait if SPI bus is busy */
	HWdelay_Wait_For_Serial_Interface_Idle();

	/* disable NOW mode */
	mHWreg_Clear_Cache_Bit(JAL_SER_ESER_CTRL_REG, JAL_SER_NOW);
	mHWreg_Store_Cache_Register(JAL_SER_ESER_CTRL_REG);
}


//**********************************************************************
u_int32 _HWradio_ReadNow_xinc(u_int32 Reg_To_Read)
{
    u_int32 val;
	u_int32 wait_j = 0;
    /* must wait if SPI bus is busy */
    HWdelay_Wait_For_Serial_Interface_Idle();             		
	    	
    /* specify data to read */
	mHWreg_Assign_Register(JAL_SER_ESER_DATA_0, Reg_To_Read<<16);

	/* specify NOW mode */
    mHWreg_Assert_Cache_Bit(JAL_SER_ESER_CTRL_REG, JAL_SER_NOW);
    mHWreg_Store_Cache_Register(JAL_SER_ESER_CTRL_REG);
	
    /* wait until SPI transition to busy or timeout */
   // HWdelay_Wait_For_Serial_Interface_Busy_us(5);
	while (!(mHWreg_Get_Register(JAL_SER_CFG_REG) & BIT31))
		{
		};
	
    /* must wait if SPI bus is busy */
    HWdelay_Wait_For_Serial_Interface_Idle();

	/* read data specified */
	val = mHWreg_Get_Register(JAL_SER_READ_DATA);

	/* disable NOW mode */
    mHWreg_Clear_Cache_Bit(JAL_SER_ESER_CTRL_REG, JAL_SER_NOW);
    mHWreg_Store_Cache_Register(JAL_SER_ESER_CTRL_REG);
	return(val);
}



void SER_WRITE(unsigned int regAddr,unsigned int regValue)
{
#if (__DEBUG_IO_ENABLE_XINC == 1)
    __DEBUG_IO_0_HIGH_XINC();

	_HWradio_ProgNow_xinc(0x80000000|regAddr<<16|regValue);
	__DEBUG_IO_0_LOW_XINC();
#else
    _HWradio_ProgNow_xinc(0x80000000|regAddr<<16|regValue);

#endif
	
}
unsigned int SER_READ(unsigned int regAddr,unsigned int *regValue)
{
#if (__DEBUG_IO_ENABLE_XINC == 1)
    __DEBUG_IO_0_HIGH_XINC();

	*regValue=_HWradio_ReadNow_xinc(regAddr);
	__DEBUG_IO_0_LOW_XINC();	
#else
    *regValue=_HWradio_ReadNow_xinc(regAddr);
#endif
    return 0;
}












void ble_rccali(void);

typedef struct
{
    int chan;
    char* div_integer;
    char* div_fractional;    
}div_t;
// set bit
#define setbit(x,y) ((x) |= (1<<(y)))
#define clrbit(x,y) ((x) &= ~(1<<(y)))

#define SPI_CTL setbit(*(uint32_t volatile*)(0x40000000+0x130),0)
#define AHB_CTL clrbit(*(uint32_t volatile*)(0x40000000+0x130),0)

void wbit(uint16_t reg_addr,int start,int end,char* bit_str);
void set_ch(int ch);
                           
                            
uint16_t fpga_spi_read(uint32_t reg_addr)
{
    uint32_t spi_addr = reg_addr/4;   // read: MSB is 1
    uint32_t value; 
    //在这里添加spi读接口
    SER_READ(spi_addr, &value);
    
    return value;
}

int fpga_spi_write(uint32_t reg_addr, uint32_t reg_val)
{
    uint32_t spi_addr = reg_addr/4;             //write:MSB  is 0
    //在这个添加spi写接口  
    SER_WRITE(spi_addr, reg_val);
    
    return 0;
}
#define reversebit(x,y) (x)^=(1<<(y))
void Dcoc_Calib(uint16_t i,uint16_t q)
{
	uint16_t   dac_i;
	uint16_t   dac_q;
	uint16_t   calib_val;


    //求原码,高位取反
	reversebit(i,9);
	reversebit(q,9);
	

	float I = abs(i - 512);
	float Q = abs(q - 512);
	
	float adc_i = I*733/1024;
	float adc_q = Q*733/1024;
	dac_i = (uint16_t)(adc_i/13.6+0.5);
	dac_q = (uint16_t)(adc_q/13.6+0.5);
	
	if(i > 512)
	{
		dac_i = dac_i | 0x80;  //最高位符号1
	}

	if(q < 512)
	{
		dac_q = dac_q<<8 | 0x8000;   //最高位符号1,Q高16位
	}
	
	calib_val = dac_i | dac_q;

	fpga_spi_write(0x0098,calib_val);
}

void le_rf_init(void)
{
	//b400lite initialization,fvco=2437M,bbpll en
	wbit(0x0010,15,15,"1");// debug_LDO_DEBUG, ADDA_BBVCO cap-ldo enable
	
	wbit(0x0014,15,15,"1");// reg_LDO_DEBUG, ADDA_BBVCO cap-ldo enable !!
}

// The format of the string is binary
void le_set_rf_tx_power(char* bit_str)
{
	wbit(0x0054,12,7,bit_str);
}

void wbit(uint16_t reg_addr,int end,int start,char* bit_str)
{
    uint16_t reg_val = 0;
    char ch = 0;
	int i = 0;


	if(strlen(bit_str) != (end-start+1))
	{ printf("error 1\n");
		while(1); //error
	}
#ifdef APB_REG
	reg_val = _reg_read16(RF_BASE+reg_addr);
#else
    reg_val = fpga_spi_read(reg_addr);
#endif
   
    for(i=start;i<=end;i++)
    {
		
        int bit_idx = i-start;  //index of bit string
        
        ch = bit_str[(end-start)-bit_idx] - '0';
        if(ch==1)
        {
            setbit(reg_val,i);
        }
        else if(ch==0)
        {
            clrbit(reg_val,i);
        }
    }
	
#ifdef APB_REG
	_reg_write16(RF_BASE+reg_addr,reg_val);
#else
    fpga_spi_write(reg_addr,reg_val);
#endif
}

void w_regbit(uint32_t reg_addr,int end,int start,char* bit_str)
{
		uint16_t reg_val = 0;
		char ch = 0;
		int i = 0;
		
		if(strlen(bit_str) != (end-start+1))
		{
			while(1); //error
		}
		
		reg_val = reg_read16(RF_BASE+reg_addr);
		
		for(i=start;i<=end;i++)
		{
			
			int bit_idx = i-start;	//index of bit string
			
			ch = bit_str[(end-start)-bit_idx] - '0';
			if(ch==1)
			{
				setbit(reg_val,i);
			}
			else if(ch==0)
			{
				clrbit(reg_val,i);
			}
		}
		

		reg_write16(RF_BASE+reg_addr,reg_val);
}
//void xc_rf_ldo_on(void)
//{
//    AHB_CTL;
//    w_regbit(0x0034,15,8,"11111111");       
//    SPI_CTL;
//}
//void xc_rf_ldo_off(void)
//{
//    AHB_CTL;
//    w_regbit(0x0034,15,8,"00000000");
//    SPI_CTL;
//}
void ldo_on_rx(void)
{
	AHB_CTL;
	//ldoandsx en
		w_regbit(0x0034,15,0,"1111111111111111");//reg	sx 26m en and sx trx ldo en
		w_regbit(0x0064,15,9,"1111111");//reg sx trx ldo fc
		//en trx
	//	wbit(0x003C,14,10,"11110");// reg En rx
	//	wbit(0x003C,9,7,"111");// reg En tx
		w_regbit(0x003C,14,7,"11110000");// reg En rx
		
		//en adc
	//	wbit(0x0298,15,15,"1");// reg ISM ADC enable signal, high enable, Default 0
	//	wbit(0x0298,14,14,"1");// Enable for WF/BT ADC clk
		w_regbit(0x0298,15,14,"11");// reg ISM ADC enable signal, high enable, Default 0
	
		//en dac
	//	wbit(0x0260,15,15,"1");// reg Powerdown DAC, 1,enable
	//	wbit(0x0260,14,14,"1");// TX bias enable ,including DAC bias,0:pd 1en
	//	wbit(0x0260,13,13,"1");// Enable for WF/BT DAC clk
		w_regbit(0x0260,15,13,"111");
		w_regbit(0x0260,11,11,"1");// A signal resets DAC digital part,0:(def) reset, 1
	SPI_CTL;
}

void ldo_on_tx(void)
{
	AHB_CTL;
	//ldoandsx en
		w_regbit(0x0034,15,0,"1111111111111111");//reg	sx 26m en and sx trx ldo en
		w_regbit(0x0064,15,9,"1111111");//reg sx trx ldo fc
		//en trx
	//	wbit(0x003C,14,10,"11110");// reg En rx
	//	wbit(0x003C,9,7,"111");// reg En tx
		w_regbit(0x003C,14,7,"00000111");// reg En rx
		
		//en adc
	//	wbit(0x0298,15,15,"1");// reg ISM ADC enable signal, high enable, Default 0
	//	wbit(0x0298,14,14,"1");// Enable for WF/BT ADC clk
		w_regbit(0x0298,15,14,"11");// reg ISM ADC enable signal, high enable, Default 0
	
		//en dac
	//	wbit(0x0260,15,15,"1");// reg Powerdown DAC, 1,enable
	//	wbit(0x0260,14,14,"1");// TX bias enable ,including DAC bias,0:pd 1en
	//	wbit(0x0260,13,13,"1");// Enable for WF/BT DAC clk
		w_regbit(0x0260,15,13,"111");
		w_regbit(0x0260,11,11,"1");// A signal resets DAC digital part,0:(def) reset, 1
		SPI_CTL;
}

void ldo_on(void)
{
	AHB_CTL;
	//ldoandsx en
	w_regbit(0x0034,15,0,"1111111111111111");//reg  sx 26m en and sx trx ldo en
	w_regbit(0x0064,15,9,"1111111");//reg sx trx ldo fc
	//en trx
//	wbit(0x003C,14,10,"11110");// reg En rx
//	wbit(0x003C,9,7,"111");// reg En tx
	w_regbit(0x003C,14,7,"11110111");// reg En rx
	
	//en adc
//	wbit(0x0298,15,15,"1");// reg ISM ADC enable signal, high enable, Default 0
//	wbit(0x0298,14,14,"1");// Enable for WF/BT ADC clk
	w_regbit(0x0298,15,14,"11");// reg ISM ADC enable signal, high enable, Default 0

	//en dac
//	wbit(0x0260,15,15,"1");// reg Powerdown DAC, 1,enable
//	wbit(0x0260,14,14,"1");// TX bias enable ,including DAC bias,0:pd 1en
//	wbit(0x0260,13,13,"1");// Enable for WF/BT DAC clk
	w_regbit(0x0260,15,13,"111");
	w_regbit(0x0260,11,11,"1");// A signal resets DAC digital part,0:(def) reset, 1
	SPI_CTL;
}

void ldo_on_debug(void)
{
	AHB_CTL;
    w_regbit(0x0034,15,8,"11111111");//reg  sx 26m en and sx trx ldo en wbit(0x0014,15,15,"1");// reg_LDO_DEBUG, ADDA_BBVCO cap-ldo enable
    w_regbit(0x0014,15,15,"1");// reg_LDO_DEBUG, ADDA_BBVCO cap-ldo enable
    //w_regbit(0x0298,15,15,"1");// reg ISM ADC enable signal, high enable, Default 0
	SPI_CTL;
}
void ldo_off_debug(void)
{
	AHB_CTL;
    w_regbit(0x0034,15,8,"00000000");//reg  sx 26m en and sx trx ldo en 
    w_regbit(0x0014,15,15,"0");// reg_LDO_DEBUG, ADDA_BBVCO cap-ldo enable
    //w_regbit(0x0298,15,15,"0");// reg ISM ADC enable signal, high enable, Default 0
	SPI_CTL;			
}


void ldo_off(void)
{
	AHB_CTL;

		//ldoandsx off
		w_regbit(0x0034,15,0,"0000000000000000");//reg	sx 26m en and sx trx ldo en
		w_regbit(0x0064,15,9,"0000000");//reg sx trx ldo fc
		//en trx
	//	wbit(0x003C,14,10,"11110");// reg En rx
	//	wbit(0x003C,9,7,"111");// reg En tx
		w_regbit(0x003C,14,7,"00000000");// reg En rx
		
		//en adc
	//	wbit(0x0298,15,15,"1");// reg ISM ADC enable signal, high enable, Default 0
	//	wbit(0x0298,14,14,"1");// Enable for WF/BT ADC clk
		w_regbit(0x0298,15,14,"00");// reg ISM ADC enable signal, high enable, Default 0
	
		//en dac
	//	wbit(0x0260,15,15,"1");// reg Powerdown DAC, 1,enable
	//	wbit(0x0260,14,14,"1");// TX bias enable ,including DAC bias,0:pd 1en
	//	wbit(0x0260,13,13,"1");// Enable for WF/BT DAC clk
		w_regbit(0x0260,15,13,"000");
		w_regbit(0x0260,11,11,"0");// A signal resets DAC digital part,0:(def) reset, 1
	SPI_CTL;			
}

uint16_t rbit(uint16_t reg_addr)
{
    uint16_t reg_val = 0;
#ifdef APB_REG
	reg_val = _reg_read16(RF_BASE+reg_addr);
#else
    reg_val = fpga_spi_read(reg_addr);
#endif
    return reg_val;
}

void ble_rccali(void)
{
    uint16_t val=0;
    
    //wbit(0x0840,10,8,"101");//RG_RCCAL_CTRL(Rccal 输出码值控制) "101"
    wbit(0x0840,10,8,"111");//RG_RCCAL_CTRL(Rccal 输出码值控制) "101"
    
    wbit(0x0840,5,5,"1");//RG_RCCAL_RESETN=1
    wbit(0x0840,3,3,"0");//RG_RCCAL_SEL =0
    wbit(0x0840,2,2,"1");//RG_RCCAL_EN=1
    wbit(0x0840,4,4,"1");//RG_RCCAL_START=1
    
    while(!(rbit(0x0848)&0x8000));//等待AD_RCCAL_FINISH拉高 得出校准值 AD_RCCAL_CTRIM
    val=rbit(0x0848);
    val=(val&0x7FFF)>>10;// 将校准值AD_RCCAL_CTRIM保存
    
    wbit(0x0840,3,3,"1");//RG_RCCAL_SEL =1
    wbit(0x0840,2,2,"0");//RG_RCCAL_EN=0
    wbit(0x0840,4,4,"0");//RG_RCCAL_START=0

    //将保存的校准值转换成字符串
    char temp_buf[5]="";
    temp_buf[4]=((val&0x01) ? '1':'0');
    temp_buf[3]=((val&0x02) ? '1':'0');
    temp_buf[2]=((val&0x04) ? '1':'0');
    temp_buf[1]=((val&0x08) ? '1':'0');
    temp_buf[0]=((val&0x10) ? '1':'0');
    
    wbit(0x0840,15,11,temp_buf);
    
	
	
}


void CPR_CTL(void)
{
	//- bt clk
	*((u_int32 volatile*)0x40000074) = 0x40004; 			//- bt32k_clk
	*((u_int32 volatile*)0x40000070) = 0x4000400;			//- bt_pclk 
					//cpu_clk = 32mhz		
	*((u_int32 volatile*)0x40000040) = 0x110011;			//- cpr_bt_clk_ctl
	*((u_int32 volatile*)0x40000048) = 0x110011; //- cpr_bt_modem_clk_ctl	

    
}

#define HJLADDR(Field)     ((u_intHW volatile *) (Field##_ADDR  ))
#define hjlSetHWEntry32(Field, Source)  ( *HJLADDR(Field) = Source )	

#define HJLmHWreg_Assign_Cache_Register(Register, Value) \
       ( Cache_##Register = Value )

#define HJLmHWreg_Store_Cache_Register(Register) \
       {  \
         hjlSetHWEntry32(Register, Cache_##Register); }
	   
		 
#define HJL_JAL_SER_CFG_REG 0X40026060
#define HJL_JAL_SER_ESER_CTRL_REG_ADDR      0x40026064		 
		 
void _HWhab_Init_RF(void)
{
    volatile u_int32 config_word = 0; 


    
	//config_word = 9; 		   /* There are nine address bits in DBUS data. */ //del by gxf 2014-12-22 15:43:00
	config_word = 16; 		   /* There are nine address bits in DBUS data. */	//del by gxf 2014-12-22 15:43:00
    //config_word |= (25 << 5);  /* 9 address plus 16 data gives pkt len of 25 */
    config_word |= (31 << 5);  /* 9 address plus 16 data gives pkt len of 25 *///del by gxf  2014-12-23 10:10:21
    //config_word |= (1<< 10);  /* clk pol - 1. data clocked out on rising edge.*/
    config_word |= (0<< 10);  /* clk pol - 1. data clocked out on rising edge.*/
    config_word |= (0 << 11);  /* data pol - 0  */
    config_word |= (1 << 12);  /* serial enable - 1 */
    config_word |= (1<< 16);  /* clk low  - 1  Number of ref clk cycles for which SPI clk is Low.*/
    config_word |= (1 << 20);  /* clk high - 1  Number of ref clk cycles for which SPI clk is High.*/
    config_word |= (0 << 23);  /* clk byp  - 0  */
    config_word |= (1 << 24);  /* sel pol - 1   Active Low select Enable.*/
    ////del by gxf 2014-12-22 15:43:00
    //config_word |= (1 << 27);  /* sel pol - 1   DBUS Enable. See special DBUS requirements in Blue RF Radio Spec.*/
    config_word |= (0 << 27);  /* sel pol - 1   DBUS Enable. See special DBUS requirements in Blue RF Radio Spec.*/
    config_word |= (1 << 29);  //add by qiliang ,mxd spi en
	config_word |= (0 << 30);  /* i/f - SPI = 0 , JTAG = 1 */
    //mHWreg_Assign_Register(JAL_SER_CFG_REG, config_word); /* Set up JAL_SER_CFG register.*/
	//hjlSetHWEntry32(JAL_SER_CFG_REG,(config_word));
	*((u_intHW volatile *) (HJL_JAL_SER_CFG_REG)) = config_word;
	
    config_word =  (1 << JAL_SER_ESER_CTRL_REG_JAL_SER_MAP_SEL_BIT_OFFSET);   /* enable the enhanced serial block */
    config_word |= (0 << JAL_SER_ESER_CTRL_REG_JAL_SER_MASK_BIT_OFFSET);  /* mask - 0 */
    config_word |= (1 << JAL_SER_ESER_CTRL_REG_JAL_SER_NOW_BIT_OFFSET);  /* now - 1 */
    config_word |= (0 << JAL_SER_ESER_CTRL_REG_JAL_SER_SEQ_BIT_OFFSET);  /* seq - 0 */
    ///HJLmHWreg_Assign_Cache_Register(JAL_SER_ESER_CTRL_REG, config_word); /* Set up JAL serial time register.*/
	Cache_JAL_SER_ESER_CTRL_REG = config_word;
	
	*((u_intHW volatile *) (HJL_JAL_SER_ESER_CTRL_REG_ADDR)) = config_word;
	///printf("Cache_JAL_SER_ESER_CTRL_REG=%08x\n",Cache_JAL_SER_ESER_CTRL_REG);
	///printf("JAL_SER_ESER_CTRL_REG_ADDR=%08x\n",HJL_JAL_SER_ESER_CTRL_REG_ADDR);
	
	///printf("JAL_BASE_ADDR=%08x",JAL_BASE_ADDR);
}		 
		 
		 
void _HWradio_Go_To_Idle_State(void)
{
	//- reset rf
	/*
	val = *((u_int32 volatile*)0x4002C240);
	val &= ~(1<<9);
	*((u_int32 volatile*)0x4002C240) = val;
    */
	*((u_int32 volatile*)0x4002c240) = 0x3A7;
	
	#if	(__DEBUG_XINC_FPGA == 1)
	{
		*((u_int32 volatile*)0x4002c244) = (u_int32)(0x23D50000);//0.56
		*((u_int32 volatile*)0x4002c244) |= 0x08;	   // rx down sample enable 
		//*((u_int32 volatile*)0x4002c244) |= 0x04;	   // tx up sample enable 
		//*((u_int32 volatile*)0x4002c244) |= 0x10;
		*((u_int32 volatile*)0x4002c244) |= 0x40;
		*((u_int32 volatile*)0x4002c244) |= 0x100;	//- DAC unsigned.
	//	*((u_int32 volatile*)0x4002c244) |= 0x200;
		
		*((u_int32 volatile*)0x4002c274) = (u_int32)(0x000042); //down sample 1/2  +  iq clk generate by RF 
		*((u_int32 volatile*)0x4002c264) = (u_int32)(0x730255);  //threshold 2=>4   7=>1
	
		// *((u_int32 volatile*)0x4002c288) = 0x0017;  //0x0010
	    // *((u_int32 volatile*)0x4002c28C) = 0x0011;
	    // *((u_int32 volatile*)0x4002c290) = 0x0011;	
		
		*((u_int32 volatile*)0x4002c288) = 0x0000;  //0x0010
	    *((u_int32 volatile*)0x4002c28C) = 0x0000;
	    *((u_int32 volatile*)0x4002c290) = 0x0000;		
	}
	#else
    	*((u_int32 volatile*)0x4002c244) = (u_int32)(0x20410200);//0.52  	

		*((u_int32 volatile*)0x4002c274) = (u_int32)(0x42);
		*((u_int32 volatile*)0x4002c264) = (u_int32)(0x730255);
	#endif
	//*((u_int32 volatile*)0x4002c264) = (u_int32)(0x1037f43);
	#if	(__DEBUG_XINC_FPGA == 1)
	*((u_int32 volatile*)0x4002c268) = (u_int32)(0x820ff04);
	#else
	*((u_int32 volatile*)0x4002c268) = (u_int32)(0x820ff04);
	#endif
	*((u_int32 volatile*)0x4002c26c) = (u_int32)(0x820ff04);
	#if	(__DEBUG_XINC_FPGA == 1)
	*((u_int32 volatile*)0x4002c258) = (u_int32)(0x740);
	#else
	*((u_int32 volatile*)0x4002c258) = (u_int32)(0x705);
	#endif
	*((u_int32 volatile*)0x4002c25c) = (u_int32)(0x50);
	//*((u_int32 volatile*)0x4002c294) = (u_int32)(0x20000000);	

   //       *((u_int32 volatile*)0x4002c294) = (u_int32)(0x9801c18);	// hard pin controld -70    lna       filter
   #if	(__DEBUG_XINC_FPGA == 1)
	*((u_int32 volatile*)0x4002c294) = (u_int32)(0x20001c0b);	//TX_BB_GAIN DEBUG !!!!!!!!
	//*((u_int32 volatile*)0x40002430) = (u_int32)(0x3f3f020);	//ctune  DEBUG !!!!!!!!!
	///_Ctune_Set();
	#else
	*((u_int32 volatile*)0x4002c294) = (u_int32)(0x9801c33);	//softgain
	#endif
	//*((u_int32 volatile*)0x4002c294) = (u_int32)(0x9800fb1);	//hard pin controld  -10   
	//*((u_int32 volatile*)0x4002c294) = (u_int32)(0x9810fb1);	//-10   OK  160705
       //*((u_int32 volatile*)0x4002c294) = (u_int32)(0x9810fb7);	//-30   dbg  160713
 	//*((u_int32 volatile*)0x4002c294) = (u_int32)(0xD511c08);	//-90  OK  160705   1.4 times Modem Tx
   	#if	(__DEBUG_XINC_FPGA == 1)
	*((u_int32 volatile*)0x4002c270) = (u_int32)(0x30000000);	//0403 18:11\
	//*((u_int32 volatile*)0x4002c270) |=  (1<<25);
	*((u_int32 volatile*)0x4002c278) = (u_int32)(0xa8c784);	//rxen ahead
	#else
	*((u_int32 volatile*)0x4002c270) = (u_int32)(0x34000000);	//0403 18:11
	*((u_int32 volatile*)0x4002c278) = (u_int32)(0xa8c582);	//rxen ahead
	#endif
	
	


	*((u_int32 volatile*)0x4002c298) = (u_int32)(0x1c351c35);	
	*((u_int32 volatile*)0x4002c29c) = (u_int32)(0x1c021c00);
	*((u_int32 volatile*)0x4002c2a0) = (u_int32)(0x1c061c04);
	*((u_int32 volatile*)0x4002c2a4) = (u_int32)(0x1c0a1c08);
	*((u_int32 volatile*)0x4002c2a8) = (u_int32)(0x1c0a1c0a);
	*((u_int32 volatile*)0x4002c2ac) = (u_int32)(0x1c0a1c0a);
	*((u_int32 volatile*)0x4002c2b0) = (u_int32)(0x1c0a1c0a);
	*((u_int32 volatile*)0x4002c2b4) = (u_int32)(0x1c0a1c0a);
	*((u_int32 volatile*)0x4002c2b8) = (u_int32)(0x1c0a1c0a);
	*((u_int32 volatile*)0x4002c2bc) = (u_int32)(0x1c0a1c0a);
	*((u_int32 volatile*)0x4002c2c0) = (u_int32)(0x1c0a1c0a);
	*((u_int32 volatile*)0x4002c2c4) = (u_int32)(0x1c0a1c0a);
	*((u_int32 volatile*)0x4002c2c8) = (u_int32)(0x1c0a1c0a);
	*((u_int32 volatile*)0x4002c2cc) = (u_int32)(0x1c0a1c0a);	
	*((u_int32 volatile*)0x4002c2d0) = (u_int32)(0x1c0a1c0a);
	*((u_int32 volatile*)0x4002c2d4) = (u_int32)(0x1c0a1c0a);

	*((u_int32 volatile*)0x4002c2d8) = (u_int32)(0x08040201);	
	*((u_int32 volatile*)0x4002c2dc) = (u_int32)(0x80402010);
	*((u_int32 volatile*)0x4002c2e0) = (u_int32)(0xffffffff);
	*((u_int32 volatile*)0x4002c2e4) = (u_int32)(0xffffffff);
	*((u_int32 volatile*)0x4002c2e8) = (u_int32)(0xffffffff);
	*((u_int32 volatile*)0x4002c2ec) = (u_int32)(0xffffffff);
	*((u_int32 volatile*)0x4002c2f0) = (u_int32)(0xffffffff);
	*((u_int32 volatile*)0x4002c2f4) = (u_int32)(0xffffffff);	


    
	*((u_int32 volatile*)0x40000130) |= 0x01;	
	*((u_int32 volatile*)0x40002450) |= 0x01;	//cpr_ao_corerfldo_en  open rf digital
//	*((u_int32 volatile*)0x4002F840) |= (0x01<<6);	//RG_RCCAL_SELSPI
	le_rf_init();
    
}


#define HAB_GIO_LOW_CTRL_3_AND_2_REG_ADDR         (HAB_BASE_ADDR + 0x30)
#define HAB_GIO_HIGH_CTRL_3_AND_2_REG_ADDR        (HAB_BASE_ADDR + 0x18)
#define HAB_GIO_HIGH_CTRL_5_AND_4_REG_ADDR        (HAB_BASE_ADDR + 0x1c)
#define HAB_GIO_LOW_CTRL_5_AND_4_REG_ADDR         (HAB_BASE_ADDR + 0x34)


#define HW_RADIO_GIO_HIGH_TX_EN						HAB_GIO_HIGH_CTRL_5_AND_4_REG//HAB_GIO_HIGH_CTRL_7_AND_6_REG
#define HW_RADIO_GIO_LOW_TX_EN						HAB_GIO_LOW_CTRL_5_AND_4_REG//HAB_GIO_LOW_CTRL_7_AND_6_REG
#define HW_RADIO_GIO_OVERRIDE_MASK_TX_EN			0x80000000

#define HW_RADIO_GIO_HIGH_RX_EN						HAB_GIO_HIGH_CTRL_3_AND_2_REG//HAB_GIO_HIGH_CTRL_B_AND_A_REG
#define HW_RADIO_GIO_LOW_RX_EN						HAB_GIO_LOW_CTRL_3_AND_2_REG//HAB_GIO_LOW_CTRL_B_AND_A_REG
#define HW_RADIO_GIO_OVERRIDE_MASK_RX_EN			0x00008000



#define HWradio_SetOverrideLow(GIO_NAME)	\
				mHWreg_Logical_OR_With_Register(HW_RADIO_GIO_LOW_##GIO_NAME, \
					HW_RADIO_GIO_OVERRIDE_MASK_##GIO_NAME); \
				mHWreg_Logical_AND_With_Register(HW_RADIO_GIO_HIGH_##GIO_NAME, \
					~(HW_RADIO_GIO_OVERRIDE_MASK_##GIO_NAME))



static void _HWradio_SetGios_Standby(void)
{
		/* cancell all combines */
//		_HWradio_SetGios_ResetCombines();

		/* Ensure BPKTCTL is low prior to entering this mode. */
//		_HWradio_SetGios_BpktCtlLow();

		HWradio_SetOverrideLow(TX_EN);
		HWradio_SetOverrideLow(RX_EN);
}


#define HJL_HWhab_PHY_CFG 0x37016290
#define HJL_HAB_PHY_CFG_ADDR  0x40028028


void HWradio_Initialise(void)
{
    //_HWhab_Config_PHY();
	*((u_intHW volatile *)HJL_HAB_PHY_CFG_ADDR) = HJL_HWhab_PHY_CFG;

    _HWhab_Init_RF();						/* Set default register settings. */
    _HWradio_Go_To_Idle_State();			/* Power Up radio and then Radio needs to start in IDLE state.*/    
    _HWradio_SetGios_Standby();

}
