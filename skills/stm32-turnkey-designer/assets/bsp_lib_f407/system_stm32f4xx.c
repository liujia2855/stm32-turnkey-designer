#include "stm32f407xx_min.h"

#ifndef HSE_VALUE_MHZ
#define HSE_VALUE_MHZ 8UL
#endif

uint32_t SystemCoreClock = 168000000UL;

/* Configure STM32F407 to 168 MHz for ANY 4..26 MHz HSE crystal (e.g. 8 MHz or 25 MHz)
 * PLLM = HSE_VALUE_MHZ -> VCO_IN = 1 MHz, PLLN = 336, PLLP = /2 -> 168 MHz, PLLQ = /7 -> 48 MHz.
 * APB1 = 42 MHz (TIM2-4 = 84 MHz), APB2 = 84 MHz (TIM1 = 168 MHz).
 * Enables Cortex-M4F FPv4-SP hardware FPU + Flash Prefetch/I-Cache/D-Cache.
 */
void SystemInit(void) {
    uint32_t guard;

    /* 1. Enable CP10/CP11 full access for FPv4-SP hardware FPU */
    SCB->CPACR |= (3UL << 20) | (3UL << 22);
    __DSB();
    __ISB();

    /* 2. Reset RCC clock config to HSI 16 MHz */
    RCC->CR |= (1UL << 0);          /* HSION */
    RCC->CFGR = 0x00000000UL;
    RCC->CR &= ~((1UL << 16) | (1UL << 19) | (1UL << 24)); /* HSEON=0, CSSON=0, PLLON=0 */
    RCC->PLLCFGR = 0x24003010UL;    /* Reset value */
    RCC->CIR = 0x00000000UL;

    /* 3. Enable PWR clock and Voltage Regulator Scale 1 for 168 MHz */
    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
    (void)RCC->APB1ENR;
    PWR->CR |= (1UL << 14);         /* VOS = Scale 1 */

    /* 4. Start HSE with bounded timeout (fallback cleanly to HSI 16 MHz if absent) */
    RCC->CR |= (1UL << 16);         /* HSEON */
    guard = 200000UL;
    while (((RCC->CR & (1UL << 17)) == 0U) && (guard > 0U)) {
        guard--;
    }
    if ((RCC->CR & (1UL << 17)) == 0U) {
        SystemCoreClock = 16000000UL;
        return;
    }

    /* 5. Flash 5 Wait States @ 168 MHz + Prefetch + I-Cache + D-Cache */
    FLASH->ACR = 5UL | (1UL << 8) | (1UL << 9) | (1UL << 10);

    /* 6. Bus prescalers: HCLK=/1 (168M), PCLK1=/4 (42M), PCLK2=/2 (84M) */
    RCC->CFGR |= (0UL << 4) | (5UL << 10) | (4UL << 13);

    /* 7. Main PLL: PLLM=HSE_VALUE_MHZ (VCO_IN=1MHz), PLLN=336, PLLP=0 (/2), PLLSRC=1 (HSE), PLLQ=7 */
    RCC->PLLCFGR = ((uint32_t)(HSE_VALUE_MHZ & 0x3FUL) << 0) | (336UL << 6) | (0UL << 16) | (1UL << 22) | (7UL << 24);
    RCC->CR |= (1UL << 24);         /* PLLON */
    guard = 200000UL;
    while (((RCC->CR & (1UL << 25)) == 0U) && (guard > 0U)) {
        guard--;
    }
    if ((RCC->CR & (1UL << 25)) == 0U) {
        SystemCoreClock = 16000000UL;
        return;
    }

    /* 8. Switch SYSCLK to PLL */
    RCC->CFGR = (RCC->CFGR & ~0x3UL) | 0x2UL;
    guard = 200000UL;
    while (((RCC->CFGR & 0xCUL) != 0x8UL) && (guard > 0U)) {
        guard--;
    }
    SystemCoreClock = 168000000UL;
}
