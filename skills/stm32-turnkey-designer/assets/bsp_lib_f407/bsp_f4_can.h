#ifndef __BSP_F4_CAN_H
#define __BSP_F4_CAN_H

#include "stm32f4xx_hal_compat.h"

/* remap=0: PA11/PA12 (AF9); remap=1: PB8/PB9 (AF9). APB1=42 MHz -> 500 kbps (85.7% sample). */
uint8_t BSP_CAN1_Init500k(uint8_t remap_pb8_pb9);
uint8_t BSP_CAN1_SendStd(uint16_t std_id, const uint8_t *data, uint8_t len);
uint8_t BSP_CAN1_RecvStd(uint16_t *std_id, uint8_t *data, uint8_t *len);

#endif /* __BSP_F4_CAN_H */
