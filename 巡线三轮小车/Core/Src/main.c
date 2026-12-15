/**
  ******************************************************************************
  * @file    main.c
  * @brief   巡线三轮小车
  *          硬件：STM32F103C8T6 + TB6612FNG + 八路循迹 + SSD1306 + 2x MG310
  *          控制：八路数字量加权求偏差 -> PD -> 左右轮差速
  ******************************************************************************
  */

#include "main.h"
#include "soft_i2c.h"
#include "ssd1306.h"
#include "motor.h"
#include "track.h"
#include <stdio.h>

/* ---------------- 句柄 ---------------- */
TIM_HandleTypeDef htim3;   /* 双路 PWM */

/* ---------------- 小车状态 ---------------- */
typedef enum {
    ST_WAIT = 0,
    ST_RUN,
    ST_LOST,
    ST_STOP
} CarState;

/* ---------------- 函数声明 ---------------- */
static void UI_Draw(CarState st, uint8_t raw, int16_t err, uint8_t cnt,
                    int16_t l, int16_t r, uint32_t sec);
static const char *StateText(CarState st);

/* ==========================================================================
 *  主函数
 * ========================================================================== */
int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();          /* 循迹输入 / 电机方向 / STBY / LED */
    MX_TIM3_Init();          /* PWMA + PWMB */
    SoftI2C_Init();
    OLED_Init();
    Motor_Init();            /* 拉高 STBY，启动 PWM 通道 */
    Track_Init();

    /* ---------------- 上电倒计时：留时间把车摆到起跑线上 ---------------- */
    for (uint8_t sec = 3; sec > 0; sec--) {
        char b[2];
        b[0] = (char)('0' + sec);
        b[1] = '\0';

        OLED_Clear();
        OLED_ShowString(0, 0, "LINE FOLLOWER");
        OLED_ShowString(0, 2, "START IN");
        OLED_ShowString(84, 2, b);
        OLED_ShowString(0, 5, "PUT CAR ON LINE");
        OLED_Refresh();
        HAL_Delay(1000);
    }

    uint32_t t_ctrl  = HAL_GetTick();
    uint32_t t_oled  = t_ctrl;
    uint32_t t_lost  = t_ctrl;
    uint32_t t_start = HAL_GetTick();

    int32_t   last_err = 0;
    int16_t   pwmL = 0, pwmR = 0;
    int16_t   err = 0;
    uint8_t   raw = 0;
    uint8_t   cnt = 0;
    CarState  state = ST_RUN;

    for (;;) {
        uint32_t now = HAL_GetTick();

        /* ============ 5ms 控制周期 ============ */
        if (now - t_ctrl >= CTRL_PERIOD_MS) {
            t_ctrl = now;

            raw = Track_ReadRaw();
            err = Track_CalcError(raw, &cnt);

            if (state != ST_STOP) {
                if (cnt == 0) {
                    /* ---------- 全白：丢线 ---------- */
                    if (state != ST_LOST) {
                        state = ST_LOST;
                        t_lost = now;
                    }
                    if (now - t_lost > LOST_TIMEOUT_MS) {
                        /* 找不回线：停车保护，避免小车冲出去 */
                        state = ST_STOP;
                        Motor_Stop();
                        pwmL = 0;
                        pwmR = 0;
                    } else {
                        /* 按最后看到线的方向原地转，把线扫回来 */
                        int16_t dir = (last_err >= 0) ? 1 : -1;
                        pwmL = (int16_t)(-dir * LOST_TURN_SPEED);
                        pwmR = (int16_t)( dir * LOST_TURN_SPEED);
                        Motor_SetBoth(pwmL, pwmR);
                    }
                } else {
                    /* ---------- 看到线：PD 差速 ---------- */
                    state = ST_RUN;

                    int32_t steer;
                    if (cnt >= 6) {
                        /* 6 路以上同时压线：十字路口或起跑横线 -> 直行 */
                        steer = 0;
                    } else {
                        int32_t d = (int32_t)err - last_err;
                        steer = ((int32_t)KP_X100 * err + (int32_t)KD_X100 * d) / 100;
                        last_err = err;
                    }
                    if (steer >  TURN_DIFF_LIMIT) steer =  TURN_DIFF_LIMIT;
                    if (steer < -TURN_DIFF_LIMIT) steer = -TURN_DIFF_LIMIT;

                    int32_t l = (int32_t)BASE_SPEED + steer;
                    int32_t r = (int32_t)BASE_SPEED - steer;
                    if (l >  SPEED_LIMIT) l =  SPEED_LIMIT;
                    if (l < -SPEED_LIMIT) l = -SPEED_LIMIT;
                    if (r >  SPEED_LIMIT) r =  SPEED_LIMIT;
                    if (r < -SPEED_LIMIT) r = -SPEED_LIMIT;

                    pwmL = (int16_t)l;
                    pwmR = (int16_t)r;
                    Motor_SetBoth(pwmL, pwmR);
                }
            }

            /* 心跳灯：500ms 亮 / 500ms 灭（PC13 低电平点亮） */
            if ((now % 1000) < 500) {
                HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_RESET);
            } else {
                HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_SET);
            }
        }

        /* ============ 屏幕刷新 ============ */
        if (now - t_oled >= OLED_PERIOD_MS) {
            t_oled = now;
            UI_Draw(state, raw, err, cnt, pwmL, pwmR, (now - t_start) / 1000);
        }
    }
}

