#include "pos_esti.h"
#include "app.h"
#include "FOC.h"
#include "FOC_utils.h"
#include "tim.h"
#include "math.h"

// 角度定义 (0-360度)
#define ANGLE_30_DEG   (_PI/6.0f)
#define ANGLE_15_DEG   (_PI/12.0f)
#define ANGLE_7_5_DEG  (_PI/24.0f)
#define ANGLE_3_25_DEG  (_PI/48.0f)
#define ANGLE_1_DEG  (_PI/360.0f)

#define INJECTION_CYCLES 36         // 每个矢量注入的PWM周期数
#define DECAY_CYCLES    36          // 电流衰减的PWM周期数

/***************************************************************
* @brief PWM周期延时函数
* @param cycles是要注入电流的PWM周期数
* @Sample 
**************************************************************/
u32 start=0;
u32 target=0;
u32 elapsed=0;
u32 current=0;
void delayPWMCycles(int cycles) {
    if (cycles <= 0) return;
    
    start = TIM1->CNT;  // 获取当前计数器值
    target = cycles * 2 * (TIM1->ARR+1);
    elapsed = 0;
    
    while (elapsed < target) {
        current = TIM1->CNT;
        
        // 处理计数器溢出情况
        if (current < start) {
            // 计数器溢出，计算溢出前后的时间
            elapsed += (TIM1->ARR+1 - start) + current;
        } else {
            elapsed += current - start;
        }
    }
}


// 新的injectVoltageVector实现，使用现有的FOC_SVPWM函数
void injectVoltageVector(float angle_rad, float magnitude, int cycles) {
    // 计算Ud和Uq分量（基于给定的角度和幅值）
    float Ud = magnitude * cosf(angle_rad);
    float Uq = magnitude * sinf(angle_rad);
    
    // 调用现有的SVPWM函数生成PWM信号
    FOC_SVPWM(Uq, Ud, 0.0f);  // 角度设为0，因为直接控制矢量方向
    
    // 等待指定的PWM周期数
    delayPWMCycles(cycles);
}

/***************************************************************
* @brief  计算给定角度的特征值
* @param 
feature 是特征值，是电流正负峰值的绝对值之和，因为单位时间内测得电流越大说明电感越小，也就是说明越靠近N极，id方向。
* @Sample 
**************************************************************/
float calculateFeatureValue(float test_angle, float magnitude) {
    float feature = 0.0f;
		float max_current = 0;
    float min_current = 0;
    
    // 1. 注入正向电压矢量
    injectVoltageVector(test_angle, magnitude, INJECTION_CYCLES);
		origin_iabc_sample();
		/* clark变换 */
		PMSM.i_altha = PMSM.i_a;
		PMSM.i_beta  = 1/_SQRT3 * PMSM.i_a + 2/_SQRT3 * PMSM.i_b;
		max_current = PMSM.i_altha * _cos(test_angle) + PMSM.i_beta * _sin(test_angle);


    // 2. 等待电流衰减
    injectVoltageVector(0, 0, DECAY_CYCLES);  // 零矢量
    
//    // 3. 注入反向电压矢量 (180度偏移)
//    injectVoltageVector(test_angle + _PI, magnitude, INJECTION_CYCLES);
//		origin_iabc_sample();
//    /* clark变换 */
//		PMSM.i_altha = PMSM.i_a;
//		PMSM.i_beta  = 1/_SQRT3 * PMSM.i_a + 2/_SQRT3 * PMSM.i_b;
//		min_current = PMSM.i_altha * _cos(test_angle) + PMSM.i_beta * _sin(test_angle);
//    
//    // 4. 再次等待电流衰减
//    injectVoltageVector(0, 0, DECAY_CYCLES);
		
    // 使用正负峰值之和作为特征值
    feature = (max_current) - (min_current);
    
    return feature;
}


/***************************************************************
* @brief 主估计函数
* @param 
magnitude是注入电压的幅值
			
* @Sample 
**************************************************************/
float max_feature = 0.0f;
float test_ft[360]={0};
float estimateRotorPosition() {
    float best_angle = 0.0f;
    float magnitude = 0.02f * PMSM.Vdc;  // 初始注入电压幅度(20% Vdc)
		max_feature = 0.0f;
    
    // 第一轮: 30度分辨率扫描 (12个点)
    
    for (int i = 0; i < 360; i++) {
        float test_angle = i * ANGLE_1_DEG;
        float feature = calculateFeatureValue(test_angle, magnitude);
				test_ft[i] = feature;
        
        if (feature > max_feature) {
            max_feature = feature;
            best_angle = test_angle;
        }
    }
    
    // 第二轮: 15度分辨率扫描 (3个点)
    float angles_15deg[3] = {
        best_angle - ANGLE_7_5_DEG,
        best_angle,
        best_angle + ANGLE_7_5_DEG
    };
    
    for (int i = 0; i < 3; i++) {
        // 角度归一化 (0-2π)
        if (angles_15deg[i] < 0) angles_15deg[i] += _2PI;
        if (angles_15deg[i] >= _2PI) angles_15deg[i] -= _2PI;
        
        float feature = calculateFeatureValue(angles_15deg[i], magnitude);
        
        if (feature > max_feature) {
            max_feature = feature;
            best_angle = angles_15deg[i];
        }
    }
    
    // 第三轮: 7.5度分辨率扫描 (3个点)
    float angles_7_5deg[3] = {
        best_angle - ANGLE_3_25_DEG,
        best_angle,
        best_angle + ANGLE_3_25_DEG
    };
    
    for (int i = 0; i < 3; i++) {
        // 角度归一化
        if (angles_7_5deg[i] < 0) angles_7_5deg[i] += _2PI;
        if (angles_7_5deg[i] >= _2PI) angles_7_5deg[i] -= _2PI;
        
        float feature = calculateFeatureValue(angles_7_5deg[i], magnitude);
        
        if (feature > max_feature) {
            max_feature = feature;
            best_angle = angles_7_5deg[i];
        }
    }
    
    return best_angle;  // 返回估计的转子位置(弧度)
}