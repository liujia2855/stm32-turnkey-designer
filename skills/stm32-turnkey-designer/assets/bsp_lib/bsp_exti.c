#include "bsp_exti.h"

static BSP_ExtiCb_t s_exti_cb[16];

static uint8_t port_to_src(GPIO_TypeDef *port) {
    if (port == GPIOA) { return GPIO_PortSourceGPIOA; }
    if (port == GPIOB) { return GPIO_PortSourceGPIOB; }
    if (port == GPIOC) { return GPIO_PortSourceGPIOC; }
    if (port == GPIOD) { return GPIO_PortSourceGPIOD; }
    return GPIO_PortSourceGPIOA;
}

static uint8_t line_to_irq(uint8_t line) {
    if (line == 0U) { return EXTI0_IRQn; }
    if (line == 1U) { return EXTI1_IRQn; }
    if (line == 2U) { return EXTI2_IRQn; }
    if (line == 3U) { return EXTI3_IRQn; }
    if (line == 4U) { return EXTI4_IRQn; }
    if (line <= 9U) { return EXTI9_5_IRQn; }
    return EXTI15_10_IRQn;
}

void BSP_EXTI_Attach(GPIO_TypeDef *port, uint8_t pin_num, uint8_t falling, uint8_t rising, BSP_ExtiCb_t cb) {
    EXTI_InitTypeDef exti;
    NVIC_InitTypeDef nvic;
    uint32_t line_mask;
    if (pin_num > 15U) { return; }

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
    s_exti_cb[pin_num] = cb;
    GPIO_EXTILineConfig(port_to_src(port), pin_num);

    line_mask = 1UL << pin_num;
    EXTI_ClearITPendingBit(line_mask);
    exti.EXTI_Line = line_mask;
    exti.EXTI_Mode = EXTI_Mode_Interrupt;
    if (falling && rising) { exti.EXTI_Trigger = EXTI_Trigger_Rising_Falling; }
    else if (rising)       { exti.EXTI_Trigger = EXTI_Trigger_Rising; }
    else                   { exti.EXTI_Trigger = EXTI_Trigger_Falling; }
    exti.EXTI_LineCmd = ENABLE;
    EXTI_Init(&exti);

    nvic.NVIC_IRQChannel = line_to_irq(pin_num);
    nvic.NVIC_IRQChannelPreemptionPriority = 1U;
    nvic.NVIC_IRQChannelSubPriority = 0U;
    nvic.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic);
}

static void dispatch_line(uint8_t line) {
    uint32_t mask = 1UL << line;
    if (EXTI_GetITStatus(mask) != RESET) {
        EXTI_ClearITPendingBit(mask);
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
