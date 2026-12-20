#ifndef __BSP_F4_I2C_SOFT_H
#define __BSP_F4_I2C_SOFT_H

#include "stm32f4xx_hal_compat.h"

typedef struct {
    GPIO_TypeDef *scl_port;
    uint16_t scl_pin;
    GPIO_TypeDef *sda_port;
    uint16_t sda_pin;
    uint8_t delay_us;
} SoftI2C_Bus_t;

void BSP_I2C_Bus_Init(SoftI2C_Bus_t *bus, GPIO_TypeDef *scl_port, uint16_t scl_pin,
                      GPIO_TypeDef *sda_port, uint16_t sda_pin);
void BSP_I2C_Bus_SetSpeed(SoftI2C_Bus_t *bus, uint8_t fast_400k);
uint8_t BSP_I2C_Bus_Probe(SoftI2C_Bus_t *bus, uint8_t addr7);
uint8_t BSP_I2C_Bus_WriteReg(SoftI2C_Bus_t *bus, uint8_t addr7, uint8_t reg, uint8_t data);
uint8_t BSP_I2C_Bus_ReadRegs(SoftI2C_Bus_t *bus, uint8_t addr7, uint8_t reg, uint8_t *buf, uint16_t len);

void BSP_I2C_Soft_Init(GPIO_TypeDef *scl_port, uint16_t scl_pin, GPIO_TypeDef *sda_port, uint16_t sda_pin);
void BSP_I2C_BusRecover(void);
void BSP_I2C_Start(void);
void BSP_I2C_Stop(void);
uint8_t BSP_I2C_WriteByte(uint8_t data);
uint8_t BSP_I2C_ReadByte(uint8_t ack);
uint8_t BSP_I2C_WriteReg(uint8_t addr7, uint8_t reg, uint8_t data);
uint8_t BSP_I2C_ReadRegs(uint8_t addr7, uint8_t reg, uint8_t *buf, uint16_t len);
uint8_t BSP_I2C_WriteRaw(uint8_t addr7, const uint8_t *buf, uint16_t len);
uint8_t BSP_I2C_ReadRaw(uint8_t addr7, uint8_t *buf, uint16_t len);
uint8_t BSP_I2C_Probe(uint8_t addr7);

#endif /* __BSP_F4_I2C_SOFT_H */
