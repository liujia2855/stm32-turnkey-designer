#ifndef __BSP_F4_WATCHDOG_H
#define __BSP_F4_WATCHDOG_H

#include "stm32f407xx_min.h"

const char *BSP_ResetCause_ReadAndClear(void);
void BSP_IWDG_Init(uint16_t timeout_ms);
void BSP_IWDG_Feed(void);

#endif /* __BSP_F4_WATCHDOG_H */
