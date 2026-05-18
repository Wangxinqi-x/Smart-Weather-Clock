/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : 天气时钟 - 地名右对齐版
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "rtc.h"
#include "spi.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "st7735.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  128

// 布局坐标
#define Y_TOP          2
#define Y_WEATHER_AREA 24          // 天气图标+温度区域起始Y
#define Y_TIME         76          // 大时间Y
#define Y_BOTTOM_TEXT  110         // 底部文字Y

#define X_CALENDAR     2
#define X_DATE         12
#define X_WEATHER_TEXT 90

#define X_ICON         4
#define X_TEMP         40          // 温度X（左侧）
#define X_CITY         86          // 城市名X（最右边，右对齐）
#define Y_CITY         (Y_WEATHER_AREA + 36) // 城市名Y（与温度下方对齐）

#define X_TIME_CENTER  (SCREEN_WIDTH - 8*16)/2
#define X_BOTTOM_TEXT  0

#define COLOR_BG       BLACK
#define COLOR_DATE     YELLOW
#define COLOR_WEATHER_TEXT CYAN
#define COLOR_TIME     GREEN
#define COLOR_TEMP     BLUE
#define COLOR_CITY     WHITE
#define COLOR_BOTTOM_TEXT MAGENTA
#define COLOR_WEATHER  ORANGE

// 天气代码
#define WEATHER_SUN       0
#define WEATHER_CLOUD     1
#define WEATHER_OVERCAST  2
#define WEATHER_RAIN      3
#define WEATHER_SNOW      4
#define WEATHER_FOG       5
#define WEATHER_THUNDER   6
#define WEATHER_HAIL      7

const char* weather_desc[] = {
    "Sunny", "Cloudy", "Overcast", "Rain", "Snow", "Fog", "Thunder", "Hail"
};

/* USER CODE END PD */

char line_buf[32];

// UART 接收
volatile uint8_t rx_byte = 0;
uint8_t rx_buffer[64];
volatile uint8_t rx_index = 0;
volatile uint8_t time_updated = 0;
char ntp_time_str[20] = "14:32:05";
char ntp_date_str[12] = "04-16";
int ntp_year = 2026, ntp_month = 4, ntp_day = 16;

// 天气数据
typedef struct {
    char city_pinyin[16];
    char temp[6];
    int8_t code;
    uint8_t valid;
} WeatherData;

WeatherData current_weather = {"hefei", "--", 0, 0};
volatile uint8_t weather_updated = 0;

// 函数声明
void SystemClock_Config(void);
void LCD_InitUI(void);
void DWT_Init(void);
void LCD_ShowLargeTime(uint8_t x, uint8_t y, char *time);
void LCD_ShowLargeTemp(uint8_t x, uint8_t y, char *temp_str, uint16_t color);
void LCD_DrawCalendarIcon(uint8_t x, uint8_t y, uint16_t color);
void LCD_DrawBigSun(uint8_t x, uint8_t y, uint16_t color);
void LCD_DrawBigCloud(uint8_t x, uint8_t y, uint16_t color);
void LCD_DrawBigRain(uint8_t x, uint8_t y, uint16_t color);
void LCD_DrawBigSnow(uint8_t x, uint8_t y, uint16_t color);
void LCD_DrawBigThunder(uint8_t x, uint8_t y, uint16_t color);
void LCD_DrawBigFog(uint8_t x, uint8_t y, uint16_t color);
void LCD_DrawBigWeatherIcon(uint8_t x, uint8_t y, int8_t code, uint16_t color);
static void UART1_Restart_Receive(void);
int GetWeekDay(int year, int month, int day);
void ShowLocationName(const char *pinyin, uint8_t x, uint8_t y, uint16_t color);

void ShowLocationName(const char *pinyin, uint8_t x, uint8_t y, uint16_t color) {
    char display[16];
    strcpy(display, pinyin);
    if (display[0] >= 'a' && display[0] <= 'z') display[0] -= 32;
    LCD_ShowString(x, y, display);
}

int GetWeekDay(int year, int month, int day) {
    if (month == 1 || month == 2) { month += 12; year--; }
    int c = year / 100;
    int y = year % 100;
    int week = (y + y/4 + c/4 - 2*c + 26*(month+1)/10 + day - 1) % 7;
    return (week + 7) % 7;
}

static void DWT_Init(void) {
    if (!(CoreDebug->DEMCR & CoreDebug_DEMCR_TRCENA_Msk)) {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CYCCNT = 0;
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    }
}

