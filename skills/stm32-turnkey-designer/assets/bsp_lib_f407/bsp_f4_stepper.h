#ifndef __BSP_F4_STEPPER_H
#define __BSP_F4_STEPPER_H

#include "stm32f4xx_hal_compat.h"

typedef struct {
    GPIO_TypeDef *port[4];
    uint16_t pin[4];
    uint8_t step_idx;
    int32_t pos_steps;
    int32_t target_steps;
    int32_t home_steps;
} Stepper4Wire_t;

typedef struct {
    GPIO_TypeDef *step_port; uint16_t step_pin;
    GPIO_TypeDef *dir_port;  uint16_t dir_pin;
    GPIO_TypeDef *en_port;   uint16_t en_pin;
    int32_t pos_steps;
} StepperStepDir_t;

/* 28BYJ-48 + ULN2003 (8-step half-stepping) */
void BSP_Stepper4_Init(Stepper4Wire_t *st,
                       GPIO_TypeDef *p0, uint16_t pin0, GPIO_TypeDef *p1, uint16_t pin1,
                       GPIO_TypeDef *p2, uint16_t pin2, GPIO_TypeDef *p3, uint16_t pin3);
void BSP_Stepper4_CoilOff(Stepper4Wire_t *st);
uint8_t BSP_Stepper4_TickMove(Stepper4Wire_t *st);
uint8_t BSP_Stepper4_Home(Stepper4Wire_t *st, GPIO_TypeDef *home_port, uint16_t home_pin,
                          uint8_t active_level, int32_t max_steps);

/* A4988 / TMC2209 Step-Dir driver (active-low EN) */
void BSP_StepDir_Init(StepperStepDir_t *sd,
                      GPIO_TypeDef *step_p, uint16_t step_pin,
                      GPIO_TypeDef *dir_p,  uint16_t dir_pin,
                      GPIO_TypeDef *en_p,   uint16_t en_pin);
void BSP_StepDir_Enable(StepperStepDir_t *sd, uint8_t en);
void BSP_StepDir_PulseStep(StepperStepDir_t *sd, uint8_t dir);

#endif /* __BSP_F4_STEPPER_H */
