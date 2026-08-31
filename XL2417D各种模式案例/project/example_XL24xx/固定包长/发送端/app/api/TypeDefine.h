#ifndef	_TypeDefine_
#define	_TypeDefine_

//**********************************************************
//�궨��****************************************************
#define  uint8_t     unsigned char
#define  uint16_t      unsigned int
#define  unlong     unsigned long

#define		true			1
#define		false			0
#define		Enable		1
#define		Disable		0

#define		BIT_0		0x01
#define		BIT_1		0x02
#define		BIT_2		0x04
#define		BIT_3		0x08
#define		BIT_4		0x10
#define		BIT_5		0x20
#define		BIT_6		0x40
#define		BIT_7		0x80

typedef union byteType
{
    uint8_t byte;
    struct p8_bit
        {
               uint8_t bit0:1    ; // 0
               uint8_t bit1:1    ; // 1
               uint8_t bit2:1    ; // 2
               uint8_t bit3:1    ; // 3
               uint8_t bit4:1    ; // 4
               uint8_t bit5:1    ; // 5
               uint8_t bit6:1    ; // 6
               uint8_t bit7:1    ; // 7
        }bits;
}BYTE;

extern BYTE RFbuf;
#define   bPairFlag 			RFbuf.bits.bit0
#define   F_TMR_APP    		RFbuf.bits.bit1
#define   bRxLostConnect	RFbuf.bits.bit2
#define   bTxRxFlag     	RFbuf.bits.bit3
#define   F_TMR_1MS	    	RFbuf.bits.bit4
#define   F_TMR_BASE    	RFbuf.bits.bit5
#define   bTxLowPower   	RFbuf.bits.bit6
#define   bRxLowPower   	RFbuf.bits.bit7

extern BYTE RFbuf1;
#define   F_TMR_12MS 		RFbuf1.bits.bit0
#define   F_TMR_1S	 		RFbuf1.bits.bit1
#define   F_TMR_LOST		RFbuf1.bits.bit2
#define   b4ms_flag			RFbuf1.bits.bit3
#define   bKeyQuickAct	RFbuf1.bits.bit4
#define   bMatchState	  RFbuf1.bits.bit5




#endif
