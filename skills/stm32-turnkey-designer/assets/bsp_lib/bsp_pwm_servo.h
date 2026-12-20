#ifndef __BSP_PWM_SERVO_H
#define __BSP_PWM_SERVO_H

#include "stm32f10x.h"
#include <stdint.h>

/* Initialize TIMx PWM channel with safe initial CCR = 0 */
void BSP_PWM_InitChannel(TIM_TypeDef *tim, uint8_t channel, uint16_t psc, uint16_t arr);
/* TIM1 complementary CH1 (PA8) + CH1N (PB13) with hardware dead-time and optional BKIN (PB12) brake */
void BSP_TIM1_CompDeadTime_Init(uint16_t psc, uint16_t arr, uint8_t deadtime_dtg, uint8_t enable_bkin);
void BSP_PWM_SetCompare(TIM_TypeDef *tim, uint8_t channel, uint16_t ccr);

/* Servo helpers assuming 50 Hz timer: PSC = 71 (1 MHz = 1 us tick), ARR = 19999 (20 ms) */
void BSP_Servo_SetAngle(TIM_TypeDef *tim, uint8_t channel, int16_t angle_deg);
int16_t BSP_Servo_RampStep(int16_t cur_deg, int16_t target_deg, int16_t step_deg);

#endif /* __BSP_PWM_SERVO_H */
