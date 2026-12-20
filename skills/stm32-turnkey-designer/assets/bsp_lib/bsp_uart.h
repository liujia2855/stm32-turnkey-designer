#ifndef __BSP_UART_H
#define __BSP_UART_H

#include "stm32f10x.h"
#include <stdint.h>

#define BSP_UART_RX_BUF_SIZE 128U

void BSP_UART1_Init(uint32_t baud);
void BSP_UART1_SendByte(uint8_t b);
void BSP_UART1_SendStr(const char *s);
void BSP_UART1_SendUint(uint32_t v);
void BSP_UART1_SendInt(int32_t v);
void BSP_UART1_PollError(void);
uint8_t BSP_UART1_ReadByte(uint8_t *out);

void BSP_UART2_Init(uint32_t baud);
void BSP_UART2_SendByte(uint8_t b);
void BSP_UART2_SendBuf(const uint8_t *buf, uint16_t len);
void BSP_UART2_PollError(void);
uint8_t BSP_UART2_ReadByte(uint8_t *out);

void BSP_UART3_Init(uint32_t baud);
void BSP_UART3_SendByte(uint8_t b);
void BSP_UART3_SendStr(const char *s);
void BSP_UART3_PollError(void);
uint8_t BSP_UART3_ReadByte(uint8_t *out);

/* RS-485 half-duplex send with strict USART_FLAG_TC wait */
void BSP_RS485_Init(GPIO_TypeDef *de_port, uint16_t de_pin, uint32_t baud);
void BSP_RS485_SendBuf(const uint8_t *buf, uint16_t len);

/* DFPlayer Mini MP3 10-byte framed command over USART2 */
void BSP_DFPlayer_SendCmd(uint8_t cmd, uint16_t param);
void BSP_DFPlayer_PlayTrack(uint16_t track);
void BSP_DFPlayer_SetVolume(uint8_t vol);

#endif /* __BSP_UART_H */
