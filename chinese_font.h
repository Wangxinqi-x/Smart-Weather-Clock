#ifndef __CHINESE_FONT_H
#define __CHINESE_FONT_H

#include "st7735.h"

// 汉字索引枚举（对应字模顺序）
typedef enum {
    CH_HE = 0,      // 合
    CH_FEI,         // 肥
    CH_QING,        // 晴
    CH_XIAO,        // 魈
    CH_YU,          // 雨
    CH_YUN,         // 云
    CH_XUE,         // 雪
    CH_TIAN,        // 天
    CH_KAI,         // 开
    CH_XIN          // 心
} ChineseChar_t;

// 字模数据（16x16，纵向取模，32字节/汉字）
extern const uint8_t chinese_font[10][32];

// 显示单个汉字（背景色自动使用黑色）
void LCD_ShowChineseChar(uint8_t x, uint8_t y, ChineseChar_t index, uint16_t color);

// 显示中文字符串（支持“合肥”“晴”“魈”“雨”“云”“雪”“天天开心”等）
void LCD_ShowChineseString(uint8_t x, uint8_t y, const char *str, uint16_t color);

#endif
