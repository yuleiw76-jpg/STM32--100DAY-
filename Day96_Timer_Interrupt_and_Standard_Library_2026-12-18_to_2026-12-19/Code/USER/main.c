#include "led.h"
#include "delay.h"
#include "sys.h"
#include "tim.h"
#include "key.h"

volatile u8 blink_mode = 0 ;
 int main(void)
 {	
	u8 a; 
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);// 设置中断优先级分组2
	delay_init();	    	  
	LED_Init();		 
	KEY_Init() ;
	TIM3_Init(20000-1,720-1);
	
	while(1)     
	{
		//delay_ms(100);	 						//延时100ms
		a =KEY_Scan(0) ;
		if(a==1){
			blink_mode = 1 ;
		}
		if(a==2){
			blink_mode = 2 ;
		}
	}
 }
 

