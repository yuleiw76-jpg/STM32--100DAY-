#include "led.h"
#include "delay.h"
#include "sys.h"
#include "key.h"



int main(void)
{	
	static int num = 0 ;
	static float time = 0 ;
	static int use ;
	int i ;
	u8 a;
	delay_init();	      
	LED_Init();
	KEY_Init();	 //°´¼ü³õÊ¼»¯

	while(1)     
	{
		a=KEY_Scan(0);
		if(a==1)
		{
		  /*time = 0 ;
			while(KEY1 == 0){
				delay_ms(20);
				if(KEY1 == 1) {
					time = time + 0.5 ;
					break ; 
				}
				time ++ ;
			}
			use = 20*time ;
			if(use > 0){
				LED = 0 ;
				while(use>1000){
					delay_ms(1000);
					use = use -1000 ;
				}
				delay_ms (use) ;
				LED = 1;
				} */ // press = led
			
			LED=0; //normal
			/* for( i =1 ; i<=5 ; i++){
				delay_ms(1000) ;

			}
			
			LED = 1 ; */ // turn off the LED in time
			
		}
			
		else if(a==2)
		
	/*	while(KEY1 == 0){
			delay_ms(50);
			if(KEY1 == 1 ) break ;
			num ++ ;
			if(num==100){
				LED = 0 ;
				break ;
			}
			
		}
		num = 0 ; 
		if(a==2)*/  //long press model
		{
			LED=1;
		}
	}
}

