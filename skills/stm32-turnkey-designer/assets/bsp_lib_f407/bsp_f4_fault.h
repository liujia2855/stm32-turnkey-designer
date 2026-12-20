#ifndef __BSP_F4_FAULT_H
#define __BSP_F4_FAULT_H

#include "stm32f4xx_hal_compat.h"

typedef void (*BSP_SafeOffFn_t)(void);

void BSP_Fault_RegisterSafeOff(BSP_SafeOffFn_t fn);

#endif /* __BSP_F4_FAULT_H */
