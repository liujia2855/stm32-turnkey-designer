#ifndef __BSP_SPI_DEV_H
#define __BSP_SPI_DEV_H

#include "stm32f10x.h"
#include <stdint.h>

void BSP_SPI1_Init(GPIO_TypeDef *cs_port, uint16_t cs_pin);
void BSP_SPI1_SelectCS(GPIO_TypeDef *cs_port, uint16_t cs_pin);
uint8_t BSP_SPI1_Transfer(uint8_t tx);

/* W25Q64 NOR Flash */
uint32_t BSP_W25Q64_ReadJedecID(void);
void BSP_W25Q64_EraseSector4K(uint32_t addr);
void BSP_W25Q64_WritePage(uint32_t addr, const uint8_t *buf, uint16_t len);
void BSP_W25Q64_ReadData(uint32_t addr, uint8_t *buf, uint16_t len);

/* MFRC522 RFID reader */
void BSP_RC522_Init(GPIO_TypeDef *rst_port, uint16_t rst_pin);
uint8_t BSP_RC522_ReadReg(uint8_t addr);
void BSP_RC522_WriteReg(uint8_t addr, uint8_t val);
uint8_t BSP_RC522_PollCardPresent(uint8_t *atqa_out);
uint8_t BSP_RC522_ReadUid4(uint8_t uid_out[4]);

#endif /* __BSP_SPI_DEV_H */
