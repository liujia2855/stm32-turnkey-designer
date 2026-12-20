#ifndef __BSP_ADC_DMA_H
#define __BSP_ADC_DMA_H

#include "stm32f10x.h"
#include <stdint.h>

#define BSP_ADC_MAX_CH 8U

/* Configure ADC1 scan + continuous DMA1_Channel1 circular transfer at 12 MHz */
void BSP_ADC1_DMA_Init(const uint8_t *channels, uint8_t num_ch);
uint16_t BSP_ADC1_GetRaw(uint8_t idx);
uint16_t BSP_ADC1_GetMillivolts(uint8_t idx, uint16_t vdda_mv);
/* Real-time VDDA compensation via internal VREFINT (~1200 mV, ADC_Channel_17) */
uint16_t BSP_ADC1_CalcVddaMv(uint8_t vref_idx);
/* 16x software oversampling -> 14-bit resolution (0..16383) */
uint16_t BSP_ADC1_Oversample14Bit(uint8_t idx);

#endif /* __BSP_ADC_DMA_H */
