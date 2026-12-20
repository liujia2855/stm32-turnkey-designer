#ifndef __BSP_EXTI_H
#define __BSP_EXTI_H

#include "stm32f10x.h"
#include <stdint.h>

typedef void (*BSP_ExtiCb_t)(void);

/* Attach hardware EXTI line (0..15) using AFIO on STM32F103 */
void BSP_EXTI_Attach(GPIO_TypeDef *port, uint8_t pin_num, uint8_t falling, uint8_t rising, BSP_ExtiCb_t cb);

#endif /* __BSP_EXTI_H */
