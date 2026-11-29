#include "ads1115.h"
#include <math.h>
#include "i2c.h"
#include "FOC_utils.h"
#include "cmsis_os.h"
// ADS1115 I2C地址 (7位地址，根据ADDR引脚接线选择)
#define ADS1115_ADDR_GND     (0x48 << 1)  // ADDR接GND
#define ADS1115_ADDR_VDD     (0x49 << 1)  // ADDR接VDD
#define ADS1115_ADDR_SDA     (0x4A << 1)  // ADDR接SDA
#define ADS1115_ADDR_SCL     (0x4B << 1)  // ADDR接SCL

// 选择实际使用的地址
#define ADS1115_ADDR         ADS1115_ADDR_GND

// 寄存器地址
#define ADS1115_REG_CONVERT  0x00  // 转换结果寄存器
#define ADS1115_REG_CONFIG   0x01  // 配置寄存器
#define ADS1115_REG_LOWTHR   0x02  // 低阈值寄存器
#define ADS1115_REG_HITH    0x03   // 高阈值寄存器


// 转换模式
typedef enum {
    ADS1115_MODE_CONTINUOUS = 0,  // 连续转换模式
    ADS1115_MODE_SINGLE_SHOT      // 单次转换模式
} ADS1115_Mode;

// 增益对应的电压值
static const float ads1115_gain_values[] = {
    6.144f,  // ADS1115_GAIN_6_144V
    4.096f,  // ADS1115_GAIN_4_096V
    2.048f,  // ADS1115_GAIN_2_048V
    1.024f,  // ADS1115_GAIN_1_024V
    0.512f,  // ADS1115_GAIN_0_512V
    0.256f   // ADS1115_GAIN_0_256V
};

float chuzhoujiaodu=0;
float voltage,voltage1,voltage2,voltage3;
#define RAD_TO_DEG (180.0f / _PI)

float calculateMotorPosition(float voltage1, float voltage2, float voltage3, float voltage4) {
    // 直接计算X和Y方向的差分（中值已自然抵消）
    float x = (voltage1 - voltage3) / 2.0f;  // X轴分量
    float y = (voltage2 - voltage4) / 2.0f;  // Y轴分量
    
    // 处理接近零的情况，避免计算异常
    if (fabs(x) < 0.001f && fabs(y) < 0.001f) {
        return 0.0f;  // 无法确定位置时返回0
    }
    
    // 计算角度（弧度）并转换为度
    float angle_rad = atan2(y, x);
    float angle_deg = angle_rad * RAD_TO_DEG;
    
    // 调整到0-360度范围
    if (angle_deg < 0.0f) {
        angle_deg += 360.0f;
    }
    
    return angle_deg;
}


void ADS1115_Channel_Init()
{
	osDelay(100);//等待100ms
	// 读取AIN0通道，±4.096V量程，128SPS采样率
	ADS1115_ReadSingleChannel(ADS1115_MUX_AIN0_GND, 
														 ADS1115_GAIN_4_096V, 
														 ADS1115_DR_128SPS, 
														 &voltage);
	osDelay(100);//等待100ms
	ADS1115_ReadSingleChannel(ADS1115_MUX_AIN1_GND, 
														 ADS1115_GAIN_4_096V, 
														 ADS1115_DR_128SPS, 
														 &voltage1);
	osDelay(100);//等待100ms
	ADS1115_ReadSingleChannel(ADS1115_MUX_AIN2_GND, 
														 ADS1115_GAIN_4_096V, 
														 ADS1115_DR_128SPS, 
														 &voltage2);
	osDelay(100);//等待100ms
	ADS1115_ReadSingleChannel(ADS1115_MUX_AIN3_GND, 
														 ADS1115_GAIN_4_096V, 
														 ADS1115_DR_128SPS, 
														 &voltage3);
	chuzhoujiaodu = calculateMotorPosition(voltage,voltage1,voltage2,voltage3);
	osDelay(300);
}




// 写寄存器
static HAL_StatusTypeDef ADS1115_WriteRegister(uint8_t reg, uint16_t value) {
    uint8_t data[2];
    
    // 拆分16位值为两个8位字节 (MSB在前)
    data[0] = (value >> 8) & 0xFF;
    data[1] = value & 0xFF;
    
    // 向指定寄存器写入数据
    return HAL_I2C_Mem_Write(&hi2c2, ADS1115_ADDR, reg, I2C_MEMADD_SIZE_8BIT, data, 2, 100);
}

// 读寄存器
static HAL_StatusTypeDef ADS1115_ReadRegister(uint8_t reg, uint16_t *value) {
    uint8_t data[2];
    HAL_StatusTypeDef status;
    
    // 从指定寄存器读取数据
    status = HAL_I2C_Mem_Read(&hi2c2, ADS1115_ADDR, reg, I2C_MEMADD_SIZE_8BIT, data, 2, 100);
    
    if (status == HAL_OK) {
        // 组合两个8位字节为16位值 (MSB在前)
        *value = (data[0] << 8) | data[1];
    }
    
    return status;
}

// 初始化ADS1115
HAL_StatusTypeDef ADS1115_Init(void) {
    // 读取配置寄存器验证通信
    uint16_t config;
    return ADS1115_ReadRegister(ADS1115_REG_CONFIG, &config);
}

// 启动一次转换并读取结果
HAL_StatusTypeDef ADS1115_ReadSingleChannel(ADS1115_Mux channel, ADS1115_Gain gain, 
                                           ADS1115_DataRate dr, float *voltage) {
    uint16_t config;
    uint16_t raw_data;
    HAL_StatusTypeDef status;
    uint32_t timeout = 100;  // 超时时间(ms)
    
    // 配置寄存器:
    // - 启动单次转换 (bit15=1)
    // - 选择通道 (bits14-12)
    // - 选择增益 (bits11-9)
    // - 单次转换模式 (bit8=1)
    // - 选择采样率 (bits7-5)
    // - 比较器禁用 (bits4-0=00000)
    config = (1 << 15) |                  // 启动单次转换
             (channel << 12) |            // 通道选择
             (gain << 9) |                // 增益选择
             (ADS1115_MODE_SINGLE_SHOT << 8) |  // 单次转换模式
             (dr << 5) |                  // 采样率选择
             0x00;                        // 禁用比较器
    
    // 写入配置寄存器，启动转换
    status = ADS1115_WriteRegister(ADS1115_REG_CONFIG, config);
    if (status != HAL_OK) {
        return status;
    }
    
    // 等待转换完成 (检查bit15是否为0)
    do {
        status = ADS1115_ReadRegister(ADS1115_REG_CONFIG, &config);
        if (status != HAL_OK) {
            return status;
        }
        
        HAL_Delay(1);
        timeout--;
    } while ((config & (1 << 15)) && timeout > 0);
    
    if (timeout == 0) {
        return HAL_TIMEOUT;  // 转换超时
    }
    
    // 读取转换结果
    status = ADS1115_ReadRegister(ADS1115_REG_CONVERT, &raw_data);
    if (status != HAL_OK) {
        return status;
    }
    
    // 转换为有符号整数
    int16_t signed_data = (int16_t)raw_data;
    
    // 计算电压值
    *voltage = (float)signed_data * ads1115_gain_values[gain] / 32768.0f;
    
    return HAL_OK;
}
