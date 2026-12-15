/**
  ******************************************************************************
  * @file    soft_i2c.h
  * @brief   软件 I2C（PB8=SCL, PB9=SDA），用于驱动 OLED
  ******************************************************************************
  */

#ifndef __SOFT_I2C_H
#define __SOFT_I2C_H

#include "main.h"

void SoftI2C_Init(void);
void SoftI2C_Start(void);
void SoftI2C_Stop(void);
uint8_t SoftI2C_WaitAck(void);
void SoftI2C_SendByte(uint8_t byte);
void SoftI2C_WriteReg(uint8_t addr, uint8_t reg, uint8_t data);
void SoftI2C_WriteBytes(uint8_t addr, uint8_t reg, const uint8_t *buf, uint16_t len);

#endif
