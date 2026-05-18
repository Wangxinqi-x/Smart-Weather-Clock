#include "bmp280.h"

extern I2C_HandleTypeDef hi2c1;

static int32_t dig_T1, dig_T2, dig_T3;
static uint32_t dig_P1, dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9;

static uint8_t BMP280_ReadReg(uint8_t reg) {
    uint8_t data;
    HAL_I2C_Mem_Read(&hi2c1, BMP280_ADDR << 1, reg, I2C_MEMADD_SIZE_8BIT, &data, 1, HAL_MAX_DELAY);
    return data;
}

static void BMP280_WriteReg(uint8_t reg, uint8_t val) {
    HAL_I2C_Mem_Write(&hi2c1, BMP280_ADDR << 1, reg, I2C_MEMADD_SIZE_8BIT, &val, 1, HAL_MAX_DELAY);
}

static int16_t BMP280_ReadS16(uint8_t reg) {
    uint8_t buf[2];
    HAL_I2C_Mem_Read(&hi2c1, BMP280_ADDR << 1, reg, I2C_MEMADD_SIZE_8BIT, buf, 2, HAL_MAX_DELAY);
    return (int16_t)((buf[0] << 8) | buf[1]);
}

static uint16_t BMP280_ReadU16(uint8_t reg) {
    uint8_t buf[2];
    HAL_I2C_Mem_Read(&hi2c1, BMP280_ADDR << 1, reg, I2C_MEMADD_SIZE_8BIT, buf, 2, HAL_MAX_DELAY);
    return (buf[0] << 8) | buf[1];
}

uint8_t BMP280_Init(void) {
    uint8_t id = BMP280_ReadReg(0xD0);
    if (id != 0x58) return 1;
    
    dig_T1 = BMP280_ReadU16(0x88);
    dig_T2 = BMP280_ReadS16(0x8A);
    dig_T3 = BMP280_ReadS16(0x8C);
    dig_P1 = BMP280_ReadU16(0x8E);
    dig_P2 = BMP280_ReadS16(0x90);
    dig_P3 = BMP280_ReadS16(0x92);
    dig_P4 = BMP280_ReadS16(0x94);
    dig_P5 = BMP280_ReadS16(0x96);
    dig_P6 = BMP280_ReadS16(0x98);
    dig_P7 = BMP280_ReadS16(0x9A);
    dig_P8 = BMP280_ReadS16(0x9C);
    dig_P9 = BMP280_ReadS16(0x9E);
    
    // 配置：正常模式，温度采样 x1，气压采样 x16，滤波器 off
    BMP280_WriteReg(0xF4, 0x57);
    BMP280_WriteReg(0xF5, 0x00);
    HAL_Delay(100);
    return 0;
}

void BMP280_Read(float *temperature, float *pressure) {
    uint8_t data[8];
    HAL_I2C_Mem_Read(&hi2c1, BMP280_ADDR << 1, 0xF7, I2C_MEMADD_SIZE_8BIT, data, 8, HAL_MAX_DELAY);
    int32_t adc_P = ((int32_t)data[0] << 12) | ((int32_t)data[1] << 4) | (data[2] >> 4);
    int32_t adc_T = ((int32_t)data[3] << 12) | ((int32_t)data[4] << 4) | (data[5] >> 4);
    
    // 温度补偿
    int32_t var1, var2, T;
    var1 = ((((adc_T >> 3) - ((int32_t)dig_T1 << 1))) * ((int32_t)dig_T2)) >> 11;
    var2 = (((((adc_T >> 4) - ((int32_t)dig_T1)) * ((adc_T >> 4) - ((int32_t)dig_T1))) >> 12) * ((int32_t)dig_T3)) >> 14;
    T = var1 + var2;
    *temperature = (T * 5 + 128) >> 8;
    *temperature /= 100.0f;
    
    // 气压补偿
    int32_t var1p, var2p, p;
    var1p = (((int32_t)T) >> 1) - (int32_t)64000;
    var2p = (((var1p >> 2) * (var1p >> 2)) >> 11) * ((int32_t)dig_P6);
    var2p = var2p + ((var1p * ((int32_t)dig_P5)) << 1);
    var2p = (var2p >> 2) + (((int32_t)dig_P4) << 16);
    var1p = (((dig_P3 * (((var1p >> 2) * (var1p >> 2)) >> 13)) >> 3) + ((((int32_t)dig_P2) * var1p) >> 1)) >> 18;
    var1p = ((((32768 + var1p)) * ((int32_t)dig_P1)) >> 15);
    if (var1p == 0) return;
    p = (((int32_t)1048576 - adc_P) - (var2p >> 12)) * 3125;
    if (p < 0x80000000) p = (p << 1) / ((uint32_t)var1p);
    else p = (p / (uint32_t)var1p) * 2;
    var1p = (((int32_t)dig_P9) * ((int32_t)(((p >> 3) * (p >> 3)) >> 13))) >> 12;
    var2p = (((int32_t)(p >> 2)) * ((int32_t)dig_P8)) >> 13;
    p = (int32_t)p + ((var1p + var2p + dig_P7) >> 4);
    *pressure = p / 100.0f;
}
