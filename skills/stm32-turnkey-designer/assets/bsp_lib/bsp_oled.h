#ifndef __BSP_OLED_H
#define __BSP_OLED_H

#include <stdint.h>

#define OLED_I2C_ADDR 0x3CU

void BSP_OLED_Init(void);
void BSP_OLED_Clear(void);
void BSP_OLED_ShowChar(uint8_t row, uint8_t col, char ch);
void BSP_OLED_ShowStr(uint8_t row, uint8_t col, const char *str);
void BSP_OLED_ShowUint(uint8_t row, uint8_t col, uint32_t val, uint8_t digits);
void BSP_OLED_Flush(void);

#endif /* __BSP_OLED_H */
