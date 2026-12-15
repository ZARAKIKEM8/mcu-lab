/**
  ******************************************************************************
  * @file    motor.h
  * @brief   TB6612FNG 双路电机驱动（速度 -1000 ~ +1000，正数 = 车头方向前进）
  ******************************************************************************
  */

#ifndef __MOTOR_H
#define __MOTOR_H

#include "main.h"

typedef enum {
    MOTOR_L = 0,     /* A 路，左轮 */
    MOTOR_R = 1      /* B 路，右轮 */
} MotorId;

void Motor_Init(void);
void Motor_SetSpeed(MotorId id, int16_t speed);
void Motor_SetBoth(int16_t left, int16_t right);
void Motor_Stop(void);          /* 滑行停止：PWM=0，方向脚全低 */
void Motor_Brake(void);         /* 刹车：两方向脚同时拉高 */
void Motor_Enable(uint8_t en);  /* STBY 使能 */

#endif /* __MOTOR_H */
