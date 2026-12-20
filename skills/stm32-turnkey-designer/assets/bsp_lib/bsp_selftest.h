#ifndef __BSP_SELFTEST_H
#define __BSP_SELFTEST_H

#include "stm32f10x.h"
#include <stdint.h>

/* Run power-on self test banner, reset cause, clock check and optional I2C bus scan. */
void BSP_SelfTest_RunPOST(const char *app_name, uint8_t scan_i2c);

/* Non-blocking single-char serial diagnostic CLI over USART1 ('?' help, 'i' i2c scan, '0' estop). */
void BSP_SelfTest_PollCLI(void (*estop_cb)(void));

#endif /* __BSP_SELFTEST_H */
