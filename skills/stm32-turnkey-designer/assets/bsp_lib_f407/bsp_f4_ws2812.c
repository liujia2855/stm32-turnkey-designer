#include "bsp_f4_ws2812.h"
#include "bsp_f4_systick.h"

#define WS2812_BUF_LEN (WS2812_LED_COUNT * 24U + WS2812_RESET_SLOTS)

static uint16_t s_ws2812_buf[WS2812_BUF_LEN];
static uint8_t s_grb[WS2812_LED_COUNT][3];

void BSP_WS2812_Init(void) {
    GPIO_InitTypeDef g;
    uint32_t i;
    for (i = 0U; i < WS2812_BUF_LEN; i++) { s_ws2812_buf[i] = 0U; }

    RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN;
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    (void)RCC->APB2ENR;

    /* PA8 = TIM1_CH1 (AF1) */
    g.Pin = GPIO_PIN_8;
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF1_TIM1;
    HAL_GPIO_Init(GPIOA, &g);

    TIM1->CR1 = 0U;
    TIM1->PSC = 0U;
    TIM1->ARR = 209U; /* 168 MHz / 210 = 800 kHz */
    TIM1->CCMR1 = (TIM1->CCMR1 & ~0x00FFUL) | 0x0068UL; /* PWM1 + OC1PE */
    TIM1->CCR1 = 0U;
    TIM1->CCER |= (1UL << 0);
    TIM1->DIER |= TIM_DIER_CC1DE;
    TIM1->BDTR |= TIM_BDTR_MOE;
    TIM1->CR1 = TIM_CR1_ARPE;

    /* DMA2_Stream1 Channel 6 -> TIM1->CCR1 (M2P, HalfWord) */
    DMA2_Stream1->CR &= ~1UL;
    i = 50000U;
    while (((DMA2_Stream1->CR & 1UL) != 0U) && (i > 0U)) { i--; }
    DMA2->LIFCR = (0x3DUL << 6); /* Clear Stream1 flags */
    DMA2_Stream1->PAR  = (uint32_t)&TIM1->CCR1;
    DMA2_Stream1->M0AR = (uint32_t)s_ws2812_buf;
    DMA2_Stream1->NDTR = WS2812_BUF_LEN;
    DMA2_Stream1->FCR  = 0U;
    DMA2_Stream1->CR   = (6UL << 25) | /* Channel 6 (TIM1_CH1) */
                         (2UL << 16) | /* High priority */
                         (1UL << 13) | /* MSIZE = 16-bit */
                         (1UL << 11) | /* PSIZE = 16-bit */
                         (1UL << 10) | /* MINC */
                         (1UL << 6);   /* DIR = Memory-to-Peripheral */
}

void BSP_WS2812_SetPixel(uint16_t idx, uint8_t r, uint8_t g, uint8_t b) {
    if (idx >= WS2812_LED_COUNT) { return; }
    s_grb[idx][0] = g;
    s_grb[idx][1] = r;
    s_grb[idx][2] = b;
}

void BSP_WS2812_Fill(uint8_t r, uint8_t g, uint8_t b) {
    uint16_t i;
    for (i = 0U; i < WS2812_LED_COUNT; i++) { BSP_WS2812_SetPixel(i, r, g, b); }
}

void BSP_WS2812_Show(void) {
    uint16_t i, c, bit;
    uint32_t pos = 0U, t0, max_ticks, guard;

    for (i = 0U; i < WS2812_LED_COUNT; i++) {
        for (c = 0U; c < 3U; c++) {
            uint8_t byte = s_grb[i][c];
            for (bit = 0U; bit < 8U; bit++) {
                s_ws2812_buf[pos++] = ((byte & (0x80U >> bit)) != 0U) ? WS2812_BIT1_CCR : WS2812_BIT0_CCR;
            }
        }
    }
    while (pos < WS2812_BUF_LEN) { s_ws2812_buf[pos++] = 0U; }

    TIM1->CR1 &= ~TIM_CR1_CEN;
    DMA2_Stream1->CR &= ~1UL;
    guard = 50000U;
    while (((DMA2_Stream1->CR & 1UL) != 0U) && (guard > 0U)) { guard--; }
    DMA2->LIFCR = (0x3DUL << 6);
    DMA2_Stream1->NDTR = WS2812_BUF_LEN;
    TIM1->CNT = 0U;
    TIM1->CCR1 = 0U;
    TIM1->EGR = 1U;
    TIM1->SR = 0U;

    DMA2_Stream1->CR |= 1UL;
    TIM1->CR1 |= TIM_CR1_CEN;

    t0 = DWT->CYCCNT;
    max_ticks = ((uint32_t)WS2812_LED_COUNT * 45U + 2000U) * (SystemCoreClock / 1000000U);
    while ((DMA2->LISR & (1UL << 11)) == 0U) { /* TCIF1 */
        if ((DWT->CYCCNT - t0) >= max_ticks) { break; }
    }
    TIM1->CR1 &= ~TIM_CR1_CEN;
    TIM1->CCR1 = 0U;
    DMA2_Stream1->CR &= ~1UL;
    DMA2->LIFCR = (1UL << 11);
}

void BSP_WS2812_SetBreath(uint8_t phase, uint8_t r_base, uint8_t g_base, uint8_t b_base) {
    uint8_t lvl = (phase < 128U) ? (uint8_t)(phase * 2U) : (uint8_t)((255U - phase) * 2U);
    uint8_t r = (uint8_t)(((uint16_t)r_base * lvl) >> 8);
    uint8_t g = (uint8_t)(((uint16_t)g_base * lvl) >> 8);
    uint8_t b = (uint8_t)(((uint16_t)b_base * lvl) >> 8);
    BSP_WS2812_Fill(r, g, b);
    BSP_WS2812_Show();
}
