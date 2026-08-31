


void _Ctune_Set(void)
{
	*((unsigned int volatile*)0x40002430) = (unsigned int)(0x3f3f820);	//ctune  DEBUG !!!!!!!!!
}

void Improving_ADC_accuracy(void)
{
	*((volatile unsigned *)(0x40002400 + 0x20))  =0x2e;
}