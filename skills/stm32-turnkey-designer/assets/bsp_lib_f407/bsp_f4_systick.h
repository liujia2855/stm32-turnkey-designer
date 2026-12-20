#ifndef __BSP_F4_SYSTICK_H
#define __BSP_F4_SYSTICK_H

#include "stm32f4xx_hal_compat.h"

void BSP_SysTick_Init(void);
uint32_t BSP_Millis(void);
void BSP_DelayMs(uint32_t ms);
void BSP_DelayUs(uint32_t us);
uint32_t HAL_GetTick(void);
void HAL_Delay(uint32_t ms);

#endif /* __BSP_F4_SYSTICK_H */
