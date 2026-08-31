/* ---------------------------------------------------------------------------------------------------
@@ File  : hw_spi.c
@@ ---------------------------------------------------------------------------------------------------
@@ useage: spi flash boot process.
----------------------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------------------
	INCLUDE HEADE FILES
----------------------------------------------------------------------------------------------------*/
#include    "Platform.h"
static  void    Wait_Delay_6ms(void);

/*----------------------------------------------------------------------------------------------------
    GLOBE   VARIABLE    DEFINE
-----------------------------------------------------------------------------------------------------*/
t_boot_data_Info	boot_data;

/*----------------------------------------------------------------------------------------------------
    SPI 	COMMAND
-----------------------------------------------------------------------------------------------------*/
#define		CMD_READ_DATA		0x03
#define		CMD_READ_STATUS		0x05
#define		CMD_RELEASE_PWRDWN	0xAB

#define		FLAG_POWERDWN		0x5A
/* ---------------------------------------------------------------------------------------------------
- 函数名称: Init_spi_master
- 函数功能: 初始化
----------------------------------------------------------------------------------------------------*/
static	void	Init_spi_master(void)
{
	__write_hw_reg32(CPR_SPI0_MCLK_CTL, 0x110011);			//- spi0_mclk = 8Mhz(When TXCO=32Mhz).
	__write_hw_reg32(CPR_CTLAPBCLKEN_GRCTL , 0x1000100); 	//- 打开spi0 pclk.
	__write_hw_reg32(CPR_SSI_CTRL  , 0x01);

    __write_hw_reg32(SSI_EN , 0x00);

    __write_hw_reg32(SSI_IE , 0x00);
    __write_hw_reg32(SSI_CTRL0 , 0x0F);

    __write_hw_reg32(SSI_SE, 0x01);
    __write_hw_reg32(SSI_BAUD , 0x02);						//- spi0_mclk 二分频.

     __write_hw_reg32(SSI_EN , 0x01);
}

/* ---------------------------------------------------------------------------------------------------
- 函数名称: spi_flash_Read_Page
- 函数功能: 从SPI FLASH中读取一页数据到指定地址
----------------------------------------------------------------------------------------------------*/
#if 0
static	void	spi_flash_Read_Page(uint32_t	PageAddR, uint8_t *buff)
{
	static	uint16_t	__attribute__((aligned(4)))	txbuff[(PACKET_FULL_LEN+4)/2];
	uint32_t	addr = PageAddR;
	uint32_t  	iWK = 0;
	uint8_t		aWK = 0;

	aWK = (uint8_t)(addr>>16);
	txbuff[0] = ((CMD_READ_DATA<<8) | aWK);
	txbuff[1] = (uint16_t)(addr & 0xFFFF);

    __write_hw_reg32(SSI_EN , 0x00);
    __write_hw_reg32(SSI_DMAC , 0x03);
    __write_hw_reg32(SSI_DMATDL, 0x4);          //-
    __write_hw_reg32(SSI_DMARDL, 0x4);          //- 1/2FIFO
    __write_hw_reg32(SSI_EN , 0x01);

	//- RX Channel
	__write_hw_reg32(DMAS_CHx_SAR(10) , 0x40013060);
    __write_hw_reg32(DMAS_CHx_DAR(10) , (uint32_t)buff);
    __write_hw_reg32(DMAS_CHx_CTL1(10) ,((2 << 8)|  1));
    __write_hw_reg32(DMAS_CHx_CTL0(10) ,(PACKET_FULL_LEN+4));
    __write_hw_reg32(DMAS_EN , 10);

	//- TX Channel
	__write_hw_reg32(DMAS_CHx_SAR(2) , (uint32_t)txbuff);
    __write_hw_reg32(DMAS_CHx_DAR(2) , 0x40013060);
    __write_hw_reg32(DMAS_CHx_CTL1(2) ,((2 << 8)|  1));
    __write_hw_reg32(DMAS_CHx_CTL0(2) ,(PACKET_FULL_LEN+4));
    __write_hw_reg32(DMAS_EN , 2);

    do	{
    	__read_hw_reg32(DMAS_INT_RAW , iWK);
    }while((iWK&0x404) != 0x404);

    __write_hw_reg32(DMAS_INT_RAW, 0x404);
    __write_hw_reg32(DMAS_CLR , 10);
    __write_hw_reg32(DMAS_CLR , 2);
}
#else

