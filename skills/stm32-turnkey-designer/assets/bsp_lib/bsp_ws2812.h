#ifndef __BSP_WS2812_H
#define __BSP_WS2812_H

#include "stm32f10x.h"
#include "board_pins.h"
#include <stdint.h>

#ifndef WS2812_LED_COUNT
#error "WS2812_LED_COUNT must be defined in board_pins.h!"
#endif

/* TIM1_CH1 (PA8) at 72 MHz: PSC=0, ARR=89 -> 800 kHz (1.25 us period) */
#define WS2812_BIT0_CCR 29U
#define WS2812_BIT1_CCR 58U
#define WS2812_RESET_SLOTS 50U

void BSP_WS2812_Init(void);
void BSP_WS2812_SetPixel(uint16_t idx, uint8_t r, uint8_t g, uint8_t b);
void BSP_WS2812_Fill(uint8_t r, uint8_t g, uint8_t b);
void BSP_WS2812_Show(void);
void BSP_WS2812_SetBreath(uint8_t phase, uint8_t r_base, uint8_t g_base, uint8_t b_base);

#endif /* __BSP_WS2812_H */
