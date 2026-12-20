#ifndef __BSP_F4_ADC_DMA_H
#define __BSP_F4_ADC_DMA_H

#include "stm32f4xx_hal_compat.h"

#define BSP_ADC_MAX_CH 8U

/* ADC1 scan + DMA2_Stream0 Ch0 circular (PCLK2/4 = 21 MHz <= 36 MHz; no ADCAL on F407) */
void BSP_ADC1_DMA_Init(const uint8_t *channels, uint8_t num_ch);
uint16_t BSP_ADC1_GetRaw(uint8_t idx);
uint16_t BSP_ADC1_GetMillivolts(uint8_t idx, uint16_t vdda_mv);
/* Real-time VDDA compensation via internal VREFINT (~1210 mV typical on F407, CH17) */
uint16_t BSP_ADC1_CalcVddaMv(uint8_t vref_idx);
/* True 16x DMA-completion oversampling -> 14-bit result (0..16383) */
uint16_t BSP_ADC1_Oversample14Bit(uint8_t idx);

#endif /* __BSP_F4_ADC_DMA_H */
