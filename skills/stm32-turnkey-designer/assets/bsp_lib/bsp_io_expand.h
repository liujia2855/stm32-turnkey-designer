#ifndef __BSP_IO_EXPAND_H
#define __BSP_IO_EXPAND_H

#include "stm32f10x.h"
#include <stdint.h>

/* 74HC595 3-wire serial-in parallel-out (expands 3 GPIOs -> 8 outputs) */
typedef struct {
    GPIO_TypeDef *ds_port;  uint16_t ds_pin;
    GPIO_TypeDef *sh_port;  uint16_t sh_pin;
    GPIO_TypeDef *st_port;  uint16_t st_pin;
    uint8_t shadow;
} HC595_t;

void BSP_HC595_Init(HC595_t *dev,
                    GPIO_TypeDef *ds_p, uint16_t ds_pin,
                    GPIO_TypeDef *sh_p, uint16_t sh_pin,
                    GPIO_TypeDef *st_p, uint16_t st_pin);
void BSP_HC595_WriteByte(HC595_t *dev, uint8_t value);

/* Non-blocking debounced button (supports short press & long press events) */
typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
    uint8_t active_low;
    uint8_t stable;
    uint8_t cnt;
    uint32_t press_ms;
    uint8_t long_fired;
} KeyDebounce_t;

/* Returns: 0=none, 1=short_press, 2=long_press (>=1000ms) */
uint8_t BSP_Key_Poll(KeyDebounce_t *k, uint32_t now_ms);

/* 4x4 matrix keypad non-blocking scan (supports cross-port columns): returns 0..15 or 0xFF if none */
uint8_t BSP_Keypad4x4_Scan(GPIO_TypeDef *row_port, const uint16_t row_pins[4],
                           GPIO_TypeDef * const col_ports[4], const uint16_t col_pins[4]);

#endif /* __BSP_IO_EXPAND_H */
