/**
  ******************************************************************************
  * @file    soft_i2c.c
  * @brief   软件 I2C 实现（PB8=SCL, PB9=SDA）
  *          开漏输出 + 内部上拉；若 OLED 模块自带 4.7k 上拉则更稳。
  ******************************************************************************
  */

#include "soft_i2c.h"

#define SCL_H()   HAL_GPIO_WritePin(OLED_SCL_GPIO_Port, OLED_SCL_Pin, GPIO_PIN_SET)
#define SCL_L()   HAL_GPIO_WritePin(OLED_SCL_GPIO_Port, OLED_SCL_Pin, GPIO_PIN_RESET)
#define SDA_H()   HAL_GPIO_WritePin(OLED_SDA_GPIO_Port, OLED_SDA_Pin, GPIO_PIN_SET)
#define SDA_L()   HAL_GPIO_WritePin(OLED_SDA_GPIO_Port, OLED_SDA_Pin, GPIO_PIN_RESET)
#define SDA_READ() HAL_GPIO_ReadPin(OLED_SDA_GPIO_Port, OLED_SDA_Pin)

static void i2c_delay(void)
{
    /* 72MHz 下约 2~3us，软件 I2C 足够慢 */
    for (volatile uint8_t i = 0; i < 12; i++) { __NOP(); }
}

void SoftI2C_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* 先拉高总线，避免起始时被拉低 */
    HAL_GPIO_WritePin(OLED_SCL_GPIO_Port, OLED_SCL_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(OLED_SDA_GPIO_Port, OLED_SDA_Pin, GPIO_PIN_SET);

    GPIO_InitStruct.Pin = OLED_SCL_Pin | OLED_SDA_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;   /* 开漏 */
    GPIO_InitStruct.Pull = GPIO_PULLUP;           /* 内部上拉（弱，模块自带更好） */
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

void SoftI2C_Start(void)
{
    SDA_H(); SCL_H(); i2c_delay();
    SDA_L(); i2c_delay();
    SCL_L(); i2c_delay();
}

void SoftI2C_Stop(void)
{
    SDA_L(); i2c_delay();
    SCL_H(); i2c_delay();
    SDA_H(); i2c_delay();
}

uint8_t SoftI2C_WaitAck(void)
{
    uint8_t ack;
    SDA_H(); i2c_delay();
    SCL_H(); i2c_delay();
    ack = (SDA_READ() == GPIO_PIN_RESET) ? 1 : 0;  /* 低电平 = ACK */
    SCL_L(); i2c_delay();
    return ack;
}

void SoftI2C_SendByte(uint8_t byte)
{
    for (uint8_t i = 0; i < 8; i++) {
        if (byte & 0x80) SDA_H(); else SDA_L();
        byte <<= 1;
        i2c_delay();
        SCL_H(); i2c_delay();
        SCL_L(); i2c_delay();
    }
}

void SoftI2C_WriteReg(uint8_t addr, uint8_t reg, uint8_t data)
{
    SoftI2C_Start();
    SoftI2C_SendByte(addr);
    SoftI2C_WaitAck();
    SoftI2C_SendByte(reg);
    SoftI2C_WaitAck();
    SoftI2C_SendByte(data);
    SoftI2C_WaitAck();
    SoftI2C_Stop();
}

void SoftI2C_WriteBytes(uint8_t addr, uint8_t reg, const uint8_t *buf, uint16_t len)
{
    SoftI2C_Start();
    SoftI2C_SendByte(addr);
    SoftI2C_WaitAck();
    SoftI2C_SendByte(reg);
    SoftI2C_WaitAck();
    for (uint16_t i = 0; i < len; i++) {
        SoftI2C_SendByte(buf[i]);
        SoftI2C_WaitAck();
    }
    SoftI2C_Stop();
}