#include <string.h>
static	void	spi_flash_Read_Page(uint32_t	PageAddR, uint8_t *buff)
{
	static	uint16_t	__attribute__((aligned(4)))	txbuff[(PACKET_FULL_LEN+4)/2];
	static	uint16_t	__attribute__((aligned(4)))	rxbuff[18];
	uint32_t	addr = PageAddR;
    
    uint32_t  	sts = 0;
    uint16_t tx_index = 0;
    uint16_t rx_index = 0;
	
	
	uint16_t data_rx_index = 4;
	
  
    __write_hw_reg32(SSI_EN , 0x00);
    __write_hw_reg32(SSI_DMAC , 0x00);
    __write_hw_reg32(SSI_CTRL0 , 0x0F); /*16BIT spi data*/
    __write_hw_reg32(SSI_EN , 0x01);
    
	for(int i = 0;i < 8;)
	{
		tx_index = 0;
		rx_index = 0;
		txbuff[0] = (CMD_READ_DATA<<8) | (addr>>16);
		txbuff[1] = (uint16_t)(addr & 0xFFFF);
			
		while((rx_index < 18))
		{
		 __read_hw_reg32(SSI_STS , sts); 
			if(tx_index < 18)
			{	
				while((sts & (0x01 << 1) )&& (tx_index < 18)) // tx fifo not full
				{
					__write_hw_reg32(SSI_DATA , txbuff[tx_index]);
					tx_index++;
					__read_hw_reg32(SSI_STS , sts);
					
				}				
			}
			__read_hw_reg32(SSI_STS , sts);
			while(sts & (0x01 << 3)) // rx fifo not empty
			{			
			__read_hw_reg32(SSI_DATA , rxbuff[rx_index]);	
			__read_hw_reg32(SSI_STS , sts);
			rx_index+=1;						
			}
		
		}
		memcpy(&buff[data_rx_index],&rxbuff[2],32);	
		data_rx_index+=32;
		addr+=32;
		i++;
	}
	
     __write_hw_reg32(SSI_EN , 0x00);
	    
}

#endif

/* ---------------------------------------------------------------------------------------------------
- 函数名称: spi_flash_wait_till_ready
- 函数功能: 检查spi flash处于ready状态
----------------------------------------------------------------------------------------------------*/
static	uint8_t		spi_flash_wait_till_ready (void)
{
	uint16_t	cmd = (CMD_READ_STATUS<<8);
	uint32_t	iWK = 0;
	uint16_t	dWK = 0;

    __write_hw_reg32(SSI_EN , 0x00);
    __write_hw_reg32(SSI_DMAC , 0x00);			/* turn off dma*/
    __write_hw_reg32(SSI_DMATDL, 0x0);      	//-
    __write_hw_reg32(SSI_DMARDL, 0x0);      	//-
    __write_hw_reg32(SSI_EN , 0x01);


    __write_hw_reg32(SSI_DATA , cmd);

    do	{
    	__read_hw_reg32(SSI_RIS, iWK);
    }while((iWK & 0x11) != 0x11);

    __read_hw_reg32(SSI_DATA , dWK);
    __read_hw_reg32(SSI_IC, iWK);				/* clear interrupt.*/

    return	(uint8_t)(dWK&0x01);
}

