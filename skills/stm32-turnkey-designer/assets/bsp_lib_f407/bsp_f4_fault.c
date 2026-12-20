#include "bsp_f4_fault.h"
#include "board_pins.h"

static BSP_SafeOffFn_t s_safe_off_cb = 0;

void BSP_Fault_RegisterSafeOff(BSP_SafeOffFn_t fn) {
    s_safe_off_cb = fn;
}

static void fault_uart1_puts(const char *s) {
    if ((RCC->APB2ENR & RCC_APB2ENR_USART1EN) == 0U) {
        return;
    }
    while (*s != '\0') {
        uint32_t guard = 100000U;
        while (((USART1->SR & USART_SR_TXE) == 0U) && (guard > 0U)) {
            guard--;
        }
        USART1->DR = (uint8_t)(*s++);
    }
}

static void fault_uart1_hex32(uint32_t v) {
    static const char hx[] = "0123456789ABCDEF";
    char buf[11];
    int i;
    buf[0] = '0';
    buf[1] = 'x';
    for (i = 0; i < 8; i++) {
        buf[2 + i] = hx[(v >> (28 - i * 4)) & 0x0FU];
    }
    buf[10] = '\0';
    fault_uart1_puts(buf);
}

static void fault_trap(const char *tag) {
    volatile uint32_t dly;
    __disable_irq();
    /* Guard every timer write with RCC clock enable to avoid double-fault */
    if ((RCC->APB2ENR & RCC_APB2ENR_TIM1EN) != 0U) {
        TIM1->BDTR &= ~TIM_BDTR_MOE;
    }
    if ((RCC->APB1ENR & RCC_APB1ENR_TIM2EN) != 0U) {
        TIM2->CCER = 0U;
    }
    if ((RCC->APB1ENR & RCC_APB1ENR_TIM3EN) != 0U) {
        TIM3->CCER = 0U;
    }
    if ((RCC->APB1ENR & RCC_APB1ENR_TIM4EN) != 0U) {
        TIM4->CCER = 0U;
    }
    if (s_safe_off_cb != 0) {
        s_safe_off_cb();
    }
    fault_uart1_puts("\r\n[FATAL] ");
    fault_uart1_puts(tag);
    fault_uart1_puts(" HFSR=");
    fault_uart1_hex32(SCB->HFSR);
    fault_uart1_puts(" CFSR=");
    fault_uart1_hex32(SCB->CFSR);
    fault_uart1_puts(" BFAR=");
    fault_uart1_hex32(SCB->BFAR);
    fault_uart1_puts(" - outputs locked SAFE OFF!\r\n");

#ifndef BSP_FAULT_DISABLE_PC13_SOS
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    (void)RCC->AHB1ENR;
    GPIOC->MODER = (GPIOC->MODER & ~(3UL << 26)) | (1UL << 26);
    while (1) {
        GPIOC->BSRR = GPIO_PIN_13;
        for (dly = 0U; dly < 700000U; dly++) {}
        GPIOC->BSRR = (uint32_t)GPIO_PIN_13 << 16;
        for (dly = 0U; dly < 700000U; dly++) {}
    }
#else
    (void)dly;
    while (1) {}
#endif
}

void HardFault_Handler(void) { fault_trap("HARDFAULT"); }
void BusFault_Handler(void)  { fault_trap("BUSFAULT"); }
void UsageFault_Handler(void){ fault_trap("USAGEFAULT"); }
