#include    <stdio.h>
#include    <string.h>
#include    "platform.h"


int	main(void)
{
		
		//Init_gpio();
		//xc_init();
	uint8_t buff[]={'H','e','l','l','o',' ','W','C','\n','\n'};
	char ch1='A',ch2='B',ch3='C';
	int val0=0x12345678;
	short val1=0x1234;
	while(1)
	{
	    sendchar('T');
		sendchar('E');
		sendchar('S');
		sendchar('T');
		sendchar(' ');
		sendchar('X');
		sendchar('C');
		sendchar('\n');
	    printf("xxxxxxxxxxxxTEST XC\n\n");
		printf("%s",buff);
		printf("1234567890ABCDEFGHIJKLMNOPQRSTUVWXYZ\n");
		printf("%c %c %c\n",ch1,ch2,ch3);
		printf("Int:%#X\n",val0);
		printf("short:%#X\n",val1);
	   for(int i=0;i<0x455000;i++);
	}
}
