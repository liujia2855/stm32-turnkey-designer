#include "bsp_pwm_servo.h"

static void enable_tim_clk(TIM_TypeDef *tim) {
    if (tim == TIM1) {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);
    } else if (tim == TIM2) {
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    } else if (tim == TIM3) {
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    } else if (tim == TIM4) {
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);
    }
}

void BSP_PWM_InitChannel(TIM_TypeDef *tim, uint8_t channel, uint16_t psc, uint16_t arr) {
    TIM_TimeBaseInitTypeDef tb;
    TIM_OCInitTypeDef oc;

    enable_tim_clk(tim);

    /* Skip TimeBase re-init if timer is already running with identical PSC/ARR */
    if (!(((tim->CR1 & TIM_CR1_CEN) != 0U) && (tim->PSC == psc) && (tim->ARR == arr))) {
        TIM_TimeBaseStructInit(&tb);
        tb.TIM_Prescaler = psc;
        tb.TIM_Period = arr;
        tb.TIM_ClockDivision = TIM_CKD_DIV1;
        tb.TIM_CounterMode = TIM_CounterMode_Up;
        TIM_TimeBaseInit(tim, &tb);
    }

    TIM_OCStructInit(&oc);
    oc.TIM_OCMode = TIM_OCMode_PWM1;
    oc.TIM_OutputState = TIM_OutputState_Enable;
    oc.TIM_Pulse = 0U; /* Safe power-on default: 0% duty */
    oc.TIM_OCPolarity = TIM_OCPolarity_High;

    if (channel == 1U) {
        TIM_OC1Init(tim, &oc);
        TIM_OC1PreloadConfig(tim, TIM_OCPreload_Enable);
    } else if (channel == 2U) {
        TIM_OC2Init(tim, &oc);
        TIM_OC2PreloadConfig(tim, TIM_OCPreload_Enable);
    } else if (channel == 3U) {
        TIM_OC3Init(tim, &oc);
        TIM_OC3PreloadConfig(tim, TIM_OCPreload_Enable);
    } else if (channel == 4U) {
        TIM_OC4Init(tim, &oc);
        TIM_OC4PreloadConfig(tim, TIM_OCPreload_Enable);
    }

    TIM_ARRPreloadConfig(tim, ENABLE);

    if (tim == TIM1) {
        /* Advanced timer requires MOE = 1 (Main Output Enable) */
        TIM_CtrlPWMOutputs(TIM1, ENABLE);
    }

    TIM_Cmd(tim, ENABLE);
}

void BSP_TIM1_CompDeadTime_Init(uint16_t psc, uint16_t arr, uint8_t deadtime_dtg, uint8_t enable_bkin) {
    TIM_TimeBaseInitTypeDef tb;
    TIM_OCInitTypeDef oc;
    TIM_BDTRInitTypeDef bdtr;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);

    TIM_TimeBaseStructInit(&tb);
    tb.TIM_Prescaler = psc;
    tb.TIM_Period = arr;
    tb.TIM_CounterMode = TIM_CounterMode_CenterAligned1;
    TIM_TimeBaseInit(TIM1, &tb);

    TIM_OCStructInit(&oc);
    oc.TIM_OCMode = TIM_OCMode_PWM1;
    oc.TIM_OutputState = TIM_OutputState_Enable;
    oc.TIM_OutputNState = TIM_OutputNState_Enable;
    oc.TIM_Pulse = 0U; /* Safe off */
    oc.TIM_OCPolarity = TIM_OCPolarity_High;
    oc.TIM_OCNPolarity = TIM_OCNPolarity_High;
    oc.TIM_OCIdleState = TIM_OCIdleState_Reset;
    oc.TIM_OCNIdleState = TIM_OCNIdleState_Reset;
    TIM_OC1Init(TIM1, &oc);
    TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);

    TIM_BDTRStructInit(&bdtr);
    bdtr.TIM_OSSRState = TIM_OSSRState_Enable;
    bdtr.TIM_OSSIState = TIM_OSSIState_Enable;
    bdtr.TIM_LOCKLevel = TIM_LOCKLevel_1;
    bdtr.TIM_DeadTime = deadtime_dtg;
    bdtr.TIM_Break = enable_bkin ? TIM_Break_Enable : TIM_Break_Disable;
    bdtr.TIM_BreakPolarity = TIM_BreakPolarity_Low;
    bdtr.TIM_AutomaticOutput = TIM_AutomaticOutput_Disable;
    TIM_BDTRConfig(TIM1, &bdtr);

    TIM_ARRPreloadConfig(TIM1, ENABLE);
    TIM_CtrlPWMOutputs(TIM1, ENABLE);
    TIM_Cmd(TIM1, ENABLE);
}

void BSP_PWM_SetCompare(TIM_TypeDef *tim, uint8_t channel, uint16_t ccr) {
    if (channel == 1U) {
        TIM_SetCompare1(tim, ccr);
    } else if (channel == 2U) {
        TIM_SetCompare2(tim, ccr);
    } else if (channel == 3U) {
        TIM_SetCompare3(tim, ccr);
    } else if (channel == 4U) {
        TIM_SetCompare4(tim, ccr);
    }
}

void BSP_Servo_SetAngle(TIM_TypeDef *tim, uint8_t channel, int16_t angle_deg) {
    uint16_t pulse_us;
    if (angle_deg < 0) { angle_deg = 0; }
    if (angle_deg > 180) { angle_deg = 180; }
    /* 0 deg -> 500 us, 180 deg -> 2500 us */
    pulse_us = (uint16_t)(500 + ((int32_t)angle_deg * 2000) / 180);
    BSP_PWM_SetCompare(tim, channel, pulse_us);
}

int16_t BSP_Servo_RampStep(int16_t cur_deg, int16_t target_deg, int16_t step_deg) {
    if (step_deg <= 0) {
        return target_deg;
    }
    if (cur_deg < target_deg) {
        return (cur_deg + step_deg > target_deg) ? target_deg : (int16_t)(cur_deg + step_deg);
    }
    if (cur_deg > target_deg) {
        return (cur_deg - step_deg < target_deg) ? target_deg : (int16_t)(cur_deg - step_deg);
    }
    return cur_deg;
}
