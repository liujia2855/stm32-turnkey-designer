#ifndef __BSP_F4_IO_EXPAND_H
#define __BSP_F4_IO_EXPAND_H

#include "stm32f4xx_hal_compat.h"

typedef struct {
    GPIO_TypeDef *ds_port; uint16_t ds_pin;
    GPIO_TypeDef *sh_port; uint16_t sh_pin;
    GPIO_TypeDef *st_port; uint16_t st_pin;
    uint8_t shadow;
} HC595_t;

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
    uint8_t active_low;
    uint8_t stable;
    uint8_t cnt;
    uint8_t long_fired;
    uint32_t press_ms;
} KeyDebounce_t;

void BSP_HC595_Init(HC595_t *dev,
                    GPIO_TypeDef *ds_p, uint16_t ds_pin,
                    GPIO_TypeDef *sh_p, uint16_t sh_pin,
                    GPIO_TypeDef *st_p, uint16_t st_pin);
void BSP_HC595_WriteByte(HC595_t *dev, uint8_t value);
uint8_t BSP_Key_Poll(KeyDebounce_t *k, uint32_t now_ms);
uint8_t BSP_Keypad4x4_Scan(GPIO_TypeDef *row_port, const uint16_t row_pins[4],
                           GPIO_TypeDef * const col_ports[4], const uint16_t col_pins[4]);

#endif /* __BSP_F4_IO_EXPAND_H */
