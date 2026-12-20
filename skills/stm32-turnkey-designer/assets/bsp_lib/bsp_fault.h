#ifndef __BSP_FAULT_H
#define __BSP_FAULT_H

#include "stm32f10x.h"
#include <stdint.h>

typedef void (*BSP_SafeOffFn_t)(void);

/* Register an emergency actuator shutdown callback executed on HardFault/BusFault/UsageFault. */
void BSP_Fault_RegisterSafeOff(BSP_SafeOffFn_t fn);

#endif /* __BSP_FAULT_H */
