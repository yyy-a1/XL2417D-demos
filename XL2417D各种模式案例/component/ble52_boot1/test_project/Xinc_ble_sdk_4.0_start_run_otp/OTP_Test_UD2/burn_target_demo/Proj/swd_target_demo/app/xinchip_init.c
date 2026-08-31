#include    "platform.h"

extern  void   xc_spi0_flash(void);
extern  void   xc_uart1_init(void);
extern  void   xc_uart0_init(void);
extern  void   xc_timer(void);
extern  void   xc_gpadc(void);
extern  void   gpadc_config_channel(uint16_t channel);

void xc_init(void)
{	

		#if (XC_TIMER==1)
		xc_timer();
		#endif
		
		#if (XC_GPIO==1)
		xc_gpio();
		#endif
		
		#if (XC_GPADC==1)	
		xc_gpadc();
		#endif    
        while(1);	
}