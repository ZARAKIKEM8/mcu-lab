/**
  ******************************************************************************
  * @file    track.h
  * @brief   八路循迹模块：读原始电平 + 加权偏差计算
  ******************************************************************************
  */

#ifndef __TRACK_H
#define __TRACK_H

#include "main.h"

/* 模块上电前的电平稳定时间 */
void Track_Init(void);

/* 读 8 路原始状态，bit0 = X1 ... bit7 = X8（1 = 压到黑线） */
uint8_t Track_ReadRaw(void);

/* 由原始值算偏差：
 *   返回值 -700(线在最左) ~ +700(线在最右)，count 返回压线传感器个数
 *   count == 0 表示全白（丢线），此时返回值无意义
 */
int16_t Track_CalcError(uint8_t raw, uint8_t *count);

/* 方便调试：把 raw 转成 "01100000" 这样的 8 字符串（调用方给 9 字节缓冲） */
void Track_ToText(uint8_t raw, char *buf);

#endif /* __TRACK_H */
