#include "mpu6050.h"
#include <stdlib.h>

extern I2C_HandleTypeDef hi2c1;

void MPU6050_WriteReg(uint8_t reg, uint8_t data) {
    HAL_I2C_Mem_Write(&hi2c1, MPU6050_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
}

uint8_t MPU6050_ReadReg(uint8_t reg) {
    uint8_t data;
    HAL_I2C_Mem_Read(&hi2c1, MPU6050_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    return data;
}

void MPU6050_ReadRegs(uint8_t reg, uint8_t *buf, uint8_t len) {
    HAL_I2C_Mem_Read(&hi2c1, MPU6050_ADDR, reg, I2C_MEMADD_SIZE_8BIT, buf, len, 100);
}

uint8_t MPU6050_Init(void) {
    // 检查设备ID（支持MPU6050/MPU6500）
    uint8_t id = MPU6050_ReadReg(0x75);
    if (id != 0x68 && id != 0x72) return 1;
    
    MPU6050_WriteReg(PWR_MGMT_1, 0x00);  // 解除休眠
    HAL_Delay(100);
    MPU6050_WriteReg(SMPLRT_DIV, 0x07);  // 采样率分频
    MPU6050_WriteReg(CONFIG, 0x06);     // 低通滤波
    MPU6050_WriteReg(GYRO_CONFIG, 0x00); // ±250度/s
    MPU6050_WriteReg(ACCEL_CONFIG, 0x00); // ±2g
    
    return 0;
}

void MPU6050_Read_All(MPU6050_Data_t *data) {
    uint8_t buf[14];
    MPU6050_ReadRegs(ACCEL_XOUT_H, buf, 14);
    
    data->accel_x = (buf[0] << 8) | buf[1];
    data->accel_y = (buf[2] << 8) | buf[3];
    data->accel_z = (buf[4] << 8) | buf[5];
    data->temp    = (buf[6] << 8) | buf[7];
    data->gyro_x  = (buf[8] << 8) | buf[9];
    data->gyro_y  = (buf[10] << 8) | buf[11];
    data->gyro_z  = (buf[12] << 8) | buf[13];
    
    // 温度转换
    data->temp_c = (data->temp / 340.0f) + 36.53f;
}

// 根据加速度判断屏幕方向
uint8_t MPU6050_Get_Direction(void) {
    MPU6050_Data_t data;
    MPU6050_Read_All(&data);
    
    int16_t ax = data.accel_x;
    int16_t ay = data.accel_y;
    int16_t az = data.accel_z;
    
    const int16_t THRESHOLD = 4000;
    
    // 调试：把判断过程显示出来（临时测试）
    static char debug_buf[32];
    printf(debug_buf, "|X|=%d |Y|=%d |Z|=%d", abs(ax), abs(ay), abs(az));
    // 在 main.c 中显示这个 debug_buf
    
    // 优先判断Z轴
    if (abs(az) > abs(ax) && abs(az) > abs(ay)) {
        if (az > THRESHOLD) return 0;       // Z轴向下，正常
        if (az < -THRESHOLD) return 2;      // Z轴向上，倒置
    }
    else if (abs(ax) > abs(ay)) {
        if (ax > THRESHOLD) return 3;       // X轴向下
        if (ax < -THRESHOLD) return 1;      // X轴向上
    }
    else {
        if (ay > THRESHOLD) return 0;       // Y轴向下
        if (ay < -THRESHOLD) return 2;      // Y轴向上
    }
    
    return 0;
}
