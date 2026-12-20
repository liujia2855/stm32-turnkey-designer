#ifndef __BSP_WATCHDOG_H
#define __BSP_WATCHDOG_H

#include "stm32f10x.h"
#include <stdint.h>

/* Read hardware reset cause from RCC->CSR and clear all reset flags. */
const char *BSP_ResetCause_ReadAndClear(void);

/* Configure IWDG on internal ~40 kHz LSI (supported timeout: 100..6500 ms). */
void BSP_IWDG_Init(uint16_t timeout_ms);
void BSP_IWDG_Feed(void);

#endif /* __BSP_WATCHDOG_H */
