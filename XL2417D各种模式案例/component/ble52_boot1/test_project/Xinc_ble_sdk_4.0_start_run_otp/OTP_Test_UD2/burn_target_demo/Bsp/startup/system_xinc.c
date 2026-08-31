/**
 * Initialize the system
 *
 * @param  none
 * @return none
 *
 * @brief  Setup the microcontroller system
 *
 */
 
extern	void 	retarget_init(void);
 
void SystemInit (void)
{
	//
	// SystemInit
	//
	retarget_init();
	*((volatile unsigned *)(0x40002400 + 0x20))  =0x2c;
}