// 16x32 大字体：0-9数字，索引10冒号，索引11℃
static const uint16_t large_font[12][32] = {
    // 0
    {0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x07E0,0x0FF0,0x1C38,0x381C,0x300C,0x700E,0x6006,0x6006,0x6006,0x6006,0x6006,0x6006,0x6006,0x6006,0x700E,0x300C,0x381C,0x1C38,0x0FF0,0x07E0,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
    // 1
    {0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0300,0x0780,0x0F80,0x1F80,0x3300,0x0300,0x0300,0x0300,0x0300,0x0300,0x0300,0x0300,0x0300,0x0300,0x0300,0x0300,0x0300,0x0300,0x3FFC,0x3FFC,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
    // 2
    {0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0FF0,0x1FF8,0x3C1C,0x700E,0x6006,0x0006,0x0006,0x000C,0x0018,0x0030,0x0060,0x00C0,0x0180,0x0300,0x0600,0x0C00,0x1800,0x3000,0x7FFE,0x7FFE,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
    // 3
    {0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0FF0,0x1FF8,0x381C,0x700E,0x6006,0x0006,0x0006,0x001C,0x07F0,0x07F0,0x001C,0x0006,0x0006,0x0006,0x6006,0x700E,0x381C,0x1FF8,0x0FF0,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
    // 4
    {0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0030,0x0070,0x00F0,0x01F0,0x0330,0x0630,0x0C30,0x1830,0x3030,0x6030,0x7FFE,0x7FFE,0x0030,0x0030,0x0030,0x0030,0x0030,0x0030,0x0030,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
    // 5
    {0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x3FFC,0x3FFC,0x3000,0x3000,0x3000,0x3000,0x3FF0,0x3FF8,0x301C,0x300E,0x0006,0x0006,0x0006,0x0006,0x6006,0x700E,0x381C,0x1FF8,0x0FF0,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
    // 6
    {0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x03F0,0x0FFC,0x1C0E,0x3006,0x6000,0x6000,0x6000,0x6FF0,0x7FFC,0x781E,0x700E,0x6006,0x6006,0x6006,0x6006,0x700E,0x381C,0x1FF8,0x07E0,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
    // 7
    {0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x7FFE,0x7FFE,0x0006,0x0006,0x000C,0x000C,0x0018,0x0018,0x0030,0x0030,0x0060,0x0060,0x00C0,0x00C0,0x0180,0x0180,0x0300,0x0300,0x0600,0x0600,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
    // 8
    {0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x07E0,0x1FF8,0x381C,0x700E,0x6006,0x6006,0x6006,0x381C,0x1FF8,0x1FF8,0x381C,0x700E,0x6006,0x6006,0x6006,0x700E,0x381C,0x1FF8,0x07E0,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
    // 9
    {0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x07E0,0x1FF8,0x381C,0x700E,0x6006,0x6006,0x6006,0x6006,0x700E,0x381E,0x1FFE,0x0FF6,0x0006,0x0006,0x0006,0x000C,0x3818,0x1FF0,0x07C0,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
    // 10: 冒号
    {0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0180,0x0180,0x0000,0x0000,0x0000,0x0000,0x0180,0x0180,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},
    // 11: ℃
    {0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x07E0,0x0FF0,0x1C38,0x381C,0x300C,0x700E,0x6006,0x6006,0x6006,0x6000,0x6000,0x6000,0x6000,0x6000,0x700E,0x300C,0x381C,0x1C38,0x0FF0,0x07E0,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000}
};

void LCD_ShowLargeTime(uint8_t x, uint8_t y, char *time) {
    for (uint8_t i = 0; i < 8; i++) {
        uint8_t ch = time[i];
        uint8_t idx = (ch >= '0' && ch <= '9') ? ch - '0' : (ch == ':' ? 10 : 0);
        const uint16_t *glyph = large_font[idx];
        for (uint8_t row = 0; row < 32; row++) {
            uint16_t line = glyph[row];
            for (uint8_t col = 0; col < 16; col++) {
                if (line & (0x8000 >> col)) {
                    LCD_DrawPoint(x + i*16 + col, y + row, COLOR_TIME);
                }
            }
        }
    }
}

// 显示温度：数字 + ℃ 符号
void LCD_ShowLargeTemp(uint8_t x, uint8_t y, char *temp_str, uint16_t color) {
    // 先显示数字
    for (uint8_t i = 0; i < strlen(temp_str); i++) {
        uint8_t ch = temp_str[i];
        if (ch >= '0' && ch <= '9') {
            uint8_t idx = ch - '0';
            const uint16_t *glyph = large_font[idx];
            for (uint8_t row = 0; row < 32; row++) {
                uint16_t line = glyph[row];
                for (uint8_t col = 0; col < 16; col++) {
                    if (line & (0x8000 >> col)) {
                        LCD_DrawPoint(x + i*16 + col, y + row, color);
                    }
                }
            }
        }
    }
    // 然后显示 ℃ 符号（位置在数字右侧）
    uint8_t num_len = strlen(temp_str);
    const uint16_t *glyph = large_font[11];
    for (uint8_t row = 0; row < 32; row++) {
        uint16_t line = glyph[row];
        for (uint8_t col = 0; col < 16; col++) {
            if (line & (0x8000 >> col)) {
                LCD_DrawPoint(x + num_len*16 + col, y + row, color);
            }
        }
    }
}

// 小日历图标（8x8）
void LCD_DrawCalendarIcon(uint8_t x, uint8_t y, uint16_t color) {
    for (int8_t i = 0; i < 8; i++) {
        LCD_DrawPoint(x+i, y, color);
        LCD_DrawPoint(x+i, y+7, color);
    }
    for (int8_t i = 0; i < 8; i++) {
        LCD_DrawPoint(x, y+i, color);
        LCD_DrawPoint(x+7, y+i, color);
    }
    LCD_DrawPoint(x+2, y-1, color);
    LCD_DrawPoint(x+5, y-1, color);
    for (int8_t i = 1; i < 7; i++) LCD_DrawPoint(x+i, y+3, color);
}

// 大天气图标（32x32）略...
void LCD_DrawBigSun(uint8_t x, uint8_t y, uint16_t color) {
    for (int8_t dx = -10; dx <= 10; dx++)
        for (int8_t dy = -10; dy <= 10; dy++)
            if (dx*dx + dy*dy <= 100) LCD_DrawPoint(x+16+dx, y+16+dy, color);
    for (int8_t i = -12; i <= 12; i++) {
        if (abs(i) > 10) {
            LCD_DrawPoint(x+16+i, y+16-13, color);
            LCD_DrawPoint(x+16+i, y+16+13, color);
            LCD_DrawPoint(x+16-13, y+16+i, color);
            LCD_DrawPoint(x+16+13, y+16+i, color);
        }
    }
}
void LCD_DrawBigCloud(uint8_t x, uint8_t y, uint16_t color) {
    for (int8_t dx = -12; dx <= 12; dx++)
        for (int8_t dy = -8; dy <= 8; dy++)
            if (dx*dx + dy*dy <= 64) LCD_DrawPoint(x+16+dx-6, y+16+dy, color);
    for (int8_t dx = -10; dx <= 10; dx++)
        for (int8_t dy = -10; dy <= 10; dy++)
            if (dx*dx + dy*dy <= 100) LCD_DrawPoint(x+16+dx+6, y+16+dy-2, color);
    for (int8_t dx = -10; dx <= 10; dx++)
        for (int8_t dy = -10; dy <= 10; dy++)
            if (dx*dx + dy*dy <= 100) LCD_DrawPoint(x+16+dx-6, y+16+dy-2, color);
    for (int8_t i = -14; i <= 14; i++) LCD_DrawPoint(x+16+i, y+16+8, color);
}
void LCD_DrawBigRain(uint8_t x, uint8_t y, uint16_t color) {
    LCD_DrawBigCloud(x, y, color);
    for (int8_t i = -8; i <= 8; i+=3)
        for (int8_t j = 0; j < 4; j++) {
            LCD_DrawPoint(x+16+i, y+16+10+j, color);
            LCD_DrawPoint(x+16+i-1, y+16+11+j, color);
            LCD_DrawPoint(x+16+i+1, y+16+11+j, color);
        }
}
void LCD_DrawBigSnow(uint8_t x, uint8_t y, uint16_t color) {
    LCD_DrawBigCloud(x, y, color);
    for (int8_t i = -8; i <= 8; i+=3)
        for (int8_t j = 0; j < 3; j++) {
            LCD_DrawPoint(x+16+i, y+16+10+j*2, color);
            LCD_DrawPoint(x+16+i-1, y+16+10+j*2+1, color);
            LCD_DrawPoint(x+16+i+1, y+16+10+j*2+1, color);
        }
}
void LCD_DrawBigThunder(uint8_t x, uint8_t y, uint16_t color) {
    LCD_DrawBigRain(x, y, color);
    for (int8_t i = 0; i < 10; i++) {
        LCD_DrawPoint(x+16-5+i, y+16+8+i, color);
        LCD_DrawPoint(x+16-3+i, y+16+10+i, color);
    }
}
void LCD_DrawBigFog(uint8_t x, uint8_t y, uint16_t color) {
    for (int8_t i = -10; i <= 10; i++) {
        LCD_DrawPoint(x+16+i, y+16-4, color);
        LCD_DrawPoint(x+16+i, y+16, color);
        LCD_DrawPoint(x+16+i, y+16+4, color);
    }
}
void LCD_DrawBigWeatherIcon(uint8_t x, uint8_t y, int8_t code, uint16_t color) {
    switch(code) {
        case WEATHER_SUN:      LCD_DrawBigSun(x, y, color); break;
        case WEATHER_CLOUD:
        case WEATHER_OVERCAST: LCD_DrawBigCloud(x, y, color); break;
        case WEATHER_RAIN:     LCD_DrawBigRain(x, y, color); break;
        case WEATHER_THUNDER:  LCD_DrawBigThunder(x, y, color); break;
        case WEATHER_SNOW:     LCD_DrawBigSnow(x, y, color); break;
        case WEATHER_FOG:      LCD_DrawBigFog(x, y, color); break;
        default:               LCD_DrawBigCloud(x, y, color); break;
    }
}

// printf 重定向
#ifdef __GNUC__
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#else
#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif
PUTCHAR_PROTOTYPE {
    HAL_UART_Transmit(&huart1, (uint8_t*)&ch, 1, HAL_MAX_DELAY);
    return ch;
}

static void UART1_Restart_Receive(void) {
    if (HAL_UART_GetState(&huart1) == HAL_UART_STATE_READY || 
        HAL_UART_GetState(&huart1) == HAL_UART_STATE_BUSY_RX) {
        HAL_UART_Receive_IT(&huart1, (uint8_t*)&rx_byte, 1);
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART1) {
        uint8_t received_byte = rx_byte;
        if (received_byte == '\n' || received_byte == '\r') {
            if (rx_index > 0) {
                rx_buffer[rx_index] = '\0';
                if (strncmp((char*)rx_buffer, "[NTP]", 5) == 0) {
                    char *time_ptr = (char*)&rx_buffer[5];
                    if (strlen(time_ptr) >= 19) {
                        ntp_time_str[0] = time_ptr[11];
                        ntp_time_str[1] = time_ptr[12];
                        ntp_time_str[2] = ':';
                        ntp_time_str[3] = time_ptr[14];
                        ntp_time_str[4] = time_ptr[15];
                        ntp_time_str[5] = ':';
                        ntp_time_str[6] = time_ptr[17];
                        ntp_time_str[7] = time_ptr[18];
                        ntp_time_str[8] = '\0';
                        ntp_date_str[0] = time_ptr[5];
                        ntp_date_str[1] = time_ptr[6];
                        ntp_date_str[2] = '-';
                        ntp_date_str[3] = time_ptr[8];
                        ntp_date_str[4] = time_ptr[9];
                        ntp_date_str[5] = '\0';
                        char year_str[5] = {0}, mon_str[3] = {0}, day_str[3] = {0};
                        strncpy(year_str, time_ptr+0, 4);
                        strncpy(mon_str,  time_ptr+5, 2);
                        strncpy(day_str,  time_ptr+8, 2);
                        ntp_year = atoi(year_str);
                        ntp_month = atoi(mon_str);
                        ntp_day = atoi(day_str);
                        time_updated = 1;
                    }
                }
                else if (strncmp((char*)rx_buffer, "[WEATHER]", 9) == 0) {
                    char *data_start = (char*)&rx_buffer[9];
                    char *token = strtok(data_start, ",");
                    if (token != NULL) {
                        strncpy(current_weather.city_pinyin, token, 15);
                        current_weather.city_pinyin[15] = '\0';
                        token = strtok(NULL, ",");
                        if (token != NULL) {
                            strncpy(current_weather.temp, token, 5);
                            current_weather.temp[5] = '\0';
                            token = strtok(NULL, ",");
                            if (token != NULL) {
                                current_weather.code = (int8_t)atoi(token);
                                current_weather.valid = 1;
                                weather_updated = 1;
                            }
                        }
                    }
                }
            }
            rx_index = 0;
        } else {
            if (rx_index < sizeof(rx_buffer) - 1) {
                rx_buffer[rx_index++] = received_byte;
            }
        }
        UART1_Restart_Receive();
    }
}

int main(void) {
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_RTC_Init();
    MX_SPI1_Init();
    MX_USART1_UART_Init();

    DWT_Init();
    LCD_Init();
    LCD_InitUI();

    HAL_NVIC_SetPriority(USART1_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
    HAL_UART_Receive_IT(&huart1, (uint8_t*)&rx_byte, 1);
    
    printf("\r\nWeather Clock Started\r\n");

    // 初始界面
    LCD_Clear(COLOR_BG);
    LCD_DrawCalendarIcon(X_CALENDAR, Y_TOP, COLOR_DATE);
    LCD_ShowString(X_DATE, Y_TOP, ntp_date_str);
    LCD_ShowString(X_WEATHER_TEXT, Y_TOP, "---");
    LCD_ShowLargeTime(X_TIME_CENTER, Y_TIME, ntp_time_str);
    LCD_DrawBigWeatherIcon(X_ICON, Y_WEATHER_AREA, WEATHER_SUN, COLOR_WEATHER);
    LCD_ShowLargeTemp(X_TEMP, Y_WEATHER_AREA, "--", COLOR_TEMP);
    ShowLocationName("hefei", X_CITY, Y_CITY, COLOR_CITY);
    LCD_SetTextColor(COLOR_BOTTOM_TEXT);
    LCD_ShowString(X_BOTTOM_TEXT, Y_BOTTOM_TEXT, "love you forever");
    LCD_SetTextColor(WHITE);
    
    while (1) {
        if (time_updated) {
            time_updated = 0;
            LCD_Fill(0, Y_TIME, SCREEN_WIDTH-1, Y_TIME+31, COLOR_BG);
            LCD_ShowLargeTime(X_TIME_CENTER, Y_TIME, ntp_time_str);
            LCD_Fill(X_CALENDAR-2, Y_TOP, X_DATE+50, Y_TOP+15, COLOR_BG);
            LCD_DrawCalendarIcon(X_CALENDAR, Y_TOP, COLOR_DATE);
            LCD_ShowString(X_DATE, Y_TOP, ntp_date_str);
        }
        if (weather_updated && current_weather.valid) {
            weather_updated = 0;
            current_weather.valid = 0;
            // 更新温度
            LCD_Fill(X_TEMP, Y_WEATHER_AREA, X_TEMP+80, Y_WEATHER_AREA+31, COLOR_BG);
            LCD_ShowLargeTemp(X_TEMP, Y_WEATHER_AREA, current_weather.temp, COLOR_TEMP);
            // 更新天气图标
            LCD_Fill(X_ICON-2, Y_WEATHER_AREA-2, X_ICON+34, Y_WEATHER_AREA+34, COLOR_BG);
            LCD_DrawBigWeatherIcon(X_ICON, Y_WEATHER_AREA, current_weather.code, COLOR_WEATHER);
            // 更新城市名（右对齐，清除区域从 X_CITY 到屏幕右边界）
            LCD_Fill(X_CITY, Y_CITY, SCREEN_WIDTH, Y_CITY+15, COLOR_BG);
            ShowLocationName(current_weather.city_pinyin, X_CITY, Y_CITY, COLOR_CITY);
            // 更新天气描述
            const char *desc = weather_desc[current_weather.code];
            LCD_Fill(X_WEATHER_TEXT, Y_TOP, X_WEATHER_TEXT+60, Y_TOP+15, COLOR_BG);
            LCD_ShowString(X_WEATHER_TEXT, Y_TOP, (char*)desc);
        }
        HAL_Delay(50);
    }
}

void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI | RCC_OSCILLATORTYPE_LSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.LSIState = RCC_LSI_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    RCC_OscInitStruct.PLL.PLLM = 16;
    RCC_OscInitStruct.PLL.PLLN = 200;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = 4;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) Error_Handler();
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK) Error_Handler();
}

void LCD_InitUI(void) {
    LCD_Clear(COLOR_BG);
    LCD_SetTextColor(WHITE);
    LCD_SetBackColor(COLOR_BG);
}

void Error_Handler(void) {
    __disable_irq();
    while (1);
}
