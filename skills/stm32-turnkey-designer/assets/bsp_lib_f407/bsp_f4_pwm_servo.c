#include "bsp_f4_pwm_servo.h"

static void enable_tim_clk(TIM_TypeDef *tim) {
    if (tim == TIM1)      { RCC->APB2ENR |= RCC_APB2ENR_TIM1EN; }
    else if (tim == TIM2) { RCC->APB1ENR |= RCC_APB1ENR_TIM2EN; }
    else if (tim == TIM3) { RCC->APB1ENR |= RCC_APB1ENR_TIM3EN; }
    else if (tim == TIM4) { RCC->APB1ENR |= RCC_APB1ENR_TIM4EN; }
}

void BSP_PWM_InitChannel(TIM_TypeDef *tim, uint8_t channel, uint16_t psc, uint16_t arr) {
    enable_tim_clk(tim);
    if (!(((tim->CR1 & TIM_CR1_CEN) != 0U) && (tim->PSC == psc) && (tim->ARR == arr))) {
        tim->PSC = psc;
        tim->ARR = arr;
        tim->CR1 = TIM_CR1_ARPE;
        tim->EGR = 1U; /* UG: latch PSC/ARR */
    }

    if (channel == 1U) {
        tim->CCMR1 = (tim->CCMR1 & ~0x00FFUL) | 0x0068UL; /* PWM1 + OC1PE */
        tim->CCR1 = 0U;
        tim->CCER |= (1UL << 0);
    } else if (channel == 2U) {
        tim->CCMR1 = (tim->CCMR1 & ~0xFF00UL) | 0x6800UL;
        tim->CCR2 = 0U;
        tim->CCER |= (1UL << 4);
    } else if (channel == 3U) {
        tim->CCMR2 = (tim->CCMR2 & ~0x00FFUL) | 0x0068UL;
        tim->CCR3 = 0U;
        tim->CCER |= (1UL << 8);
    } else if (channel == 4U) {
        tim->CCMR2 = (tim->CCMR2 & ~0xFF00UL) | 0x6800UL;
        tim->CCR4 = 0U;
        tim->CCER |= (1UL << 12);
    }

    if (tim == TIM1) {
        tim->BDTR |= TIM_BDTR_MOE;
    }
    tim->CR1 |= TIM_CR1_CEN;
}

void BSP_TIM1_CompDeadTime_Init(uint16_t psc, uint16_t arr, uint8_t deadtime_dtg, uint8_t enable_bkin) {
    GPIO_InitTypeDef g;
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;

    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF1_TIM1;
    g.Pin = GPIO_PIN_8;  HAL_GPIO_Init(GPIOA, &g); /* TIM1_CH1 */
    g.Pin = GPIO_PIN_13; HAL_GPIO_Init(GPIOB, &g); /* TIM1_CH1N */
    if (enable_bkin != 0U) {
        g.Pin = GPIO_PIN_12;
        g.Pull = GPIO_PULLUP;
        HAL_GPIO_Init(GPIOB, &g); /* TIM1_BKIN */
    }

    TIM1->PSC = psc;
    TIM1->ARR = arr;
    TIM1->CR1 = TIM_CR1_ARPE | (1UL << 5); /* Center-aligned mode 1 */
    TIM1->CCMR1 = (TIM1->CCMR1 & ~0x00FFUL) | 0x0068UL;
    TIM1->CCR1 = 0U; /* Safe off */
    TIM1->CCER = (1UL << 0) | (1UL << 2); /* CC1E | CC1NE */
    TIM1->BDTR = (uint32_t)deadtime_dtg | (1UL << 10) | (1UL << 11) |
                 (enable_bkin ? (1UL << 12) : 0UL) | TIM_BDTR_MOE;
    TIM1->EGR = 1U;
    TIM1->CR1 |= TIM_CR1_CEN;
}

void BSP_PWM_SetCompare(TIM_TypeDef *tim, uint8_t channel, uint16_t ccr) {
    if (channel == 1U)      { tim->CCR1 = ccr; }
    else if (channel == 2U) { tim->CCR2 = ccr; }
    else if (channel == 3U) { tim->CCR3 = ccr; }
    else if (channel == 4U) { tim->CCR4 = ccr; }
}

void BSP_Servo_SetAngle(TIM_TypeDef *tim, uint8_t channel, int16_t angle_deg) {
    uint16_t pulse_us;
    if (angle_deg < 0)   { angle_deg = 0; }
    if (angle_deg > 180) { angle_deg = 180; }
    pulse_us = (uint16_t)(500 + ((int32_t)angle_deg * 2000) / 180);
    BSP_PWM_SetCompare(tim, channel, pulse_us);
}

int16_t BSP_Servo_RampStep(int16_t cur_deg, int16_t target_deg, int16_t step_deg) {
    if (step_deg <= 0) { return target_deg; }
    if (cur_deg < target_deg) { return (cur_deg + step_deg > target_deg) ? target_deg : (int16_t)(cur_deg + step_deg); }
    if (cur_deg > target_deg) { return (cur_deg - step_deg < target_deg) ? target_deg : (int16_t)(cur_deg - step_deg); }
    return cur_deg;
}
