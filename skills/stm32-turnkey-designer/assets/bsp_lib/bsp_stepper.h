#ifndef __BSP_STEPPER_H
#define __BSP_STEPPER_H

#include "stm32f10x.h"
#include <stdint.h>

typedef struct {
    GPIO_TypeDef *port[4];
    uint16_t pin[4];
    uint8_t step_idx;
    int32_t pos_steps;
    int32_t target_steps;
    int32_t home_steps;
} Stepper4Wire_t;

void BSP_Stepper4_Init(Stepper4Wire_t *st,
                       GPIO_TypeDef *p0, uint16_t pin0,
                       GPIO_TypeDef *p1, uint16_t pin1,
                       GPIO_TypeDef *p2, uint16_t pin2,
                       GPIO_TypeDef *p3, uint16_t pin3);
void BSP_Stepper4_CoilOff(Stepper4Wire_t *st);
uint8_t BSP_Stepper4_TickMove(Stepper4Wire_t *st);
uint8_t BSP_Stepper4_Home(Stepper4Wire_t *st, GPIO_TypeDef *home_port, uint16_t home_pin,
                          uint8_t active_level, int32_t max_steps);

#endif /* __BSP_STEPPER_H */
