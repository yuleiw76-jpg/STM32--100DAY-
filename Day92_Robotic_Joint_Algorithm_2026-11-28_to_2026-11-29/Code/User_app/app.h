#ifndef APP_H
#define APP_H
#include "sys.h"

typedef struct{
	u8 wire_phase_sequence; // 电机三相接线的6中随机线序
	u8 cur_phase_sequence;	// 电机三相电流采样的6种随机顺序
	/* 电机运作模式，电压开环为0，闭环为1 */
	u8 mode;
	
	// 电机基础参数
	float R; //相电阻
	float L; //相电感
	float Ld; //Ld电感
	float Lq; //Lq电感
	
	// 各坐标系电压电流基础参数
	float Vdc;
	float i_a;
	float i_b;
	float i_c;
	float i_altha;
	float i_beta;
	float i_d;
	float i_q;
	// 转子位置相关参数
	float theta_e;
	float sin_e;
	float cos_e;
	// idiq一阶低通滤波器相关参数
	float last_i_dq[2];
	float filterd_i_dq[2];
	float filter_altha_i_dq; // 滤波系数
	// sensorless相关参数
	float ud;
	float uq;
	float w_e;					// 真实转速（机械角速度）
	float esti_w_e;			// 估计转速
	float esti_theta_e; // 估计角度
	float Ed;
	float Eq;
	// Ed的一阶低通滤波
	float last_Ed;
	float filterd_Ed;
	float filter_altha_Ed;				// D轴反电动势低通滤波
	float Integral_Minus_Ed;      // 累积误差
	
	float last_raw_w_e;
	float filter_altha_w_e;				// 估计速度低通滤波
	long double Integral_w_e;
	
	float PLL_P;
	float PLL_I;
	float PLL_dt;	// 算法更新频率
	float last_id;
	float p_id;		//id对时间的微分
	
	float pos; //位置环位置
	
	// 编码器绝对/增量
	u8 encoder;
	

}PMSM_Def;


typedef struct{
	float my_adc[3];		// 三相adc原始采样值
	float adc_avg;			// 约1.65V偏置电压的准确值
	int num_samples;		// 采样数据次数
	u8 flag_adjusted_Vbias;	// 偏置电压抵消完成标志位
	
}myADC_DEF;

extern PMSM_Def PMSM;
extern myADC_DEF myADC;


void PMSM_param_init(void);			// 电机参数初始化函数
void calculate_dc_offset(void); // 1.65V偏置电压抵消-数据采集函数
void origin_iabc_sample(void);  // adc采样转换为计算可用的ia ib ic
void BEMF_PLL(void);

#endif



