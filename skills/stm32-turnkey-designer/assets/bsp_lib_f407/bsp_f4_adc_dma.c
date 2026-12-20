#include "bsp_f4_adc_dma.h"

static volatile uint16_t s_adc_buf[BSP_ADC_MAX_CH];
static uint8_t s_num_ch = 0U;

static void config_adc_pin(uint8_t ch) {
    GPIO_InitTypeDef g;
    g.Mode = GPIO_MODE_ANALOG;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    g.Alternate = 0U;
    if (ch <= 7U) {
        g.Pin = (uint16_t)(1U << ch);
        HAL_GPIO_Init(GPIOA, &g);
    } else if (ch == 8U || ch == 9U) {
        g.Pin = (uint16_t)(1U << (ch - 8U));
        HAL_GPIO_Init(GPIOB, &g);
    } else if (ch >= 10U && ch <= 15U) {
        g.Pin = (uint16_t)(1U << (ch - 10U));
        HAL_GPIO_Init(GPIOC, &g);
    }
}

void BSP_ADC1_DMA_Init(const uint8_t *channels, uint8_t num_ch) {
    uint8_t i;
    uint32_t guard = 50000U;

    if (num_ch == 0U || num_ch > BSP_ADC_MAX_CH) { return; }
    s_num_ch = num_ch;
    for (i = 0U; i < num_ch; i++) {
        config_adc_pin(channels[i]);
        s_adc_buf[i] = 0U;
    }

    RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    (void)RCC->APB2ENR;

    /* ADCPRE = /4 (84 MHz / 4 = 21 MHz <= 36 MHz DS8626 max) */
    ADC_COMMON->CCR = (ADC_COMMON->CCR & ~(3UL << 16)) | (1UL << 16);

    /* Configure DMA2_Stream0, Channel 0, Circular, HalfWord */
    DMA2_Stream0->CR &= ~1UL;
    while (((DMA2_Stream0->CR & 1UL) != 0U) && (guard > 0U)) { guard--; }
    DMA2->LIFCR = 0x3DUL; /* Clear all Stream0 flags */
    DMA2_Stream0->PAR  = (uint32_t)&ADC1->DR;
    DMA2_Stream0->M0AR = (uint32_t)s_adc_buf;
    DMA2_Stream0->NDTR = num_ch;
    DMA2_Stream0->FCR  = 0U; /* Direct mode */
    DMA2_Stream0->CR   = (0UL << 25) | /* Channel 0 */
                         (2UL << 16) | /* High priority */
                         (1UL << 13) | /* MSIZE = 16-bit */
                         (1UL << 11) | /* PSIZE = 16-bit */
                         (1UL << 10) | /* MINC */
                         (1UL << 8)  | /* CIRC */
                         (1UL << 0);   /* EN */

    /* Configure ADC1 scan + continuous + DMA + DDS */
    ADC1->CR1 = (num_ch > 1U) ? (1UL << 8) : 0UL; /* SCAN */
    ADC1->CR2 = (1UL << 9) | (1UL << 8) | (1UL << 1); /* DDS | DMA | CONT */
    ADC1->SQR1 = ((uint32_t)(num_ch - 1U)) << 20;
    ADC1->SQR2 = 0U;
    ADC1->SQR3 = 0U;
    ADC1->SMPR1 = 0U;
    ADC1->SMPR2 = 0U;

    for (i = 0U; i < num_ch; i++) {
        uint8_t ch = channels[i];
        uint32_t smp = 4UL; /* 84 cycles (~4 us @ 21 MHz) */
        if (ch == 16U || ch == 17U) {
            ADC_COMMON->CCR |= (1UL << 23); /* TSVREFE */
            smp = 7UL; /* 480 cycles (~22.9 us > DS8626 10 us min) */
        }
        if (ch <= 9U) {
            ADC1->SMPR2 |= (smp << (ch * 3U));
        } else {
            ADC1->SMPR1 |= (smp << ((ch - 10U) * 3U));
        }
        if (i < 6U) {
            ADC1->SQR3 |= ((uint32_t)ch << (i * 5U));
        } else {
            ADC1->SQR2 |= ((uint32_t)ch << ((i - 6U) * 5U));
        }
    }

    ADC1->CR2 |= (1UL << 0);  /* ADON */
    ADC1->CR2 |= (1UL << 30); /* SWSTART */
}

uint16_t BSP_ADC1_GetRaw(uint8_t idx) {
    return (idx < s_num_ch) ? s_adc_buf[idx] : 0U;
}

uint16_t BSP_ADC1_GetMillivolts(uint8_t idx, uint16_t vdda_mv) {
    return (uint16_t)(((uint32_t)BSP_ADC1_GetRaw(idx) * vdda_mv) / 4095U);
}

uint16_t BSP_ADC1_CalcVddaMv(uint8_t vref_idx) {
    uint32_t raw_ref = BSP_ADC1_GetRaw(vref_idx);
    if (raw_ref < 100U) { return 3300U; }
    /* STM32F407 VREFINT typical = 1210 mV (DS8626) */
    return (uint16_t)((1210UL * 4095UL) / raw_ref);
}

uint16_t BSP_ADC1_Oversample14Bit(uint8_t idx) {
    uint32_t acc = 0U;
    uint8_t k;
    if (idx >= s_num_ch) { return 0U; }
    for (k = 0U; k < 16U; k++) {
        uint32_t guard = 100000U;
        DMA2->LIFCR = (1UL << 5); /* Clear TCIF0 */
        while (((DMA2->LISR & (1UL << 5)) == 0U) && (guard > 0U)) {
            guard--;
        }
        acc += s_adc_buf[idx];
    }
    return (uint16_t)(acc >> 2);
}
