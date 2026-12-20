#ifndef __BSP_SENSORS_H
#define __BSP_SENSORS_H

#include "stm32f10x.h"
#include <stdint.h>

typedef struct {
    uint8_t sec;
    uint8_t min;
    uint8_t hour;
} DS3231_Time_t;

typedef struct {
    int16_t ax, ay, az;
    int16_t gx, gy, gz;
} MPU6050_Data_t;

/* DS3231 RTC (0x68) */
uint8_t BSP_DS3231_ReadTime(DS3231_Time_t *t);

/* MPU6050 IMU (0x68) */
uint8_t BSP_MPU6050_Init(void);
uint8_t BSP_MPU6050_ReadAll(MPU6050_Data_t *d);

/* SHT30 Temp/Humidity (0x44) with CRC-8 */
uint8_t BSP_SHT30_Read(int16_t *temp_x10, uint16_t *rh_x10);

/* HC-SR04 Ultrasonic distance in cm */
uint16_t BSP_HCSR04_MeasureCm(GPIO_TypeDef *trig_p, uint16_t trig_pin,
                              GPIO_TypeDef *echo_p, uint16_t echo_pin);

/* TIM1-TIM4 Hardware Quadrature Encoder (4x; strictly CH1 + CH2 / TI1 + TI2) */
void BSP_Encoder_Init(TIM_TypeDef *tim);
int16_t BSP_Encoder_ReadDelta(TIM_TypeDef *tim);

/* Internal Flash last 1KB page (0x0800FC00) persistent storage */
#define BSP_FLASH_CFG_ADDR        0x0800FC00U
#define BSP_FLASH_CFG_MAGIC       0xA55A1234U
#define BSP_FLASH_BLOCK_MAGIC     0x5AA5C33CU
#define BSP_FLASH_BLOCK_MAX_BYTES 512U
uint8_t BSP_Flash_SaveCfg(uint32_t value);
uint8_t BSP_Flash_LoadCfg(uint32_t *out_value);
uint8_t BSP_Flash_SaveBlock(const void *data, uint16_t len);
uint8_t BSP_Flash_LoadBlock(void *data, uint16_t len);

#endif /* __BSP_SENSORS_H */
