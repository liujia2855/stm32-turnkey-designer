#ifndef __BSP_F4_WS2812_H
#define __BSP_F4_WS2812_H

#include "stm32f4xx_hal_compat.h"
#include "board_pins.h"

#ifndef WS2812_LED_COUNT
#error "WS2812_LED_COUNT must be defined in board_pins.h (matching design.json ws2812_count)!"
#endif

/* 168 MHz TIM1_CH1 (PA8 AF1) + DMA2_Stream1 Channel 6: ARR = 209 -> 800 kHz */
#define WS2812_RESET_SLOTS 50U
#define WS2812_BIT0_CCR    67U   /* ~0.40 us high @ 168 MHz */
#define WS2812_BIT1_CCR    134U  /* ~0.80 us high @ 168 MHz */

void BSP_WS2812_Init(void);
void BSP_WS2812_SetPixel(uint16_t idx, uint8_t r, uint8_t g, uint8_t b);
void BSP_WS2812_Fill(uint8_t r, uint8_t g, uint8_t b);
void BSP_WS2812_Show(void);
void BSP_WS2812_SetBreath(uint8_t phase, uint8_t r_base, uint8_t g_base, uint8_t b_base);

#endif /* __BSP_F4_WS2812_H */
