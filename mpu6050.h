#ifndef __MPU6050_H
#define __MPU6050_H

#include "main.h"
#include "i2c.h"

#define MPU6050_ADDR 0xD0  // 7位地址 0x68 << 1

// 寄存器定义
#define PWR_MGMT_1   0x6B
#define SMPLRT_DIV   0x19
#define CONFIG       0x1A
#define GYRO_CONFIG  0x1B
#define ACCEL_CONFIG 0x1C
#define ACCEL_XOUT_H 0x3B
#define TEMP_OUT_H   0x41

typedef struct {
    int16_t accel_x;
    int16_t accel_y;
    int16_t accel_z;
    int16_t gyro_x;
    int16_t gyro_y;
    int16_t gyro_z;
    int16_t temp;
    float temp_c;
} MPU6050_Data_t;

uint8_t MPU6050_Init(void);
void MPU6050_Read_All(MPU6050_Data_t *data);
uint8_t MPU6050_Get_Direction(void);  // 获取屏幕方向

#endif
