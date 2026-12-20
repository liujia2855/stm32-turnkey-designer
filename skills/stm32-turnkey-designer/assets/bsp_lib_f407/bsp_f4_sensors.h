#ifndef __BSP_F4_SENSORS_H
#define __BSP_F4_SENSORS_H

#include "stm32f4xx_hal_compat.h"

typedef struct { uint8_t sec, min, hour; } DS3231_Time_t;
typedef struct { int16_t ax, ay, az, gx, gy, gz; } MPU6050_Data_t;

typedef struct {
    float kp, ki, kd;
    float integral;
    float prev_err;
    float int_max;
    float out_min;
    float out_max;
    uint8_t has_prev;
} PID_Ctrl_t;

typedef struct { uint8_t page, num_pages; } MenuState_t;

uint8_t BSP_DS3231_ReadTime(DS3231_Time_t *t);
uint8_t BSP_MPU6050_Init(void);
uint8_t BSP_MPU6050_ReadAll(MPU6050_Data_t *d);
uint8_t BSP_SHT30_Read(int16_t *temp_x10, uint16_t *rh_x10);
uint8_t BSP_DHT11_Read(GPIO_TypeDef *port, uint16_t pin, uint8_t *temp_c, uint8_t *rh_pct);
uint16_t BSP_HCSR04_MeasureCm(GPIO_TypeDef *trig_p, uint16_t trig_pin,
                              GPIO_TypeDef *echo_p, uint16_t echo_pin);

void BSP_Encoder_Init(TIM_TypeDef *tim);
int16_t BSP_Encoder_ReadDelta(TIM_TypeDef *tim);

void BSP_PID_Init(PID_Ctrl_t *p, float kp, float ki, float kd,
                  float int_max, float out_min, float out_max);
float BSP_PID_Update(PID_Ctrl_t *p, float setpoint, float feedback, float dt_s);
uint16_t BSP_CRC16_Modbus(const uint8_t *data, uint16_t len);
void BSP_Menu_Step(MenuState_t *m, int8_t delta);

/* Internal Flash Sector 7 (0x08060000, 128 KB) on STM32F407VE/VG/ZE/ZG */
#define BSP_F4_FLASH_CFG_ADDR     0x08060000UL
#define BSP_F4_FLASH_CFG_SECTOR   7U
#define BSP_FLASH_BLOCK_MAGIC     0x5AA5C33CU
#define BSP_FLASH_BLOCK_MAX_BYTES 512U
uint8_t BSP_Flash_SaveBlock(const void *data, uint16_t len);
uint8_t BSP_Flash_LoadBlock(void *data, uint16_t len);

#endif /* __BSP_F4_SENSORS_H */
