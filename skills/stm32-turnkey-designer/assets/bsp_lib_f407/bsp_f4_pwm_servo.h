#ifndef __BSP_F4_PWM_SERVO_H
#define __BSP_F4_PWM_SERVO_H

#include "stm32f4xx_hal_compat.h"

/* Glitch-free PWM init (safe CCR=0). Note: TIM1=168 MHz, TIM2-4=84 MHz on F407! */
void BSP_PWM_InitChannel(TIM_TypeDef *tim, uint8_t channel, uint16_t psc, uint16_t arr);
/* TIM1 complementary CH1 (PA8 AF1) + CH1N (PB13 AF1) + optional BKIN (PB12 AF1) */
void BSP_TIM1_CompDeadTime_Init(uint16_t psc, uint16_t arr, uint8_t deadtime_dtg, uint8_t enable_bkin);
void BSP_PWM_SetCompare(TIM_TypeDef *tim, uint8_t channel, uint16_t ccr);
/* Servo helpers assuming 50 Hz (1 us tick): TIM2-4 PSC=83, ARR=19999 */
void BSP_Servo_SetAngle(TIM_TypeDef *tim, uint8_t channel, int16_t angle_deg);
int16_t BSP_Servo_RampStep(int16_t cur_deg, int16_t target_deg, int16_t step_deg);

#endif /* __BSP_F4_PWM_SERVO_H */
