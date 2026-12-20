#ifndef __BSP_CAN_H
#define __BSP_CAN_H

#include "stm32f10x.h"
#include <stdint.h>

/* remap=0: PA11(RX)/PA12(TX); remap=1: PB8(RX)/PB9(TX). Returns 1 on init success. */
uint8_t BSP_CAN1_Init500k(uint8_t remap_pb8_pb9);
uint8_t BSP_CAN1_SendStd(uint16_t std_id, const uint8_t *data, uint8_t len);
uint8_t BSP_CAN1_RecvStd(uint16_t *std_id, uint8_t *data, uint8_t *len);

#endif /* __BSP_CAN_H */
