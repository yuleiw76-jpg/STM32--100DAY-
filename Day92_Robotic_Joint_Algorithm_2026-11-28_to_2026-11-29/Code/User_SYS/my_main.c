#include "my_main.h"
#include "main.h"
#include "cmsis_os.h"
#include "adc.h"
#include "tim.h"
#include "gpio.h"
#include "FOC.h"
#include "FOC_utils.h"
#include "math.h"
#include "pid.h"

#include "pos_esti.h"
#include "pid_p.h"
#include "as5047p.h"
#include "spi.h"
#include "ads1115.h"


uint8_t ads1115_connected = 0;


/***************************************************************
* @brief 单片机外设初始化配置函数
* @param 无
* @Sample usage: 略
**************************************************************/
void start_hardware_config()
{
	HAL_TIM_PWM_Start(&htim1,TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(&htim1,TIM_CHANNEL_2);
	HAL_TIM_PWM_Start(&htim1,TIM_CHANNEL_3);
	HAL_TIM_PWM_Start(&htim1,TIM_CHANNEL_4);
	HAL_TIM_Encoder_Start_IT(&htim4,TIM_CHANNEL_ALL); // 编码器模式开启
	HAL_TIM_Base_Start_IT(&htim4);
	__HAL_TIM_ENABLE_IT(&htim4,TIM_IT_UPDATE);        // TIM4中断开启
	HAL_TIM_Base_Start_IT(&htim1);
	__HAL_TIM_ENABLE_IT(&htim1,TIM_IT_UPDATE);        // TIM1中断开启
	TIM1->CCR4 = 8300;
	HAL_TIM_Base_Start_IT(&htim2);
	__HAL_TIM_ENABLE_IT(&htim2,TIM_IT_UPDATE);        // 浣TIM2中断开启

	HAL_ADCEx_InjectedStart(&hadc1);
	
	/* 初始化ADS1115 */
  ADS1115_Init();
  ads1115_connected = 1;
	delay_ms(200);
}

/***************************************************************
* @brief 任务2 用于永磁同步电机的初始化，包括参数、转子对齐和偏执电压补偿
* @param 无
* @Sample usage: 略
**************************************************************/
void StartTask02(void *argument)
{
	
	// 永磁同步电机各项参数初始化
	PMSM_param_init();
  // 电流闭环各项参数初始化
	current_loop_pid_ParamInit();
	// 位置闭环各项参数初始化
	position_loop_pid_ParamInit();
	if (ads1115_connected) 
	{
		ADS1115_Channel_Init();

	}
	// 约1.65V偏执电压补偿值计算
	while(myADC.flag_adjusted_Vbias==0)
  {
		FOC_SVPWM(0, 0, 0);
		calculate_dc_offset();
    osDelay(1);
  }
	// 转子对齐
	foc_rotor_align();


	// FOC可以开始运行了，标志位置1
	myFOC.foc_start_flag=1;
  // 删除任务
	vTaskDelete(NULL);

}


/***************************************************************
* @brief 任务3 用于计算转子机械角速度
* @param 无
* @Sample usage: 略
**************************************************************/
float LastCount;
float last_CNT;

void StartTask03(void *argument)
{
  while(1)
  {
			PMSM.w_e = ((float)myFOC.Encoder_Overflow_count + (float)TIM4->CNT/4000.0 - (LastCount+last_CNT/4000.0))/0.01*_2PI;
			LastCount = myFOC.Encoder_Overflow_count;
			last_CNT = TIM4->CNT;

    osDelay(10);
		
  }
}



extern PID _pos;
void StartTask04(void *argument)
{
	float i = 0.0f;       // 起始值为0
	float step = 0.01f;  // 步长为0.001
	int direction = 1;    // 方向：1表示递增，-1表示递减
	while(1)
	{
    if(myFOC.foc_start_flag==1) {
			// 根据方向调整i的值
			i += direction * step;

			// 当i达到1.0时，改变方向为递减
			if (i >= 1.0f) {
					direction = -1;
			}
			// 当i达到-1.0时，改变方向为递增
			else if (i <= -1.0f) {
					direction = 1;
			}
			_pos.aim = i;
			
		}
		osDelay(10);
	}
}

/***************************************************************
* @brief TIM1回调函数 ADC电流电压采样
* @param 无
* @Sample INA181A2IDBVR芯片的放大倍数是50倍，采样电阻值是1mR
**************************************************************/
void TIM1_callback()
{
	myADC.my_adc[0] = (float)HAL_ADCEx_InjectedGetValue(&hadc1, ADC_INJECTED_RANK_1);
	myADC.my_adc[1] = (float)HAL_ADCEx_InjectedGetValue(&hadc1, ADC_INJECTED_RANK_2);
	myADC.my_adc[2] = (float)HAL_ADCEx_InjectedGetValue(&hadc1, ADC_INJECTED_RANK_3);
}

/***************************************************************
* @brief TIM2回调函数 FOC主算法框架
* @param 定时器中断周期1ms
* @Sample 标志位foc_start_flag来自任务2，在电机所有参数完备后，标志位置1，可以开始FOC任务
**************************************************************/
void TIM2_callback()
{
	if(myFOC.foc_start_flag==1)
	{
		/* 调整计算真实三相电流值，adc采样转换为计算可用的ia ib ic */
		origin_iabc_sample();
		/* clark变换 和 park变换 */
		Clarke_n_Park();
		/* id iq的一阶低通滤波 */
		id_iq_LPF();

		/* 反电动势观测+PLL无感算法 */
		BEMF_PLL();
		
	  // 如果是电压开环控制
		if(PMSM.mode==0)
		{
			FOC_SVPWM(0.1, 0, myFOC.angle);
		}
		// 如果是有感电流闭环控制
		else if(PMSM.mode==1)
		{
			/* 电流环PI控制器 */
			_Id.out=pid_control(&_Id,PMSM.filterd_i_dq[0]);
			_Iq.out=pid_control(&_Iq,PMSM.filterd_i_dq[1]);
			FOC_SVPWM(_Iq.out, _Id.out, myFOC.angle);
			
		}
		else if(PMSM.mode==2)
		{
			PMSM.pos = (float)myFOC.Encoder_Overflow_count + (float)TIM4->CNT/4000.0;
			_Iq.aim = pid_control_pos(&_pos,PMSM.pos);
			/* 电流环PI控制器 */
			_Id.out=pid_control(&_Id,PMSM.filterd_i_dq[0]);
			_Iq.out=pid_control(&_Iq,PMSM.filterd_i_dq[1]);
			FOC_SVPWM(_Iq.out, _Id.out, myFOC.angle);
			
		}
		
	}
}

/***************************************************************
* @brief TIM4回调函数 用于编码器正交解码后的电机圈数计数
* @param 无
* @Sample 略
**************************************************************/
void TIM4_callback()
{
	if((TIM4->CR1>>4&0x01)==0)
	{
		myFOC.Encoder_Overflow_count++;        
	}
	else if((TIM4->CR1>>4&0x01)==1)
	{
		myFOC.Encoder_Overflow_count--;
	}
}