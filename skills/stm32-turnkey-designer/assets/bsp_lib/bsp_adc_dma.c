#include "bsp_adc_dma.h"

static volatile uint16_t s_adc_buf[BSP_ADC_MAX_CH];
static uint8_t s_num_ch = 0U;

static void config_adc_pin_analog(uint8_t ch) {
    GPIO_InitTypeDef gpio;
    gpio.GPIO_Mode = GPIO_Mode_AIN;
    if (ch <= 7U) {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
        gpio.GPIO_Pin = (uint16_t)(1U << ch);
        GPIO_Init(GPIOA, &gpio);
    } else if (ch == 8U || ch == 9U) {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
        gpio.GPIO_Pin = (uint16_t)(1U << (ch - 8U));
        GPIO_Init(GPIOB, &gpio);
    }
}

void BSP_ADC1_DMA_Init(const uint8_t *channels, uint8_t num_ch) {
    ADC_InitTypeDef adc;
    DMA_InitTypeDef dma;
    uint8_t i;

    if (num_ch == 0U || num_ch > BSP_ADC_MAX_CH) {
        return;
    }
    s_num_ch = num_ch;

    for (i = 0U; i < num_ch; i++) {
        config_adc_pin_analog(channels[i]);
        s_adc_buf[i] = 0U;
    }

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);

    /* 72 MHz / 6 = 12 MHz <= 14 MHz (RM0008 hard limit) */
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);

    DMA_DeInit(DMA1_Channel1);
    dma.DMA_PeripheralBaseAddr = (uint32_t)&ADC1->DR;
    dma.DMA_MemoryBaseAddr = (uint32_t)s_adc_buf;
    dma.DMA_DIR = DMA_DIR_PeripheralSRC;
    dma.DMA_BufferSize = num_ch;
    dma.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    dma.DMA_MemoryInc = DMA_MemoryInc_Enable;
    dma.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    dma.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    dma.DMA_Mode = DMA_Mode_Circular;
    dma.DMA_Priority = DMA_Priority_High;
    dma.DMA_M2M = DMA_M2M_Disable;
    DMA_Init(DMA1_Channel1, &dma);
    DMA_Cmd(DMA1_Channel1, ENABLE);

    ADC_DeInit(ADC1);
    adc.ADC_Mode = ADC_Mode_Independent;
    adc.ADC_ScanConvMode = (num_ch > 1U) ? ENABLE : DISABLE;
    adc.ADC_ContinuousConvMode = ENABLE;
    adc.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    adc.ADC_DataAlign = ADC_DataAlign_Right;
    adc.ADC_NbrOfChannel = num_ch;
    ADC_Init(ADC1, &adc);

    for (i = 0U; i < num_ch; i++) {
        uint8_t smp = ADC_SampleTime_55Cycles5;
        /* Enable internal VREFINT/TempSensor automatically if CH16 or CH17 used */
        if (channels[i] == ADC_Channel_16 || channels[i] == ADC_Channel_17) {
            ADC_TempSensorVrefintCmd(ENABLE);
            /* DS5319 mandates >= 17.1 us sample time; 239.5 cycles @ 12 MHz = 19.96 us */
            smp = ADC_SampleTime_239Cycles5;
        }
        /* 55.5 cycles handles up to ~50k source impedance (<0.5 LSB @ 12 MHz) */
        ADC_RegularChannelConfig(ADC1, channels[i], (uint8_t)(i + 1U), smp);
    }

    ADC_DMACmd(ADC1, ENABLE);
    ADC_Cmd(ADC1, ENABLE);

    /* Mandatory STM32F1 ADC self-calibration */
    ADC_ResetCalibration(ADC1);
    while (ADC_GetResetCalibrationStatus(ADC1) != RESET) {
    }
    ADC_StartCalibration(ADC1);
    while (ADC_GetCalibrationStatus(ADC1) != RESET) {
    }

    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
}

uint16_t BSP_ADC1_GetRaw(uint8_t idx) {
    if (idx >= s_num_ch) {
        return 0U;
    }
    return s_adc_buf[idx];
}

uint16_t BSP_ADC1_GetMillivolts(uint8_t idx, uint16_t vdda_mv) {
    uint32_t raw = BSP_ADC1_GetRaw(idx);
    return (uint16_t)((raw * vdda_mv) / 4095U);
}

uint16_t BSP_ADC1_CalcVddaMv(uint8_t vref_idx) {
    uint32_t raw_ref = BSP_ADC1_GetRaw(vref_idx);
    if (raw_ref < 100U) {
        return 3300U;
    }
    return (uint16_t)((1200UL * 4095UL) / raw_ref);
}

uint16_t BSP_ADC1_Oversample14Bit(uint8_t idx) {
    uint32_t acc = 0U;
    uint8_t k;
    if (idx >= s_num_ch) {
        return 0U;
    }
    /* Wait for 16 distinct DMA scan completions instead of re-reading stale RAM */
    for (k = 0U; k < 16U; k++) {
        uint32_t guard = 50000U;
        DMA_ClearFlag(DMA1_FLAG_TC1);
        while ((DMA_GetFlagStatus(DMA1_FLAG_TC1) == RESET) && (guard > 0U)) {
            guard--;
        }
        acc += s_adc_buf[idx];
    }
    /* 4^2 = 16 samples -> right shift by 2 (divide by 4) for 14-bit result */
    return (uint16_t)(acc >> 2);
}
