#include "dht11.h"

static void DHT11_SetOutput(void) {
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = DHT11_PIN;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(DHT11_PORT, &gpio);
}

static void DHT11_SetInput(void) {
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = DHT11_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(DHT11_PORT, &gpio);
}

static void DHT11_Delay_us(uint32_t us) {
    // 粗略延时，主频约100MHz时约8个循环1us，可根据实际调整
    uint32_t count = us * 8;
    while (count--) {
        __NOP();
    }
}

void DHT11_Init(void) {
    DHT11_SetOutput();
    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET);
    HAL_Delay(100);
}

uint8_t DHT11_Read(float *temperature, float *humidity) {
    uint8_t buf[5] = {0};
    
    // 1. 主机拉低至少 18ms
    DHT11_SetOutput();
    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_RESET);
    HAL_Delay(20);
    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET);
    DHT11_Delay_us(30);
    
    // 2. 切换为输入，等待 DHT11 响应
    DHT11_SetInput();
    if (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_SET) return 1;
    while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_RESET);
    while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_SET);
    
    // 3. 读取 40 位数据
    for (uint8_t i = 0; i < 5; i++) {
        for (uint8_t j = 0; j < 8; j++) {
            while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_RESET);
            DHT11_Delay_us(40);
            buf[i] <<= 1;
            if (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_SET) {
                buf[i] |= 0x01;
            }
            while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_SET);
        }
    }
    
    // 4. 校验
    if ((buf[0] + buf[1] + buf[2] + buf[3]) != buf[4]) return 2;
    
    *humidity = (float)buf[0];
    *temperature = (float)buf[2];
    return 0;
}
