#ifndef __ST7735_H
#define __ST7735_H

#include "main.h"

// Pin definitions (configured in CubeMX)
#define LCD_CS_PORT     GPIOB
#define LCD_CS_PIN      GPIO_PIN_0
#define LCD_DC_PORT     GPIOB
#define LCD_DC_PIN      GPIO_PIN_1
#define LCD_RES_PORT    GPIOB
#define LCD_RES_PIN     GPIO_PIN_10
#define LCD_BLK_PORT    GPIOA
#define LCD_BLK_PIN     GPIO_PIN_8

#define LCD_CS_LOW()    HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_RESET)
#define LCD_CS_HIGH()   HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_SET)
#define LCD_DC_LOW()    HAL_GPIO_WritePin(LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_RESET)
#define LCD_DC_HIGH()   HAL_GPIO_WritePin(LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_SET)
#define LCD_RES_LOW()   HAL_GPIO_WritePin(LCD_RES_PORT, LCD_RES_PIN, GPIO_PIN_RESET)
#define LCD_RES_HIGH()  HAL_GPIO_WritePin(LCD_RES_PORT, LCD_RES_PIN, GPIO_PIN_SET)
#define LCD_BLK_ON()    HAL_GPIO_WritePin(LCD_BLK_PORT, LCD_BLK_PIN, GPIO_PIN_SET)
#define LCD_BLK_OFF()   HAL_GPIO_WritePin(LCD_BLK_PORT, LCD_BLK_PIN, GPIO_PIN_RESET)

// Color definitions (16-bit RGB565) - using ST7735 compatible names
#define ST7735_BLACK   0x0000
#define ST7735_WHITE   0xFFFF
#define ST7735_RED     0xF800
#define ST7735_GREEN   0x07E0
#define ST7735_BLUE    0x001F
#define ST7735_YELLOW  0xFFE0
#define ST7735_CYAN    0x07FF
#define ST7735_MAGENTA 0xF81F
#define ST7735_ORANGE  0xFD20

// Backward compatible aliases (for existing code)
#define BLACK   ST7735_BLACK
#define WHITE   ST7735_WHITE
#define RED     ST7735_RED
#define GREEN   ST7735_GREEN
#define BLUE    ST7735_BLUE
#define YELLOW  ST7735_YELLOW
#define CYAN    ST7735_CYAN
#define MAGENTA ST7735_MAGENTA
#define ORANGE  ST7735_ORANGE

// Screen dimensions
#define LCD_WIDTH   128
#define LCD_HEIGHT  128

// Function prototypes
void LCD_Init(void);
void LCD_Clear(uint16_t color);
void LCD_DrawPoint(uint8_t x, uint8_t y, uint16_t color);
void LCD_Fill(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint16_t color);

// Text display functions
void LCD_SetTextColor(uint16_t color);
void LCD_SetBackColor(uint16_t color);
void LCD_ShowString(uint8_t x, uint8_t y, char *str);

#endif
