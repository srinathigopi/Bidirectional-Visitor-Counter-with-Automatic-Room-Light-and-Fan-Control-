#include<4bLCD.h>
#include<lpc21xx.h>
#include<string.h>

#define FAN 1<<8
#define LED 1<<9

void UART_ISR(void)__irq;
void UART_INT(void);

void EXT_INT(void);
void EINT0_ISR(void)__irq;
void EINT1_ISR(void)__irq;

char  flag=0, ff=2, uf=0, ef=0, i, E0F=0, E1F=0, EXITF=0, ENTF, RB[8];
unsigned char c =0;
int main(){
	IODIR0 = FAN|LED;
	IOSET0 = FAN|LED;
	
	LCD_4bINIT();
	UART_CONFIG();
	UART_INT();
	EXT_INT();
	
	LCD_4bCMD(0X80);
	LCD_4bSTR("BLUETOOTH BASED");
	LCD_4bCMD(0XC0);
	LCD_4bSTR("HOME MONITOR");
	delay_ms(2000);
	LCD_4bCMD(0x01);
	
	while(1){
		LCD_4bCMD(0x80);
		LCD_4bSTR("PEOPLE COUNT: ");
		LCD_4bINT(c);

		if(E0F){
			delay_ms(250);
			E0F=0;
			if(EXITF==1){
				c--;
				if(c==0)
					ff=0;
				EXITF=0;
			}
			else{
				ENTF =1;
			}
			
		}
		
		if(E1F){
			delay_ms(250);
			E1F=0;
			if(ENTF==1){
				c++;
				ff=1;
				ENTF=0;
			}
			else{
				EXITF =1;
			}
		}
		
		if(ef==1&&c==5){
			UART_STR("FULL");
			ef=0;
		}
		
		if(c>=5){
			
			IOCLR0 = FAN|LED;
			
			LCD_4bCMD(0x01);
			LCD_4bCMD(0x80);
			LCD_4bSTR("ROOM FULL!!!");
			delay_ms(500);
			LCD_4bCMD(0x01);

		}
		
		if (ff == 1)
			IOCLR0 = FAN|LED;   
		else
			IOSET0 = FAN|LED;  
	}
	
}

void UART_INT(){
	VICIntSelect = 0;
	VICVectCntl0 = (1<<5)|6;
	VICVectAddr0 = (unsigned long) UART_ISR;
	VICIntEnable = 1<<6;
	
	U0IER = 1<<0;
}

void UART_ISR(void)__irq{
	unsigned char k =0;
	uf=1;//uart flag
	
	RB[k] =  UART_RX();
	
	if(RB[k] == 'S'){
		for(k=1;k<6; k++)
			RB[k] = UART_RX();
	}
	
	if(RB[k] == 'F'){
		for(k=1; k<6; k++)
			RB[k] = UART_RX();
		if(RB[5]=='F')
			RB[k++] = UART_RX();
	}
	
	RB[k] = '\0';
	
	//UART_STR(RB);

	if(strcmp(RB,"STATUS")==0){
		UART_STR("PEOPLE COUNT: ");
		UART_TX(48+c);
		for(i=0;i<8;i++)
			RB[i] = NULL;
	}
		
	if(strcmp(RB, "FAN OFF")==0){
		ff=0;
		IOSET0 = FAN|LED;
		for(i=0;i<8;i++)
			RB[i] = NULL;
	}
	if(strcmp(RB, "FAN ON")==0){
		ff=1;
		IOCLR0 = FAN|LED;			
		for(i=0;i<8;i++)
			RB[i] = NULL;
	}

	VICVectAddr =0;
	
}

void EXT_INT(void){
	PINSEL1 = 0X1;
	PINSEL0|=(1<<29);
	
	VICIntSelect = 0;
	
	VICVectCntl1 = (1<<5)|14;
	VICVectAddr1 = (unsigned long)EINT0_ISR;
	
	VICVectCntl2 = (1<<5)|15;
	VICVectAddr2 = (unsigned long)EINT1_ISR;
	
	VICIntEnable = (1<<14)|(1<<15);
	
	EXTMODE = 0x00;
	EXTPOLAR = 0x00;
	
}

void EINT0_ISR()__irq{
	EXTINT = 1<<0;
	E0F=1;
	if(c>=5)
		ef=1;
	VICVectAddr =0;
}


void EINT1_ISR()__irq{
	EXTINT = 1<<1;
	E1F=1;
	if((c>=4)&&(ENTF==1))
		ef=1;
	VICVectAddr =0;
}

