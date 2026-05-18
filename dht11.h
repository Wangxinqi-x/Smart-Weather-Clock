#ifndef DHT11_H
#define DHT11_H

#include "main.h"

// 修改为你实际连接的引脚
#define DHT11_PORT GPIOA
#define DHT11_PIN  GPIO_PIN_1

// 函数声明
void DHT11_Init(void);
uint8_t DHT11_Read(float *temperature, float *humidity);

#endif
