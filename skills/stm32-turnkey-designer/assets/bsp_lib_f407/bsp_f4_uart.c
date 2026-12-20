#include "bsp_f4_uart.h"

static volatile uint8_t s_u1_rx[BSP_UART_RX_BUF_SIZE];
static volatile uint16_t s_u1_head = 0U, s_u1_tail = 0U;
static volatile uint8_t s_u2_rx[BSP_UART_RX_BUF_SIZE];
static volatile uint16_t s_u2_head = 0U, s_u2_tail = 0U;
static volatile uint8_t s_u3_rx[BSP_UART_RX_BUF_SIZE];
static volatile uint16_t s_u3_head = 0U, s_u3_tail = 0U;

static GPIO_TypeDef *s_rs485_port = 0;
static uint16_t s_rs485_pin = 0U;

static uint32_t calc_brr(uint32_t pclk_hz, uint32_t baud) {
    if (baud == 0U) { baud = 115200U; }
    return (pclk_hz + (baud / 2U)) / baud;
}

static void uart_irq_service(USART_TypeDef *u, volatile uint8_t *buf,
                             volatile uint16_t *head, volatile uint16_t *tail) {
    uint32_t sr = u->SR;
    if ((sr & USART_SR_ORE) != 0U) {
        volatile uint32_t tmp = u->DR;
        (void)tmp;
    }
    if ((sr & USART_SR_RXNE) != 0U) {
        uint8_t ch = (uint8_t)(u->DR & 0xFFU);
        uint16_t nxt = (uint16_t)((*head + 1U) % BSP_UART_RX_BUF_SIZE);
        if (nxt != *tail) {
            buf[*head] = ch;
            *head = nxt;
        }
    }
}

static void uart_send_byte(USART_TypeDef *u, uint8_t b) {
    uint32_t timeout = 200000U;
    while (((u->SR & USART_SR_TXE) == 0U) && (timeout > 0U)) {
        timeout--;
    }
    u->DR = b;
}

void BSP_UART1_Init(uint32_t baud) {
    GPIO_InitTypeDef g;
    /* APB2 = 84 MHz (or SystemCoreClock if fallback HSI 16 MHz) */
    uint32_t pclk2 = (SystemCoreClock > 84000000UL) ? (SystemCoreClock / 2U) : SystemCoreClock;

    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
    g.Pin = GPIO_PIN_9 | GPIO_PIN_10;
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF7_USART1;
    HAL_GPIO_Init(GPIOA, &g);

    USART1->CR1 = 0U;
    USART1->BRR = calc_brr(pclk2, baud);
    USART1->CR1 = (1UL << 13) | (1UL << 5) | (1UL << 3) | (1UL << 2); /* UE, RXNEIE, TE, RE */
    NVIC_SetPriority(USART1_IRQn, 2U);
    NVIC_EnableIRQ(USART1_IRQn);
}

void USART1_IRQHandler(void) { uart_irq_service(USART1, s_u1_rx, &s_u1_head, &s_u1_tail); }
void BSP_UART1_PollError(void) {
    if ((USART1->SR & USART_SR_ORE) != 0U) { volatile uint32_t d = USART1->DR; (void)d; }
}
void BSP_UART1_SendByte(uint8_t b) { uart_send_byte(USART1, b); }
void BSP_UART1_SendStr(const char *s) { while (*s != '\0') { uart_send_byte(USART1, (uint8_t)*s++); } }
void BSP_UART1_SendUint(uint32_t v) {
    char buf[12]; int i = 0;
    if (v == 0U) { uart_send_byte(USART1, '0'); return; }
    while (v > 0U) { buf[i++] = (char)('0' + (v % 10U)); v /= 10U; }
    while (i > 0) { uart_send_byte(USART1, (uint8_t)buf[--i]); }
}
void BSP_UART1_SendInt(int32_t v) {
    if (v < 0) { uart_send_byte(USART1, '-'); BSP_UART1_SendUint((uint32_t)(-(v + 1)) + 1U); }
    else { BSP_UART1_SendUint((uint32_t)v); }
}
uint8_t BSP_UART1_ReadByte(uint8_t *out) {
    if (s_u1_head == s_u1_tail) { return 0U; }
    *out = s_u1_rx[s_u1_tail];
    s_u1_tail = (uint16_t)((s_u1_tail + 1U) % BSP_UART_RX_BUF_SIZE);
    return 1U;
}

void BSP_UART2_Init(uint32_t baud) {
    GPIO_InitTypeDef g;
    uint32_t pclk1 = (SystemCoreClock > 42000000UL) ? (SystemCoreClock / 4U) : SystemCoreClock;

    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    g.Pin = GPIO_PIN_2 | GPIO_PIN_3;
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &g);

    USART2->CR1 = 0U;
    USART2->BRR = calc_brr(pclk1, baud);
    USART2->CR1 = (1UL << 13) | (1UL << 5) | (1UL << 3) | (1UL << 2);
    NVIC_SetPriority(USART2_IRQn, 2U);
    NVIC_EnableIRQ(USART2_IRQn);
}

