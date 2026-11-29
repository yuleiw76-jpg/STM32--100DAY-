#include <math.h>
#include "FOC.h"
#include "FOC_utils.h"
#include "pos_esti.h"
#include "as5047p.h"


motor_foc myFOC = {0};
float theta_e_bias;

void foc_rotor_align()
{
//这一段函数是不使用绝对编码器读取绝对位置
//	for(int i=0; i<800; i++)
//	{
//		delay_ms(1);
//    TIM1->CCR1=i;
//    TIM1->CCR2=0;
//    TIM1->CCR3=0;
//	}
//    delay_ms(100);
//		theta_e_bias = (float)AS5047P_ReadAngle(); 
//    TIM4->CNT=0;
//    myFOC.Encoder_Overflow_count=0;
//    delay_ms(800);

//    TIM1->CCR1=0;
//    TIM1->CCR2=0;
//    TIM1->CCR3=0;
//		FOC_SVPWM(0, 0, myFOC.angle);
//		delay_ms(400);
	
	
// 这一段代码是给下面的代码用的，用于定死转子。
//		for(int i=0; i<800; i++)
//		{
//			delay_ms(1);
//			TIM1->CCR1=i;
//			TIM1->CCR2=0;
//			TIM1->CCR3=0;
//		}
//		while(1)
//		{
//			delay_ms(100);
//			theta_e_bias = (float)AS5047P_ReadAngle(); 
//		}

	
// 本质是求取AS5047P_ReadAngle函数返回0的位置与距离真实零点的任意一个偏移值
// 电机首次上电需要让电机固定拉一个位置，手拧到最靠近AS5047P_ReadAngle=0的地方，记录偏移值，然后补到376那里就行了
		delay_ms(200);
		while(AS5047P_ReadAngle()==0)//非常重要的一句，避免前几次返回是0
		{}
		theta_e_bias = (float)AS5047P_ReadAngle()-376.0;
		if(theta_e_bias>16383)theta_e_bias = theta_e_bias - 16383;
		myFOC.Encoder_Overflow_count=0;
		TIM4->CNT = (u16)(theta_e_bias/16383.0*4000.0);
		
}
int abs_angle;

void Clarke_n_Park()
{
		PMSM.i_altha = PMSM.i_a;
		PMSM.i_beta  = 1/_SQRT3 * PMSM.i_a + 2/_SQRT3 * PMSM.i_b;
	
//		abs_angle = (int)AS5047P_ReadAngle() - theta_e_bias;
//		if(abs_angle<0)
//		{
//			abs_angle = 16383 + abs_angle;
//		}
		if(PMSM.encoder == 1)//增量式
		{
			myFOC.angle=fmod((float)(TIM4->CNT)/4000.0f*_2PI*14.0f ,_2PI);
		}
		else if(PMSM.encoder == 0)//绝对式
		{
			myFOC.angle=fmod((float)abs_angle/16383.0f*_2PI*14.0f, _2PI);
		}
		PMSM.sin_e=_sin(myFOC.angle);
		PMSM.cos_e=_cos(myFOC.angle);
		PMSM.i_d=PMSM.i_altha*PMSM.cos_e+PMSM.i_beta*PMSM.sin_e;
		PMSM.i_q=-1*PMSM.i_altha*PMSM.sin_e+PMSM.i_beta*PMSM.cos_e;
	
}

void id_iq_LPF()
{
		PMSM.filterd_i_dq[0] = (1-PMSM.filter_altha_i_dq)*PMSM.i_d + PMSM.filter_altha_i_dq*PMSM.last_i_dq[0];
		PMSM.filterd_i_dq[1] = (1-PMSM.filter_altha_i_dq)*PMSM.i_q + PMSM.filter_altha_i_dq*PMSM.last_i_dq[1];
		PMSM.last_i_dq[0] = PMSM.filterd_i_dq[0];
		PMSM.last_i_dq[1] = PMSM.filterd_i_dq[1];
}

void FOC_SVPWM(float Uq, float Ud, float angle) {

    int sector;
    float Uout = _sqrt(Ud * Ud + Uq * Uq) / PMSM.Vdc; 
    angle = _normalizeAngle(angle +  atan2(Uq, Ud));   

    sector = floor(angle / _PI_3) + 1;
	
    float T1 = _SQRT3 * _sin(sector * _PI_3 - angle) * Uout;   
    float T2 = _SQRT3 * _sin(angle - (sector - 1.0f) * _PI_3) * Uout;
    float T0 = 1 - T1 - T2; 
	
    float Ta, Tb, Tc;
    switch (sector) {
        case 1:
            Ta = T1 + T2 + T0 / 2;
            Tb = T2 + T0 / 2;
            Tc = T0 / 2;
            break;
        case 2:
            Ta = T1 + T0 / 2;
            Tb = T1 + T2 + T0 / 2;
            Tc = T0 / 2;
            break;
        case 3:
            Ta = T0 / 2;
            Tb = T1 + T2 + T0 / 2;
            Tc = T2 + T0 / 2;
            break;
        case 4:
            Ta = T0 / 2;
            Tb = T1 + T0 / 2;
            Tc = T1 + T2 + T0 / 2;
            break;
        case 5:
            Ta = T2 + T0 / 2;
            Tb = T0 / 2;
            Tc = T1 + T2 + T0 / 2;
            break;
        case 6:
            Ta = T1 + T2 + T0 / 2;
            Tb = T0 / 2;
            Tc = T1 + T0 / 2;
            break;
        default:
            // possible error state
            Ta = 0;
            Tb = 0;
            Tc = 0;
    }

    // Ta, Tb, Tc range [0,1]
		// transform duty cycle from [0,1] to [0,_PWM_RANGE]
		
    //123
    //231
    //312
    //132
    //213
    //321
		switch(PMSM.wire_phase_sequence){
			case 1:
				TIM1->CCR1=(u32)(_PWM_RANGE*Ta);
				TIM1->CCR2=(u32)(_PWM_RANGE*Tb);
				TIM1->CCR3=(u32)(_PWM_RANGE*Tc);
				break;
			case 2:
				TIM1->CCR2=(u32)(_PWM_RANGE*Ta);
				TIM1->CCR3=(u32)(_PWM_RANGE*Tb);
				TIM1->CCR1=(u32)(_PWM_RANGE*Tc);
				break;
			case 3:
				TIM1->CCR3=(u32)(_PWM_RANGE*Ta);
				TIM1->CCR1=(u32)(_PWM_RANGE*Tb);
				TIM1->CCR2=(u32)(_PWM_RANGE*Tc);
				break;
			case 4:
				TIM1->CCR1=(u32)(_PWM_RANGE*Ta);
				TIM1->CCR3=(u32)(_PWM_RANGE*Tb);
				TIM1->CCR2=(u32)(_PWM_RANGE*Tc);
				break;
			case 5:
				TIM1->CCR2=(u32)(_PWM_RANGE*Ta);
				TIM1->CCR1=(u32)(_PWM_RANGE*Tb);
				TIM1->CCR3=(u32)(_PWM_RANGE*Tc);
				break;
			case 6:
				TIM1->CCR3=(u32)(_PWM_RANGE*Ta);
				TIM1->CCR2=(u32)(_PWM_RANGE*Tb);
				TIM1->CCR1=(u32)(_PWM_RANGE*Tc);
				break;
			
			
		}
}
