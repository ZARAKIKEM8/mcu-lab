/**
  ******************************************************************************
  * @file    motor.c
  * @brief   TB6612FNG 双路电机驱动
  *          速度约定：正数 = 车头方向前进，负数 = 后退，0 = 滑行
  ******************************************************************************
  */

#include "motor.h"

/* 把 -1000..+1000 翻译成 IN1/IN2 方向 + PWM 占空比 */
static void set_one(uint32_t ch,
                    GPIO_TypeDef *p1, uint16_t pin1,
                    GPIO_TypeDef *p2, uint16_t pin2,
                    int16_t speed, uint8_t invert)
{
    if (invert) {
        speed = -speed;
    }

    if (speed > 0) {
        HAL_GPIO_WritePin(p1, pin1, GPIO_PIN_SET);
        HAL_GPIO_WritePin(p2, pin2, GPIO_PIN_RESET);
    } else if (speed < 0) {
        HAL_GPIO_WritePin(p1, pin1, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(p2, pin2, GPIO_PIN_SET);
        speed = -speed;
    } else {
        HAL_GPIO_WritePin(p1, pin1, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(p2, pin2, GPIO_PIN_RESET);
    }

    if (speed > 1000) {
        speed = 1000;
    }
    __HAL_TIM_SET_COMPARE(&htim3, ch, (uint16_t)speed);
}

void Motor_Init(void)
{
    Motor_Enable(1);                                   /* STBY 先拉高 */
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
    Motor_Stop();
}

void Motor_Enable(uint8_t en)
{
    HAL_GPIO_WritePin(STBY_GPIO_Port, STBY_Pin, en ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void Motor_SetSpeed(MotorId id, int16_t speed)
{
    if (id == MOTOR_L) {
        set_one(PWMA_CHANNEL, AIN1_GPIO_Port, AIN1_Pin, AIN2_GPIO_Port, AIN2_Pin,
                speed, MOTOR_A_INVERT);
    } else {
        set_one(PWMB_CHANNEL, BIN1_GPIO_Port, BIN1_Pin, BIN2_GPIO_Port, BIN2_Pin,
                speed, MOTOR_B_INVERT);
    }
}

void Motor_SetBoth(int16_t left, int16_t right)
{
    Motor_SetSpeed(MOTOR_L, left);
    Motor_SetSpeed(MOTOR_R, right);
}

void Motor_Stop(void)
{
    Motor_SetBoth(0, 0);
}

void Motor_Brake(void)
{
    /* TB6612 刹车：同一路 IN1=IN2=1，电机绕组短接 */
    HAL_GPIO_WritePin(AIN1_GPIO_Port, AIN1_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(AIN2_GPIO_Port, AIN2_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(BIN1_GPIO_Port, BIN1_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(BIN2_GPIO_Port, BIN2_Pin, GPIO_PIN_SET);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 1000);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 1000);
}
