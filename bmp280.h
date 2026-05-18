#ifndef BMP280_H
#define BMP280_H

#include "main.h"

// I2C 地址（SDO 接地为 0x76，接高为 0x77）
#define BMP280_ADDR 0x76

// 函数声明
uint8_t BMP280_Init(void);
void BMP280_Read(float *temperature, float *pressure);

#endif
