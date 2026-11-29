#ifndef ADS1115_H
#define ADS1115_H

#include "sys.h"

// 增益配置枚举
typedef enum {
    ADS1115_GAIN_6_144V = 0,  // ±6.144V
    ADS1115_GAIN_4_096V,      // ±4.096V
    ADS1115_GAIN_2_048V,      // ±2.048V (默认)
    ADS1115_GAIN_1_024V,      // ±1.024V
    ADS1115_GAIN_0_512V,      // ±0.512V
    ADS1115_GAIN_0_256V       // ±0.256V
} ADS1115_Gain;

// 采样率配置枚举
typedef enum {
    ADS1115_DR_8SPS = 0,      // 8 samples per second
    ADS1115_DR_16SPS,         // 16 samples per second
    ADS1115_DR_32SPS,         // 32 samples per second
    ADS1115_DR_64SPS,         // 64 samples per second
    ADS1115_DR_128SPS,        // 128 samples per second (默认)
    ADS1115_DR_250SPS,        // 250 samples per second
    ADS1115_DR_475SPS,        // 475 samples per second
    ADS1115_DR_860SPS         // 860 samples per second
} ADS1115_DataRate;

// 输入通道配置枚举
typedef enum {
    ADS1115_MUX_AIN0_AIN1 = 0,  // AIN0与AIN1比较
    ADS1115_MUX_AIN0_AIN3,      // AIN0与AIN3比较
    ADS1115_MUX_AIN1_AIN3,      // AIN1与AIN3比较
    ADS1115_MUX_AIN2_AIN3,      // AIN2与AIN3比较
    ADS1115_MUX_AIN0_GND,       // AIN0与地比较
    ADS1115_MUX_AIN1_GND,       // AIN1与地比较
    ADS1115_MUX_AIN2_GND,       // AIN2与地比较
    ADS1115_MUX_AIN3_GND        // AIN3与地比较
} ADS1115_Mux;

// 初始化ADS1115
HAL_StatusTypeDef ADS1115_Init(void);

// 初始化ADS1115四个ADC通道
void ADS1115_Channel_Init(void);

// 计算出轴位置
float calculateMotorPosition(float voltage1, float voltage2, float voltage3, float voltage4);

// 启动一次转换并读取结果
HAL_StatusTypeDef ADS1115_ReadSingleChannel(ADS1115_Mux channel, ADS1115_Gain gain, 
                                           ADS1115_DataRate dr, float *voltage);

#endif // ADS1115_H
