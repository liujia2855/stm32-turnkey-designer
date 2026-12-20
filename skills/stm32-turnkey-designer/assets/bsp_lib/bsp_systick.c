#include "bsp_systick.h"

static volatile uint32_t s_tick_ms = 0U;

void BSP_SysTick_Init(void) {
    /* 1 ms system tick at SystemCoreClock (72 MHz) */
    SysTick_Config(SystemCoreClock / 1000U);

    /* Enable DWT cycle counter for accurate microsecond timing */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

void SysTick_Handler(void) {
    s_tick_ms++;
}

uint32_t BSP_Millis(void) {
    return s_tick_ms;
}

void BSP_DelayMs(uint32_t ms) {
    uint32_t start = s_tick_ms;
    while ((s_tick_ms - start) < ms) {
    }
}

void BSP_DelayUs(uint32_t us) {
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000U);
    while ((DWT->CYCCNT - start) < ticks) {
    }
}
