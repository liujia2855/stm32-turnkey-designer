#ifndef __BSP_F4_EXTI_H
#define __BSP_F4_EXTI_H

#include "stm32f4xx_hal_compat.h"

typedef void (*BSP_ExtiCb_t)(void);

/* Attach hardware EXTI line (0..15) using SYSCFG->EXTICR on STM32F407 */
void BSP_EXTI_Attach(GPIO_TypeDef *port, uint8_t pin_num, uint8_t falling, uint8_t rising, BSP_ExtiCb_t cb);

#endif /* __BSP_F4_EXTI_H */