/* ---------------------------------------------------------------------------------------------------
- 函数名称: spi_flash_boot
- 函数功能: 从SPI FLASH中boot出所有数据.
----------------------------------------------------------------------------------------------------*/
static	void	spi_flash_boot(void)
{
	uint32_t	i;
	uint8_t 	*flash_buff = 0;
	uint32_t	flash_page_addr = 0;

	while(1)
	{
		switch(boot_Info.load_proc)
		{
		case	load_proc_start:
			flash_buff = (uint8_t *)&packet_Info;
			flash_page_addr = 0;
			break;
		case	load_proc_data:
			flash_buff = (uint8_t *)&boot_data;
			flash_page_addr = boot_Info.fw_data_offset+PACKET_FULL_LEN;
			break;
		default:
			//MONITOR(monitor_err, monitor_error_default);
			break;
		}

		while(spi_flash_wait_till_ready());
		spi_flash_Read_Page(flash_page_addr, flash_buff);

		switch(boot_Info.load_proc)
		{
		case	load_proc_start:
			if(packet_Info.packet_head != BOOT_HEAD_FLAG)
			{
				//MONITOR(monitor_err, monitor_error_PktHead);

				break;
			}
			boot_Info.fw_data_length = ((packet_Info.packet_length[0]<<16) |
									   (packet_Info.packet_length[1]<<8) |
									   (packet_Info.packet_length[2]));
			if(boot_Info.fw_data_length == 0)
			{
				//MONITOR(monitor_err, monitor_error_PktLength);
				return;
			}
			if( boot_Info.fw_data_length%PACKET_FULL_LEN != 0)
			{
				//MONITOR(monitor_err, monitor_error_PktLength);
			}

			if((packet_Info.packet_spi_parameter[0] != 0) ||
			   (packet_Info.packet_spi_parameter[1] != 0) ||
			   (packet_Info.packet_spi_parameter[2] != 0) ||
			   (packet_Info.packet_spi_parameter[3] != 0) )
			{ /*Update load_addr Parameter*/
				boot_Info.load_addr = ( (uint32_t)packet_Info.packet_spi_parameter[3] |
										(((uint32_t)packet_Info.packet_spi_parameter[2])<<8) |
										(((uint32_t)packet_Info.packet_spi_parameter[1])<<16) |
										(((uint32_t)packet_Info.packet_spi_parameter[0])<<24));
				g_FIRMWARE_CODE_ADDR = boot_Info.load_addr;
			}
			boot_Info.load_proc = load_proc_data;
			//MONITOR(monitor_flow, monitor_flow_data);
			break;

		case	load_proc_data:
			for(i=0; i<PACKET_FULL_LEN; i++)
			{
				__Write_fw_data(boot_Info.fw_data_offset, boot_data.fw_data[i]);
				boot_Info.fw_data_offset++;
			}
			if(boot_Info.fw_data_offset >= boot_Info.fw_data_length)
			{
				boot_Info.load_finish = 1;
			}
			break;

		default:
			//MONITOR(monitor_err, monitor_error_default);
			break;
		}

		if(1 == boot_Info.load_finish) break;
	}
}
/* ---------------------------------------------------------------------------------------------------
- 函数名称: Wait_Delay_6ms
- 函数功能: 等待6ms(若CPU核时钟是8Mhz，则将延时12ms)
----------------------------------------------------------------------------------------------------*/
static  void    Wait_Delay_6ms(void)
{
	int32_t    timeout = WAIT_DELAY_6MS;
	uint32_t   now = 0, old = 0, cnt = 0;

    SysTick->LOAD  = WAIT_DELAY_6MS;      /* set reload register */
    SysTick->VAL   = 0;                     /* Load the SysTick Counter Value */
    SysTick->CTRL  = 0x05;                  /* Enable SysTick(Processor clock)*/

    while(timeout > 0)
    {
        now = SysTick->VAL;
        if(now < old) cnt = old - now;
        else cnt = WAIT_DELAY_6MS - now + old;
        old = now;

        timeout -= cnt;
    }

    SysTick->CTRL = 0x00;
}


/* ---------------------------------------------------------------------------------------------------
- 函数名称: spi_flash_Release_powerdown
- 函数功能: SPI_FLASH退出Power-Down
----------------------------------------------------------------------------------------------------*/
extern	void	spi_flash_Release_powerdown(void)
{
	uint32_t	aWk, bWk, cWk;

    __read_hw_reg32(SSI_DMAC , aWk);
    __read_hw_reg32(SSI_CTRL0 , bWk);

    __write_hw_reg32(SSI_EN , 0x00);
    __write_hw_reg32(SSI_DMAC , 0x00);
    __write_hw_reg32(SSI_CTRL0 , 0x07);				/* 8bit SPI data */
    __write_hw_reg32(SSI_EN , 0x01);


    __write_hw_reg32(SSI_DATA, CMD_RELEASE_PWRDWN);
    /*do	{
    	__read_hw_reg32(SSI_RIS, cWk);
    }while((cWk&0x01) != 0x01);*/
    do	{
        	__read_hw_reg32(SSI_STS, cWk);
    }while((cWk&0x04) != 0x04);

    for(cWk=0x10; cWk>0; cWk--);

    __write_hw_reg32(SSI_EN , 0x00);
    __write_hw_reg32(SSI_DMAC , aWk);
    __write_hw_reg32(SSI_CTRL0 , bWk);
    __write_hw_reg32(SSI_EN , 0x01);
}

/* ---------------------------------------------------------------------------------------------------
- 函数名称: Boot_init_run
- 函数功能: 外部功能接口
----------------------------------------------------------------------------------------------------*/
#include <string.h>
extern	void	Boot_init_run(void)
{
	/*uint32_t	cVal;*/ 
	uint32_t	volatile	i;

	Init_spi_master();

	Wait_Delay_6ms();					//- Wait 6ms @16MHZ.
	
	
	/*__read_hw_reg32(CPR_A0_REG0 , cVal);
	cVal &= 0xFF;*/

	/*if(FLAG_POWERDWN == cVal ) {*/

	spi_flash_Release_powerdown();
	
	while(spi_flash_wait_till_ready());
	for(i=60; i>0; i--);				//- (i=54) Wait 5 us.
	/*}*/
  
	spi_flash_boot();

}
/* ---------------------------------------------------------------------------------------------------
- 函数名称: Boot_Jmp_run
- 函数功能: 外部功能接口
----------------------------------------------------------------------------------------------------*/
extern	void	Boot_Jmp_run(void)
{

	;//MONITOR(monitor_flow, monitor_flow_jmp);
}


/* ---------------------------------------------------------------------------------------------------
- 结束
----------------------------------------------------------------------------------------------------*/

