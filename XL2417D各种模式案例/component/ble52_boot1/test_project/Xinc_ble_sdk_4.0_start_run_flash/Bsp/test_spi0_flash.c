#include    "platform.h"


void sm_peripheral_setup (void){

}
void _HWradio_Go_To_Idle_State_Patch (void){

}




#define DWC_SSI_BASE                0x51000000
	
#define DS_CTRLR0                ((volatile unsigned *)(DWC_SSI_BASE + 0x00))
#define DS_CTRLR1                ((volatile unsigned *)(DWC_SSI_BASE + 0x04))
#define DS_SSIENR                ((volatile unsigned *)(DWC_SSI_BASE + 0x08))
#define DS_MWCR                  ((volatile unsigned *)(DWC_SSI_BASE + 0x0c))
#define DS_SER                   ((volatile unsigned *)(DWC_SSI_BASE + 0x10))
#define DS_BAUDR                 ((volatile unsigned *)(DWC_SSI_BASE + 0x14))
#define DS_TXFTLR                ((volatile unsigned *)(DWC_SSI_BASE + 0x18))	
#define DS_RXFTLR                ((volatile unsigned *)(DWC_SSI_BASE + 0x1c))	
#define DS_TXFLR                 ((volatile unsigned *)(DWC_SSI_BASE + 0x20))
#define DS_RXFLR                 ((volatile unsigned *)(DWC_SSI_BASE + 0x24))
#define DS_SR                    ((volatile unsigned *)(DWC_SSI_BASE + 0x28))	
#define DS_IMR                   ((volatile unsigned *)(DWC_SSI_BASE + 0x2c))
#define DS_ISR                   ((volatile unsigned *)(DWC_SSI_BASE + 0x30))	
#define DS_RISR                  ((volatile unsigned *)(DWC_SSI_BASE + 0x34))	
#define DS_TXOICR                ((volatile unsigned *)(DWC_SSI_BASE + 0x38))	
#define DS_RXOICR                ((volatile unsigned *)(DWC_SSI_BASE + 0x3c))	
#define DS_RXUICR                ((volatile unsigned *)(DWC_SSI_BASE + 0x40))	
#define DS_MSTICR                ((volatile unsigned *)(DWC_SSI_BASE + 0x44))	
#define DS_ICR                   ((volatile unsigned *)(DWC_SSI_BASE + 0x48))	
#define DS_DMACR                 ((volatile unsigned *)(DWC_SSI_BASE + 0x4c))
#define DS_DMATDLR               ((volatile unsigned *)(DWC_SSI_BASE + 0x50))
#define DS_DMARDLR               ((volatile unsigned *)(DWC_SSI_BASE + 0x54))
#define DS_IDR                   ((volatile unsigned *)(DWC_SSI_BASE + 0x58))
#define DS_SSIC_VERSION_ID       ((volatile unsigned *)(DWC_SSI_BASE + 0x5c))
#define DS_DR0                   ((volatile unsigned *)(DWC_SSI_BASE + 0x60))
#define DS_RX_SAMPLE_DELAY       ((volatile unsigned *)(DWC_SSI_BASE + 0xf0))
#define DS_SPI_CTRLR0            ((volatile unsigned *)(DWC_SSI_BASE + 0xf4))
#define DS_DDR_DRIVE_EDGE        ((volatile unsigned *)(DWC_SSI_BASE + 0xf8))
#define DS_XIP_MODE_BITS         ((volatile unsigned *)(DWC_SSI_BASE + 0xfc))
	
#define FMC_CTL                  ((volatile unsigned *)(0x40000000 + 0x270))

uint8_t		__attribute__((aligned(4)))	Wbuff[FLASH_PAGE_SIZE+4];
uint8_t		__attribute__((aligned(4)))	Rbuff[FLASH_PAGE_SIZE+4];


void DS_gpio_init(void)
{
	gpio_mux_ctl_u(35,3);//muxctl[71:70]
	gpio_mux_ctl_u(36,3);
	gpio_mux_ctl_u(37,3);
	gpio_mux_ctl_u(38,3);
}	

void Init_ds_spi_master()
{   
	  __write_hw_reg32(FMC_CTL , 0xC03);
	  
}	

int main(void) 
{
		uint32_t    val;
		uint16_t    i;
   
	  printf("\nstart run flash reboot\n"); 
	
	  while(1){
		  for(int i=0;i<0x455000;i++);
	      printf("\nMy program comes from flash.\n"); 
	  }
			
}