/* ==========================================================================
 *  屏幕：一屏把调试要看的都放上
 *   y0  LINE-FOLLOW RUN        y1  E:  +123 N:3
 *   y2  L: 450 R: 430          y4~5 八格传感器条
 *   y6  0110 0000              y7  T:12s  P:55 D:320
 * ========================================================================== */
static void UI_Draw(CarState st, uint8_t raw, int16_t err, uint8_t cnt,
                    int16_t l, int16_t r, uint32_t sec)
{
    char line[24];

    OLED_Clear();

    snprintf(line, sizeof(line), "LINE-FOLLOW %s", StateText(st));
    OLED_ShowString(0, 0, line);

    snprintf(line, sizeof(line), "E:%+6d N:%d", err, cnt);
    OLED_ShowString(0, 1, line);

    snprintf(line, sizeof(line), "L:%+5d R:%+5d", l, r);
    OLED_ShowString(0, 2, line);

    /* 八格传感器条：每格 12x16 像素，间隔 2 像素 */
    for (uint8_t i = 0; i < 8; i++) {
        if (raw & (uint8_t)(1u << i)) {
            OLED_FillRect((uint8_t)(9 + i * 14), 4, 12, 2);
        }
    }

    /* 8 位数字 + 参数回显 */
    Track_ToText(raw, line);
    OLED_ShowString(40, 6, line);

    snprintf(line, sizeof(line), "T:%lus P:%d D:%d", (unsigned long)sec, KP_X100, KD_X100);
    OLED_ShowString(0, 7, line);

    OLED_Refresh();
}

static const char *StateText(CarState st)
{
    switch (st) {
    case ST_RUN:  return "RUN ";
    case ST_LOST: return "LOST";
    case ST_STOP: return "STOP";
    default:      return "WAIT";
    }
}

/* ==========================================================================
 *  时钟：HSE 8MHz -> PLL x9 = 72MHz
 * ========================================================================== */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) {
        Error_Handler();
    }
}

/* ==========================================================================
 *  GPIO
 * ========================================================================== */
void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    /* ---------- 八路循迹：上拉输入 ---------- */
    GPIO_InitStruct.Pin  = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3
                         | GPIO_PIN_4 | GPIO_PIN_5;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin  = GPIO_PIN_0 | GPIO_PIN_1;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* ---------- 电机方向脚 + STBY：推挽输出 ---------- */
    GPIO_InitStruct.Pin   = GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12
                          | GPIO_PIN_13 | GPIO_PIN_14;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13,
                      GPIO_PIN_RESET);
    HAL_GPIO_WritePin(STBY_GPIO_Port, STBY_Pin, GPIO_PIN_RESET);   /* 上电先待机 */

    /* ---------- 板载 LED：开漏输出，高电平熄灭 ---------- */
    GPIO_InitStruct.Pin  = LED_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    HAL_GPIO_Init(LED_GPIO_Port, &GPIO_InitStruct);
    HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_SET);
}

/* ==========================================================================
 *  TIM3：PWMA(PB 无) —— PA6 = CH1，PA7 = CH2，1kHz
 *  72MHz / (71+1) / (999+1) = 1kHz
 * ========================================================================== */
void MX_TIM3_Init(void)
{
    TIM_ClockConfigTypeDef  sClockSourceConfig = {0};
    TIM_MasterConfigTypeDef sMasterConfig = {0};
    TIM_OC_InitTypeDef      sConfigOC = {0};

    htim3.Instance = TIM3;
    htim3.Init.Prescaler         = 71;
    htim3.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim3.Init.Period            = 999;
    htim3.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    if (HAL_TIM_Base_Init(&htim3) != HAL_OK) {
        Error_Handler();
    }

    sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
    if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK) {
        Error_Handler();
    }

    if (HAL_TIM_PWM_Init(&htim3) != HAL_OK) {
        Error_Handler();
    }

    sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
    sMasterConfig.MasterSlaveMode     = TIM_MASTERSLAVEMODE_DISABLE;
    if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK) {
        Error_Handler();
    }

    sConfigOC.OCMode     = TIM_OCMODE_PWM1;
    sConfigOC.Pulse      = 0;
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;

    if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK) {
        Error_Handler();
    }
    if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_2) != HAL_OK) {
        Error_Handler();
    }
}

/* ==========================================================================
 *  错误处理
 * ========================================================================== */
void Error_Handler(void)
{
    __disable_irq();
    while (1) {
    }
}
