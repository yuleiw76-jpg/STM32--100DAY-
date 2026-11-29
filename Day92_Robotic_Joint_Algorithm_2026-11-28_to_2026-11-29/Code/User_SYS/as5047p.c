#include "as5047p.h"
/* 宏定义 --------------------------------------------------------*/
#define AS5047P_CS_GPIO_Port    GPIOA   // 根据实际修改
#define AS5047P_CS_Pin          GPIO_PIN_15

// AS5047P寄存器命令
#define READ_ANGLECOM           0x3FFF  // 读取角度命令
#define READ_NOP                0x4000  // 空操作命令
#define READ_ERRFL              0x4001  // 错误标志寄存器

/* 函数声明 ------------------------------------------------------*/
uint16_t AS5047P_ReadAngle(void);
static uint16_t SPI_TransmitReceive16(uint16_t txData);
static uint8_t Parity_CheckEven(uint16_t data);

/**
  * @brief  读取AS5047P角度值
  * @retval 原始角度值 (0-16383) 或错误码:
  *         0xFFFF: 通信错误
  *         0xFFFE: 校验失败
  *         0xFFFD: 磁场错误
  */
	    uint16_t response;
			uint16_t cmd_response;
			uint16_t error_value;
uint16_t AS5047P_ReadAngle(void)
{
    /* 片选使能 */
    HAL_GPIO_WritePin(AS5047P_CS_GPIO_Port, AS5047P_CS_Pin, GPIO_PIN_RESET);
    
    /* 发送角度读取命令 */
    cmd_response = SPI_TransmitReceive16(READ_ANGLECOM);
	
//    HAL_Delay(1); // 短延迟
    /* 片选禁用 */
    HAL_GPIO_WritePin(AS5047P_CS_GPIO_Port, AS5047P_CS_Pin, GPIO_PIN_SET);
    
    return (cmd_response & 0x3FFF);
}

/**
  * @brief  SPI 16位数据传输
  * @param  txData: 要发送的16位数据
  * @retval 接收到的16位数据
  */
static uint16_t SPI_TransmitReceive16(uint16_t txData) {
    uint16_t rxData;
    HAL_SPI_TransmitReceive(&hspi1, (uint8_t*)&txData, (uint8_t*)&rxData, 1, HAL_MAX_DELAY);
    return rxData;
}
