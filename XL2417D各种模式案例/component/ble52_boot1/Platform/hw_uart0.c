/* ---------------------------------------------------------------------------------------------------
@@ File  : hw_uart0.c
@@ ---------------------------------------------------------------------------------------------------
@@ useage: uart boot process.
----------------------------------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------------------------------
	INCLUDE HEADE FILES
----------------------------------------------------------------------------------------------------*/

#include    "Platform.h"

/* ---------------------------------------------------------------------------------------------------
- 函数名称: Init_uart0
- 函数功能: 初始化串口
----------------------------------------------------------------------------------------------------*/
static	void	Init_uart0(void)
{
	uint32_t	val;

	__read_hw_reg32(CPR_GPIO_FUN_SEL4 , val);
	val &= 0xFFFF;
	val |= ((1<<16) | (2<<24));									//- GPIO18: TX; GPIO19: RX
	__write_hw_reg32(CPR_GPIO_FUN_SEL4 , val);


	__read_hw_reg32(CPR_LP_CTL , val);
	val &= ~(1<<1);
	__write_hw_reg32(CPR_LP_CTL , val);							//关闭UART0时钟保护功能

	__write_hw_reg32(CPR_CTLAPBCLKEN_GRCTL , 0x100010); 		//打开uart0 pclk

	__write_hw_reg32(CPR_UART0_CLK_GRCTL, 0x110018);
	__write_hw_reg32(CPR_UART0_CLK_CTL, 0x480271);

    __write_hw_reg32(UART0_TCR , 0x80);                 		//使能DLAB位
    __write_hw_reg32(UART0_DLL , 0x01);
    __write_hw_reg32(UART0_DLH , 0x00);                 		//波特率115200bps

    __write_hw_reg32(UART0_TCR , 0x03);                 		//清零DLAB位,8个BIT位
    __write_hw_reg32(UART0_FCR , 0x37);                		 	//有一个字符报中断,并使能FIFO中断
    __write_hw_reg32(UART0_IER , 0x01);                 		//打开接收中断

	__write_hw_reg32(UART0_THR , 'r');
    __write_hw_reg32(UART0_THR , '<');
	 
	

    NVIC_EnableIRQ(UART0_IRQn);
}

/* ---------------------------------------------------------------------------------------------------
- 函数名称: Off_Uart0
- 函数功能: 关闭串口中断
----------------------------------------------------------------------------------------------------*/
static	void	Off_uart0(void)
{
	__write_hw_reg32(UART0_THR , '>');					//下载完成指示

    __write_hw_reg32(UART0_IER , 0x00);                 //关闭UART0中断
    NVIC_DisableIRQ(UART0_IRQn);
}

/* ---------------------------------------------------------------------------------------------------
- 函数名称: Boot_init_uart
- 函数功能: 外部功能接口
----------------------------------------------------------------------------------------------------*/
extern	void	Boot_init_uart(void)
{
	Init_uart0();
}
/* ---------------------------------------------------------------------------------------------------
- 函数名称: Boot_Jmp_uart
- 函数功能: 外部功能接口
----------------------------------------------------------------------------------------------------*/
extern	void	Boot_Jmp_uart(void)
{
	Off_uart0();
	//MONITOR(monitor_flow, monitor_flow_jmp);
}

/* ---------------------------------------------------------------------------------------------------
- 函数名称: UART0_Handler
- 函数功能: 串口下载中断处理
----------------------------------------------------------------------------------------------------*/
extern	void	UART0_Handler(void)
{
	uint32_t	iWK = 0 ;
	uint8_t		tWK = 0 ;

	__read_hw_reg32(UART0_IIR , iWK);

	if(0x04 != (iWK&0x0F))								//非有效数据中断直接退出
	{
		//MONITOR(monitor_err, monitor_error_PktHead | iWK);
		__read_hw_reg32(UART0_TSR , iWK);
		//MONITOR(monitor_err, monitor_error_status | iWK);
		return;
	}

	do	{
		__read_hw_reg32(UART0_RBR , tWK);

		switch(boot_Info.load_proc)
		{
		case	load_proc_start:

			if(BOOT_HEAD_FLAG != tWK)
			{
				//MONITOR(monitor_err, monitor_error_PktHead);
				break;
			}
			//MONITOR(monitor_flow, monitor_flow_head);

			boot_Info.load_proc = load_proc_length;
			boot_Info.fw_data_offset = 0;
			boot_Info.fw_data_length = 0;
			boot_Info.load_finish = 0;

			break;

		case	load_proc_length:

			boot_Info.fw_data_length <<= 8;
			boot_Info.fw_data_length |= tWK;

			//MONITOR(monitor_flow, monitor_flow_length);

			boot_Info.fw_data_offset++;
			if(BOOT_DATA_LENGTH == boot_Info.fw_data_offset)
			{

				boot_Info.load_proc = load_proc_reserverd;
				boot_Info.fw_data_offset = 0;
				//MONITOR(monitor_flow, monitor_flow_reserverd);
			}
			break;

		case	load_proc_reserverd:

			boot_Info.fw_data_offset++;
			if(boot_Info.fw_data_offset <= 4)
			{
				boot_Info.load_addr	<<= 8;
				boot_Info.load_addr |= tWK;
				if((boot_Info.fw_data_offset==4)&&(boot_Info.load_addr != 0))
					g_FIRMWARE_CODE_ADDR = boot_Info.load_addr;
			}

			if((PACKET_FULL_LEN - PACKET_INFO_LEN) == boot_Info.fw_data_offset)
			{
				boot_Info.load_proc = load_proc_data;
				boot_Info.fw_data_offset = 0;
				//MONITOR(monitor_flow, monitor_flow_data);
			}
			break;

		case	load_proc_data:

			__Write_fw_data(boot_Info.fw_data_offset, tWK);

			boot_Info.fw_data_offset++;
			if(boot_Info.fw_data_offset >= boot_Info.fw_data_length)
			{
				boot_Info.load_finish = 1;
				//MONITOR(monitor_flow, monitor_flow_finish);
			}

			break;

		default:

			//MONITOR(monitor_err, monitor_error_default);
			break;
		}

		__read_hw_reg32(UART0_TSR , iWK);

	}while(iWK & 0x01);

}

#include <stdio.h>
int  	sendchar(int c)				
{
  //  return (1);
		unsigned	int	status;
#if	(__DEBUG_OUT_PORT == 1)	
		for(; ;)
		{
			status = (*((volatile unsigned  *)( 0x40011000 + 0x14 )));
			status &= 0x20;
			if(status == 0x20) break;
		}
		(*((volatile unsigned  *)( 0x40011000 + 0x00 ))) = c;
		return (1);	
#else
		for(; ;)
		{
			status = (*((volatile unsigned  *)( 0x40010000 + 0x14 )));
			status &= 0x20;
			if(status == 0x20) break;
		}
		(*((volatile unsigned  *)( 0x40010000 + 0x00 ))) = c;
		return (1);	
#endif	
}

struct __FILE { int handle; /* Add whatever you need here */ };
FILE __stdout;


int fputc(int ch, FILE *f) {
  return (sendchar(ch));
}


int ferror(FILE *f) {
  /* Your implementation of ferror */
  return EOF;
}


void _ttywrch(int ch) {
  sendchar(ch);
}

void _sys_exit(int return_code) {
label:  goto label;  /* endless loop */
}

/* ---------------------------------------------------------------------------------------------------
- 结束
----------------------------------------------------------------------------------------------------*/
