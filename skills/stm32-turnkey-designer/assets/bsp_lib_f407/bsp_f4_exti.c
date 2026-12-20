#include "bsp_f4_exti.h"

static BSP_ExtiCb_t s_exti_cb[16];

static uint32_t port_to_code(GPIO_TypeDef *port) {
    if (port == GPIOA) { return 0U; }
    if (port == GPIOB) { return 1U; }
    if (port == GPIOC) { return 2U; }
    if (port == GPIOD) { return 3U; }
    if (port == GPIOE) { return 4U; }
    return 0U;
}

static IRQn_Type line_to_irq(uint8_t line) {
    if (line == 0U) { return EXTI0_IRQn; }
    if (line == 1U) { return EXTI1_IRQn; }
    if (line == 2U) { return EXTI2_IRQn; }
    if (line == 3U) { return EXTI3_IRQn; }
    if (line == 4U) { return EXTI4_IRQn; }
    if (line <= 9U) { return EXTI9_5_IRQn; }
    return EXTI15_10_IRQn;
}

void BSP_EXTI_Attach(GPIO_TypeDef *port, uint8_t pin_num, uint8_t falling, uint8_t rising, BSP_ExtiCb_t cb) {
    uint32_t reg_idx, shift, mask;
    IRQn_Type irq;
    if (pin_num > 15U) { return; }

    F4_EnableGpioClk(port);
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    (void)RCC->APB2ENR;

    s_exti_cb[pin_num] = cb;
    reg_idx = pin_num >> 2;
    shift = (uint32_t)(pin_num & 0x03U) * 4U;
    SYSCFG->EXTICR[reg_idx] = (SYSCFG->EXTICR[reg_idx] & ~(0x0FUL << shift)) | (port_to_code(port) << shift);

    mask = 1UL << pin_num;
    EXTI->PR = mask;
    if (falling) { EXTI->FTSR |= mask; } else { EXTI->FTSR &= ~mask; }
    if (rising)  { EXTI->RTSR |= mask; } else { EXTI->RTSR &= ~mask; }
    EXTI->IMR |= mask;

    irq = line_to_irq(pin_num);
    NVIC_SetPriority(irq, 1U);
    NVIC_EnableIRQ(irq);
}

static void dispatch_line(uint8_t line) {
    uint32_t mask = 1UL << line;
    if ((EXTI->PR & mask) != 0U) {
        EXTI->PR = mask;
        if (s_exti_cb[line] != 0) { s_exti_cb[line](); }
    }
}

void EXTI0_IRQHandler(void) { dispatch_line(0U); }
void EXTI1_IRQHandler(void) { dispatch_line(1U); }
void EXTI2_IRQHandler(void) { dispatch_line(2U); }
void EXTI3_IRQHandler(void) { dispatch_line(3U); }
void EXTI4_IRQHandler(void) { dispatch_line(4U); }
void EXTI9_5_IRQHandler(void) {
    uint8_t i; for (i = 5U; i <= 9U; i++) { dispatch_line(i); }
}
void EXTI15_10_IRQHandler(void) {
    uint8_t i; for (i = 10U; i <= 15U; i++) { dispatch_line(i); }
}
