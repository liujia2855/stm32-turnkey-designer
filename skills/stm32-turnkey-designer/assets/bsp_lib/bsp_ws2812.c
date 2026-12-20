#include "bsp_ws2812.h"
#include "bsp_systick.h"

#define WS2812_BUF_LEN (WS2812_LED_COUNT * 24U + WS2812_RESET_SLOTS)

static uint16_t s_ws2812_buf[WS2812_BUF_LEN];
static uint8_t s_grb[WS2812_LED_COUNT][3];

void BSP_WS2812_Init(void) {
    GPIO_InitTypeDef gpio;
    TIM_TimeBaseInitTypeDef tb;
    TIM_OCInitTypeDef oc;
    DMA_InitTypeDef dma;
    uint32_t i;

    for (i = 0U; i < WS2812_BUF_LEN; i++) {
        s_ws2812_buf[i] = 0U;
    }

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_TIM1, ENABLE);
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);

    /* PA8: TIM1_CH1 (AF_PP, 50 MHz) */
    gpio.GPIO_Pin = GPIO_Pin_8;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &gpio);

    TIM_TimeBaseStructInit(&tb);
    tb.TIM_Prescaler = 0U;
    tb.TIM_Period = 89U; /* 72 MHz / 90 = 800 kHz */
    tb.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM1, &tb);

    TIM_OCStructInit(&oc);
    oc.TIM_OCMode = TIM_OCMode_PWM1;
    oc.TIM_OutputState = TIM_OutputState_Enable;
    oc.TIM_Pulse = 0U;
    oc.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC1Init(TIM1, &oc);
    TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(TIM1, ENABLE);

    /* DMA1_Channel2 drives TIM1_CH1 CCR1 */
    DMA_DeInit(DMA1_Channel2);
    dma.DMA_PeripheralBaseAddr = (uint32_t)&TIM1->CCR1;
    dma.DMA_MemoryBaseAddr = (uint32_t)s_ws2812_buf;
    dma.DMA_DIR = DMA_DIR_PeripheralDST;
    dma.DMA_BufferSize = WS2812_BUF_LEN;
    dma.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    dma.DMA_MemoryInc = DMA_MemoryInc_Enable;
    dma.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    dma.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    dma.DMA_Mode = DMA_Mode_Normal;
    dma.DMA_Priority = DMA_Priority_High;
    dma.DMA_M2M = DMA_M2M_Disable;
    DMA_Init(DMA1_Channel2, &dma);

    TIM_DMACmd(TIM1, TIM_DMA_CC1, ENABLE);
    /* Enable TIM1 Main Output (MOE) */
    TIM_CtrlPWMOutputs(TIM1, ENABLE);
    TIM_Cmd(TIM1, DISABLE);
}

void BSP_WS2812_SetPixel(uint16_t idx, uint8_t r, uint8_t g, uint8_t b) {
    if (idx >= WS2812_LED_COUNT) {
        return;
    }
    s_grb[idx][0] = g;
    s_grb[idx][1] = r;
    s_grb[idx][2] = b;
}

void BSP_WS2812_Fill(uint8_t r, uint8_t g, uint8_t b) {
    uint16_t i;
    for (i = 0U; i < WS2812_LED_COUNT; i++) {
        BSP_WS2812_SetPixel(i, r, g, b);
    }
}

void BSP_WS2812_Show(void) {
    uint16_t i, c, bit;
    uint32_t pos = 0U;

    for (i = 0U; i < WS2812_LED_COUNT; i++) {
        for (c = 0U; c < 3U; c++) {
            uint8_t byte = s_grb[i][c];
            for (bit = 0U; bit < 8U; bit++) {
                s_ws2812_buf[pos++] = ((byte & (0x80U >> bit)) != 0U) ? WS2812_BIT1_CCR : WS2812_BIT0_CCR;
            }
        }
    }
    while (pos < WS2812_BUF_LEN) {
        s_ws2812_buf[pos++] = 0U;
    }

    uint32_t t0, max_ticks;

    DMA_Cmd(DMA1_Channel2, DISABLE);
    DMA_ClearFlag(DMA1_FLAG_TC2);
    DMA_SetCurrDataCounter(DMA1_Channel2, WS2812_BUF_LEN);
    TIM_SetCounter(TIM1, 0U);
    TIM_SetCompare1(TIM1, 0U);
    TIM_GenerateEvent(TIM1, TIM_EventSource_Update);
    TIM_ClearFlag(TIM1, TIM_FLAG_Update | TIM_FLAG_CC1);
    DMA_Cmd(DMA1_Channel2, ENABLE);
    TIM_Cmd(TIM1, ENABLE);

    /* Wait for DMA transfer finish with DWT microsecond timeout */
    t0 = DWT->CYCCNT;
    max_ticks = ((uint32_t)WS2812_LED_COUNT * 45U + 2000U) * (SystemCoreClock / 1000000U);
    while (DMA_GetFlagStatus(DMA1_FLAG_TC2) == RESET) {
        if ((DWT->CYCCNT - t0) >= max_ticks) {
            break;
        }
    }
    TIM_Cmd(TIM1, DISABLE);
    TIM_SetCompare1(TIM1, 0U);
    DMA_Cmd(DMA1_Channel2, DISABLE);
    DMA_ClearFlag(DMA1_FLAG_TC2);
}

void BSP_WS2812_SetBreath(uint8_t phase, uint8_t r_base, uint8_t g_base, uint8_t b_base) {
    uint8_t level = (phase < 128U) ? (uint8_t)(phase * 2U) : (uint8_t)((255U - phase) * 2U);
    uint8_t r = (uint8_t)(((uint16_t)r_base * level) >> 8);
    uint8_t g = (uint8_t)(((uint16_t)g_base * level) >> 8);
    uint8_t b = (uint8_t)(((uint16_t)b_base * level) >> 8);
    BSP_WS2812_Fill(r, g, b);
    BSP_WS2812_Show();
}
