/**
  ******************************************************************************
  * @file    track.c
  * @brief   八路循迹模块读取与偏差计算
  *          X1 在车头正前方最左，X8 最右（装反了就把 main.h 里 TRACK_REVERSE 改 1）
  ******************************************************************************
  */

#include "track.h"

static GPIO_TypeDef *const s_port[8] = {
    TRK1_GPIO_Port, TRK2_GPIO_Port, TRK3_GPIO_Port, TRK4_GPIO_Port,
    TRK5_GPIO_Port, TRK6_GPIO_Port, TRK7_GPIO_Port, TRK8_GPIO_Port
};

static const uint16_t s_pin[8] = {
    TRK1_Pin, TRK2_Pin, TRK3_Pin, TRK4_Pin,
    TRK5_Pin, TRK6_Pin, TRK7_Pin, TRK8_Pin
};

/* 位置权重：最左 -7，最右 +7，间隔 2 —— 换算后偏差范围 ±700 */
static const int8_t s_weight[8] = { -7, -5, -3, -1, 1, 3, 5, 7 };

void Track_Init(void)
{
    /* 传感器模块上电后需要几毫秒稳定，这里留一点时间 */
    HAL_Delay(5);
}

uint8_t Track_ReadRaw(void)
{
    uint8_t raw = 0;

    for (uint8_t i = 0; i < 8; i++) {
        GPIO_PinState st = HAL_GPIO_ReadPin(s_port[i], s_pin[i]);

#if TRACK_ACTIVE_HIGH
        if (st == GPIO_PIN_SET) {
            raw |= (uint8_t)(1u << i);
        }
#else
        if (st == GPIO_PIN_RESET) {
            raw |= (uint8_t)(1u << i);
        }
#endif
    }
    return raw;
}

int16_t Track_CalcError(uint8_t raw, uint8_t *count)
{
    int32_t sum = 0;
    uint8_t n = 0;

    for (uint8_t i = 0; i < 8; i++) {
        if (raw & (uint8_t)(1u << i)) {
            int8_t w = s_weight[i];
#if TRACK_REVERSE
            w = (int8_t)(-w);
#endif
            sum += w;
            n++;
        }
    }

    if (count != 0) {
        *count = n;
    }
    if (n == 0) {
        return 0;               /* 全白：丢线，由调用方处理 */
    }
    return (int16_t)(sum * 100 / (int32_t)n);
}

void Track_ToText(uint8_t raw, char *buf)
{
    for (uint8_t i = 0; i < 8; i++) {
        buf[i] = (raw & (uint8_t)(1u << i)) ? '1' : '0';
    }
    buf[8] = '\0';
}
