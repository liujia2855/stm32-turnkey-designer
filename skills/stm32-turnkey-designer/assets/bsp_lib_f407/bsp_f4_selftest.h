#ifndef __BSP_F4_SELFTEST_H
#define __BSP_F4_SELFTEST_H

#include "stm32f4xx_hal_compat.h"

void BSP_SelfTest_RunPOST(const char *app_name, uint8_t scan_i2c);
void BSP_SelfTest_PollCLI(void (*estop_cb)(void));

#endif /* __BSP_F4_SELFTEST_H */
