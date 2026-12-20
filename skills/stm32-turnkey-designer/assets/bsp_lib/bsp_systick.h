#ifndef __BSP_SYSTICK_H
#define __BSP_SYSTICK_H

#include "stm32f10x.h"
#include <stdint.h>

void BSP_SysTick_Init(void);
uint32_t BSP_Millis(void);
void BSP_DelayMs(uint32_t ms);
void BSP_DelayUs(uint32_t us);

#endif /* __BSP_SYSTICK_H */
