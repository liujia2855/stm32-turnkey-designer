#ifndef __BSP_DHT11_H
#define __BSP_DHT11_H

#include "stm32f10x.h"
#include <stdint.h>

/* Returns 1 on valid checksum read, 0 on timeout/checksum fault. */
uint8_t BSP_DHT11_Read(GPIO_TypeDef *port, uint16_t pin, uint8_t *temp_c, uint8_t *rh_pct);

#endif /* __BSP_DHT11_H */
