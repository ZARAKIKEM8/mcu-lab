/**
  ******************************************************************************
  * @file    ssd1306.h
  * @brief   0.96" OLED SSD1306 128x64 驱动（软件 I2C，6x8 字体）
  ******************************************************************************
  */

#ifndef __SSD1306_H
#define __SSD1306_H

#include "main.h"

#define SSD1306_I2C_ADDR   0x78   /* 0x3C << 1 */

void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowChar(uint8_t x, uint8_t y, char ch);
void OLED_ShowString(uint8_t x, uint8_t y, const char *str);
void OLED_ShowNum(uint8_t x, uint8_t y, int32_t num, uint8_t len);
void OLED_Refresh(void);
/* 填充矩形（页对齐）：x 列坐标，page 起始页(0~7)，w 宽，h_pages 高（页数） */
void OLED_FillRect(uint8_t x, uint8_t page, uint8_t w, uint8_t h_pages);

#endif