void USART2_IRQHandler(void) { uart_irq_service(USART2, s_u2_rx, &s_u2_head, &s_u2_tail); }
void BSP_UART2_PollError(void) {
    if ((USART2->SR & USART_SR_ORE) != 0U) { volatile uint32_t d = USART2->DR; (void)d; }
}
void BSP_UART2_SendByte(uint8_t b) { uart_send_byte(USART2, b); }
void BSP_UART2_SendBuf(const uint8_t *buf, uint16_t len) {
    uint16_t i; for (i = 0U; i < len; i++) { uart_send_byte(USART2, buf[i]); }
}
uint8_t BSP_UART2_ReadByte(uint8_t *out) {
    if (s_u2_head == s_u2_tail) { return 0U; }
    *out = s_u2_rx[s_u2_tail];
    s_u2_tail = (uint16_t)((s_u2_tail + 1U) % BSP_UART_RX_BUF_SIZE);
    return 1U;
}

void BSP_UART3_Init(uint32_t baud) {
    GPIO_InitTypeDef g;
    uint32_t pclk1 = (SystemCoreClock > 42000000UL) ? (SystemCoreClock / 4U) : SystemCoreClock;

    RCC->APB1ENR |= RCC_APB1ENR_USART3EN;
    g.Pin = GPIO_PIN_10 | GPIO_PIN_11;
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF7_USART3;
    HAL_GPIO_Init(GPIOB, &g);

    USART3->CR1 = 0U;
    USART3->BRR = calc_brr(pclk1, baud);
    USART3->CR1 = (1UL << 13) | (1UL << 5) | (1UL << 3) | (1UL << 2);
    NVIC_SetPriority(USART3_IRQn, 2U);
    NVIC_EnableIRQ(USART3_IRQn);
}

void USART3_IRQHandler(void) { uart_irq_service(USART3, s_u3_rx, &s_u3_head, &s_u3_tail); }
void BSP_UART3_PollError(void) {
    if ((USART3->SR & USART_SR_ORE) != 0U) { volatile uint32_t d = USART3->DR; (void)d; }
}
void BSP_UART3_SendByte(uint8_t b) { uart_send_byte(USART3, b); }
void BSP_UART3_SendStr(const char *s) { while (*s != '\0') { uart_send_byte(USART3, (uint8_t)*s++); } }
uint8_t BSP_UART3_ReadByte(uint8_t *out) {
    if (s_u3_head == s_u3_tail) { return 0U; }
    *out = s_u3_rx[s_u3_tail];
    s_u3_tail = (uint16_t)((s_u3_tail + 1U) % BSP_UART_RX_BUF_SIZE);
    return 1U;
}

void BSP_RS485_Init(GPIO_TypeDef *de_port, uint16_t de_pin, uint32_t baud) {
    GPIO_InitTypeDef g;
    s_rs485_port = de_port;
    s_rs485_pin = de_pin;
    BSP_UART2_Init(baud);
    HAL_GPIO_WritePin(de_port, de_pin, GPIO_PIN_RESET); /* Safe RX mode */
    g.Pin = de_pin;
    g.Mode = GPIO_MODE_OUTPUT_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    g.Alternate = 0U;
    HAL_GPIO_Init(de_port, &g);
}

void BSP_RS485_SendBuf(const uint8_t *buf, uint16_t len) {
    uint32_t timeout = 400000U;
    if (s_rs485_port == 0) { return; }
    HAL_GPIO_WritePin(s_rs485_port, s_rs485_pin, GPIO_PIN_SET);
    BSP_UART2_SendBuf(buf, len);
    while (((USART2->SR & USART_SR_TC) == 0U) && (timeout > 0U)) {
        timeout--;
    }
    HAL_GPIO_WritePin(s_rs485_port, s_rs485_pin, GPIO_PIN_RESET);
}

void BSP_DFPlayer_SendCmd(uint8_t cmd, uint16_t param) {
    uint8_t frame[10];
    uint16_t sum = 0U, checksum;
    uint8_t i;
    frame[0] = 0x7EU;
    frame[1] = 0xFFU;
    frame[2] = 0x06U;
    frame[3] = cmd;
    frame[4] = 0x00U;
    frame[5] = (uint8_t)(param >> 8);
    frame[6] = (uint8_t)(param & 0xFFU);
    for (i = 1U; i <= 6U; i++) { sum = (uint16_t)(sum + frame[i]); }
    checksum = (uint16_t)(0U - sum);
    frame[7] = (uint8_t)(checksum >> 8);
    frame[8] = (uint8_t)(checksum & 0xFFU);
    frame[9] = 0xEFU;
    BSP_UART2_SendBuf(frame, 10U);
}

void BSP_DFPlayer_PlayTrack(uint16_t track) {
    BSP_DFPlayer_SendCmd(0x03U, track);
}

void BSP_DFPlayer_SetVolume(uint8_t vol) {
    if (vol > 30U) { vol = 30U; }
    BSP_DFPlayer_SendCmd(0x06U, vol);
}
