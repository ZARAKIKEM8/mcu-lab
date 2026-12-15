/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : 巡线三轮小车 —— STM32F103C8T6 + TB6612 + 八路循迹 + SSD1306
  *                   桂林理工大学 物电协会
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"

/* ==========================================================================
 *  引脚分配表（换硬件只改这一段 + 接线图）
 * ==========================================================================
 *   TB6612  PWM     PWMA -> PA6  (TIM3_CH1)      PWMB -> PA7  (TIM3_CH2)
 *   电机 A  方向     AIN1 -> PB10                 AIN2 -> PB11
 *   电机 B  方向     BIN1 -> PB12                 BIN2 -> PB13
 *   TB6612  使能     STBY -> PB14（高电平工作，低电平刹车/待机）
 *   八路循迹        X1..X8 -> PA0 PA1 PA2 PA3 PA4 PA5 PB0 PB1（内部上拉）
 *   OLED            SCL  -> PB8                  SDA  -> PB9（软件 I2C）
 *   板载 LED        PC13（心跳灯）
 * ========================================================================== */

/* ---------------- TB6612：A 路（左轮） ---------------- */
#define PWMA_TIM            htim3
#define PWMA_CHANNEL        TIM_CHANNEL_1
#define AIN1_Pin            GPIO_PIN_10
#define AIN1_GPIO_Port      GPIOB
#define AIN2_Pin            GPIO_PIN_11
#define AIN2_GPIO_Port      GPIOB

/* ---------------- TB6612：B 路（右轮） ---------------- */
#define PWMB_TIM            htim3
#define PWMB_CHANNEL        TIM_CHANNEL_2
#define BIN1_Pin            GPIO_PIN_12
#define BIN1_GPIO_Port      GPIOB
#define BIN2_Pin            GPIO_PIN_13
#define BIN2_GPIO_Port      GPIOB

/* ---------------- TB6612：待机/使能 ---------------- */
#define STBY_Pin            GPIO_PIN_14
#define STBY_GPIO_Port      GPIOB

/* 电机安装方向修正：
 * 车头朝前看，若某个轮子"前进"时反而倒转，把对应的宏改成 1 */
#define MOTOR_A_INVERT      0
#define MOTOR_B_INVERT      1

/* ---------------- 八路循迹 X1..X8 ---------------- */
#define TRK1_Pin            GPIO_PIN_0
#define TRK1_GPIO_Port      GPIOA
#define TRK2_Pin            GPIO_PIN_1
#define TRK2_GPIO_Port      GPIOA
#define TRK3_Pin            GPIO_PIN_2
#define TRK3_GPIO_Port      GPIOA
#define TRK4_Pin            GPIO_PIN_3
#define TRK4_GPIO_Port      GPIOA
#define TRK5_Pin            GPIO_PIN_4
#define TRK5_GPIO_Port      GPIOA
#define TRK6_Pin            GPIO_PIN_5
#define TRK6_GPIO_Port      GPIOA
#define TRK7_Pin            GPIO_PIN_0
#define TRK7_GPIO_Port      GPIOB
#define TRK8_Pin            GPIO_PIN_1
#define TRK8_GPIO_Port      GPIOB

/* 传感器电平：压到黑线时输出高电平填 1；若你的模块是"黑线输出低"，改 0 */
#define TRACK_ACTIVE_HIGH   1
/* X1 实际装在小车右侧时填 1（只影响转向方向，不影响丢线判断） */
#define TRACK_REVERSE       0

/* ---------------- OLED 软件 I2C ---------------- */
#define OLED_SCL_Pin        GPIO_PIN_8
#define OLED_SCL_GPIO_Port  GPIOB
#define OLED_SDA_Pin        GPIO_PIN_9
#define OLED_SDA_GPIO_Port  GPIOB

/* ---------------- 板载 LED ---------------- */
#define LED_Pin             GPIO_PIN_13
#define LED_GPIO_Port       GPIOC

/* ==========================================================================
 *  巡线可调参数（先按默认值跑，再按实际赛道微调）
 * ========================================================================== */
#define BASE_SPEED          450     /* 直道基础速度，0~1000（1000 = 100% 占空比） */
#define SPEED_LIMIT         900     /* 单轮速度上限 */
#define TURN_DIFF_LIMIT     700     /* 差速上限，防止原地打转 */
#define KP_X100             55      /* 比例系数 P，实际值 = 55/100 = 0.55 */
#define KD_X100             320     /* 微分系数 D，实际值 = 320/100 = 3.20 */
#define LOST_TURN_SPEED     340     /* 丢线后原地找线速度 */
#define LOST_TIMEOUT_MS     900     /* 丢线超过这么久就停车保护 */
#define START_DELAY_MS      3000    /* 上电倒计时（留时间摆车） */
#define CTRL_PERIOD_MS      5       /* 控制周期 5ms = 200Hz */
#define OLED_PERIOD_MS      120     /* 屏幕刷新周期 */

/* ---------------- 句柄 ---------------- */
extern TIM_HandleTypeDef htim3;     /* 双路 PWM */

/* ---------------- 系统函数 ---------------- */
void SystemClock_Config(void);
void MX_GPIO_Init(void);
void MX_TIM3_Init(void);
void Error_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
