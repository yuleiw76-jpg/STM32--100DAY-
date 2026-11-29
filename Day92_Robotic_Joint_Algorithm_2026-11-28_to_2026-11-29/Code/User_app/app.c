#include "app.h"
#include "math.h"
#include "FOC.h"
#include "FOC_utils.h"
#include "pid.h"


PMSM_Def PMSM={0};
myADC_DEF myADC={0};

// 计算约1.65V的直流偏置电压函数
void calculate_dc_offset() 
{
	myADC.adc_avg+=(float)myADC.my_adc[0];
	myADC.num_samples+=1;
	if(myADC.num_samples>=1000)
	{
		myADC.flag_adjusted_Vbias=1;
		myADC.adc_avg=myADC.adc_avg/1000.0f;
	}
}

void PMSM_param_init()
{
	/* 电机运作模式，电压开环为0，电流闭环为1 位置闭环串电流闭环为2*/
	PMSM.mode = 0;
	
	// 电机三相接线的6种随机线序
	PMSM.wire_phase_sequence=1;
	// 电机三相电流采样的6种随机顺序
	PMSM.cur_phase_sequence=2;
	
	// 第一编码器种类，0为绝对式编码器，1为增量式编码器
	PMSM.encoder = 1;
	
	//母线电压
	PMSM.Vdc=24.0;
	
	// 电机电阻、电感初始化
	PMSM.R = 0.51;
	PMSM.L = 0.59*0.001/1.73205;
	PMSM.Ld = PMSM.L;
	PMSM.Lq = PMSM.L;
	
	// 一阶低通滤波器参数
	PMSM.filter_altha_i_dq=0.90;
	
	
	// sensorless参数
	PMSM.filter_altha_Ed = 0.97;
	PMSM.filter_altha_w_e = 0.99;
	PMSM.PLL_P = 12;
	PMSM.PLL_I = 15;
	PMSM.PLL_dt = 0.001;
}


/***************************************************************
* @brief origin_iabc_sample函数
* @param 无
* @Sample 用于将ADC采样转换为真实可代入计算的ia ib ic
**************************************************************/
void origin_iabc_sample()
{
	int i_a_buf,i_b_buf,i_c_buf;
	switch(PMSM.cur_phase_sequence){
	case 1:
		i_c_buf = myADC.my_adc[0]-myADC.adc_avg;
		i_b_buf = myADC.my_adc[1]-myADC.adc_avg;
		i_a_buf = myADC.my_adc[2]-myADC.adc_avg;
		break;
	case 2:
		i_a_buf = myADC.my_adc[0]-myADC.adc_avg;
		i_b_buf = myADC.my_adc[1]-myADC.adc_avg;
		i_c_buf = myADC.my_adc[2]-myADC.adc_avg;
		break;
	case 3:
		i_b_buf = myADC.my_adc[0]-myADC.adc_avg;
		i_a_buf = myADC.my_adc[1]-myADC.adc_avg;
		i_c_buf = myADC.my_adc[2]-myADC.adc_avg;
		break;
	case 4:
		i_a_buf = myADC.my_adc[0]-myADC.adc_avg;
		i_c_buf = myADC.my_adc[1]-myADC.adc_avg;
		i_b_buf = myADC.my_adc[2]-myADC.adc_avg;
		break;
	case 5:
		i_c_buf = myADC.my_adc[0]-myADC.adc_avg;
		i_a_buf = myADC.my_adc[1]-myADC.adc_avg;
		i_b_buf = myADC.my_adc[2]-myADC.adc_avg;
		break;
	case 6:
		i_b_buf = myADC.my_adc[0]-myADC.adc_avg;
		i_c_buf = myADC.my_adc[1]-myADC.adc_avg;
		i_a_buf = myADC.my_adc[2]-myADC.adc_avg;
		break;
	}
		PMSM.i_a = i_a_buf/4096.0*3.3/50.0/0.001;
		PMSM.i_b = i_b_buf/4096.0*3.3/50.0/0.001;
		PMSM.i_c = i_c_buf/4096.0*3.3/50.0/0.001;
}



float less_i_a=0;
float less_i_b=0;
float less_i_c=0;
float less_i_altha=0;
float less_i_beta=0;
float less_i_d=0;
float less_i_q=0;
float less_sin_e=0;
float less_cos_e=0;
float less_ua=0;
float less_ub=0;
float less_uc=0;
float less_ud=0;
float less_uq=0;

void BEMF_PLL()
{
	PMSM.ud = _Id.out;
	PMSM.uq = _Iq.out;
	
	less_i_altha = PMSM.i_a;
	less_i_beta  = 1/_SQRT3 * PMSM.i_a + 2/_SQRT3 * PMSM.i_b;
	less_sin_e=_sin(PMSM.esti_theta_e);
	less_cos_e=_cos(PMSM.esti_theta_e);
	less_i_d = less_i_altha * less_cos_e + less_i_beta * less_sin_e;
	less_i_q = -1*less_i_altha * less_sin_e + less_i_beta * less_cos_e;
	
		// 逆Park变换（dq->αβ）
	float less_u_altha = PMSM.ud * PMSM.cos_e - PMSM.uq * PMSM.sin_e;
	float less_u_beta  = PMSM.ud * PMSM.sin_e + PMSM.uq * PMSM.cos_e;

	// 逆Clark变换（αβ->abc）
	less_ua = less_u_altha;
	less_ub = (less_u_beta * _SQRT3 - less_u_altha) * 0.5f;  // 注意浮点运算优化
	less_uc = -less_ua - less_ub;
	
	less_u_altha = less_ua;
	less_u_beta  = 1/_SQRT3 * less_ua + 2/_SQRT3 * less_ub;
	less_ud = less_u_altha * less_cos_e + less_u_beta * less_sin_e;
	less_uq = -1*less_u_altha * less_sin_e + less_u_beta * less_cos_e;


	
	
	// 先求id对时间的微分
	PMSM.p_id = (less_i_d - PMSM.last_id)/PMSM.PLL_dt;
	PMSM.last_id = less_i_d;


	// 求d轴反电动势
	PMSM.Ed = (PMSM.Lq * less_i_q * PMSM.esti_w_e) + less_ud - (PMSM.R * less_i_d);
	
	// 对Ed一阶低通滤波
	PMSM.filterd_Ed = (1 - PMSM.filter_altha_Ed) * PMSM.Ed + PMSM.filter_altha_Ed * PMSM.last_Ed;
	PMSM.last_Ed = PMSM.filterd_Ed;
	
	// PLL
	PMSM.Integral_Minus_Ed -= PMSM.filterd_Ed * PMSM.PLL_dt; //Ed期望值为0，此处作为误差累计
	float raw_we = (PMSM.PLL_P * (-PMSM.filterd_Ed) + PMSM.PLL_I * PMSM.Integral_Minus_Ed);
	
	// 对估计转速一阶低通滤波
	PMSM.esti_w_e = (1 - PMSM.filter_altha_w_e) * raw_we + PMSM.filter_altha_w_e * PMSM.last_raw_w_e;
	PMSM.last_raw_w_e = PMSM.esti_w_e;
	PMSM.Integral_w_e = PMSM.Integral_w_e + PMSM.esti_w_e * PMSM.PLL_dt;
	PMSM.esti_theta_e = fmod(PMSM.Integral_w_e, _2PI);
	
	
}

