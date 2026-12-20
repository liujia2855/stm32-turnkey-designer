#include "bsp_uart.h"

static volatile uint8_t s_u1_rx[BSP_UART_RX_BUF_SIZE];
static volatile uint16_t s_u1_head = 0U;
static volatile uint16_t s_u1_tail = 0U;

static volatile uint8_t s_u2_rx[BSP_UART_RX_BUF_SIZE];
static volatile uint16_t s_u2_head = 0U;
static volatile uint16_t s_u2_tail = 0U;

static GPIO_TypeDef *s_rs485_port = 0;
static uint16_t s_rs485_pin = 0U;

void BSP_UART1_Init(uint32_t baud) {
    GPIO_InitTypeDef gpio;
    USART_InitTypeDef usart;
    NVIC_InitTypeDef nvic;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1, ENABLE);

    /* PA9: USART1_TX (AF_PP) */
    gpio.GPIO_Pin = GPIO_Pin_9;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &gpio);

    /* PA10: USART1_RX (FT pin, floating input - no internal pull for 5V tolerance) */
    gpio.GPIO_Pin = GPIO_Pin_10;
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &gpio);

    usart.USART_BaudRate = baud;
    usart.USART_WordLength = USART_WordLength_8b;
    usart.USART_StopBits = USART_StopBits_1;
    usart.USART_Parity = USART_Parity_No;
    usart.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    usart.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &usart);

    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

    nvic.NVIC_IRQChannel = USART1_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 2U;
    nvic.NVIC_IRQChannelSubPriority = 0U;
    nvic.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic);

    USART_Cmd(USART1, ENABLE);
}

void USART1_IRQHandler(void) {
    if (USART_GetFlagStatus(USART1, USART_FLAG_ORE) != RESET) {
        volatile uint32_t sr = USART1->SR;
        volatile uint32_t dr = USART1->DR;
        (void)sr;
        (void)dr;
    }
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET) {
        uint8_t ch = (uint8_t)(USART_ReceiveData(USART1) & 0xFFU);
        uint16_t next = (uint16_t)((s_u1_head + 1U) % BSP_UART_RX_BUF_SIZE);
        if (next != s_u1_tail) {
            s_u1_rx[s_u1_head] = ch;
            s_u1_head = next;
        }
    }
}

void BSP_UART1_PollError(void) {
    if (USART1->SR & USART_SR_ORE) {
        volatile uint32_t tmp = USART1->SR;
        tmp = USART1->DR;
        (void)tmp;
    }
}

void BSP_UART1_SendByte(uint8_t b) {
    uint32_t timeout = 100000U;
    while ((USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) && (timeout > 0U)) {
        timeout--;
    }
    USART_SendData(USART1, b);
}

void BSP_UART1_SendStr(const char *s) {
    while (*s != '\0') {
        BSP_UART1_SendByte((uint8_t)(*s));
        s++;
    }
}

void BSP_UART1_SendUint(uint32_t v) {
    char buf[12];
    int i = 0;
    if (v == 0U) {
        BSP_UART1_SendByte('0');
        return;
    }
    while (v > 0U) {
        buf[i++] = (char)('0' + (v % 10U));
        v /= 10U;
    }
    while (i > 0) {
        BSP_UART1_SendByte((uint8_t)buf[--i]);
    }
}

void BSP_UART1_SendInt(int32_t v) {
    if (v < 0) {
        BSP_UART1_SendByte('-');
        BSP_UART1_SendUint((uint32_t)(-(v + 1)) + 1U);
    } else {
        BSP_UART1_SendUint((uint32_t)v);
    }
}

uint8_t BSP_UART1_ReadByte(uint8_t *out) {
    if (s_u1_head == s_u1_tail) {
        return 0U;
    }
    *out = s_u1_rx[s_u1_tail];
    s_u1_tail = (uint16_t)((s_u1_tail + 1U) % BSP_UART_RX_BUF_SIZE);
    return 1U;
}

void BSP_UART2_Init(uint32_t baud) {
    GPIO_InitTypeDef gpio;
    USART_InitTypeDef usart;
    NVIC_InitTypeDef nvic;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

    /* PA2: USART2_TX */
    gpio.GPIO_Pin = GPIO_Pin_2;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &gpio);

    /* PA3: USART2_RX (non-FT, 3.3V only) */
    gpio.GPIO_Pin = GPIO_Pin_3;
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &gpio);

    usart.USART_BaudRate = baud;
    usart.USART_WordLength = USART_WordLength_8b;
    usart.USART_StopBits = USART_StopBits_1;
    usart.USART_Parity = USART_Parity_No;
    usart.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    usart.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART2, &usart);

    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);

    nvic.NVIC_IRQChannel = USART2_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 2U;
    nvic.NVIC_IRQChannelSubPriority = 1U;
    nvic.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic);

    USART_Cmd(USART2, ENABLE);
}

void USART2_IRQHandler(void) {
    if (USART_GetFlagStatus(USART2, USART_FLAG_ORE) != RESET) {
        volatile uint32_t sr = USART2->SR;
        volatile uint32_t dr = USART2->DR;
        (void)sr;
        (void)dr;
    }
    if (USART_GetITStatus(USART2, USART_IT_RXNE) != RESET) {
        uint8_t ch = (uint8_t)(USART_ReceiveData(USART2) & 0xFFU);
        uint16_t next = (uint16_t)((s_u2_head + 1U) % BSP_UART_RX_BUF_SIZE);
        if (next != s_u2_tail) {
            s_u2_rx[s_u2_head] = ch;
            s_u2_head = next;
        }
    }
}

void BSP_UART2_PollError(void) {
    if (USART2->SR & USART_SR_ORE) {
        volatile uint32_t tmp = USART2->SR;
        tmp = USART2->DR;
        (void)tmp;
    }
}

void BSP_UART2_SendByte(uint8_t b) {
    uint32_t timeout = 100000U;
    while ((USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET) && (timeout > 0U)) {
        timeout--;
    }
    USART_SendData(USART2, b);
}

void BSP_UART2_SendBuf(const uint8_t *buf, uint16_t len) {
    uint16_t i;
    for (i = 0U; i < len; i++) {
        BSP_UART2_SendByte(buf[i]);
    }
}

uint8_t BSP_UART2_ReadByte(uint8_t *out) {
    if (s_u2_head == s_u2_tail) {
        return 0U;
    }
    *out = s_u2_rx[s_u2_tail];
    s_u2_tail = (uint16_t)((s_u2_tail + 1U) % BSP_UART_RX_BUF_SIZE);
    return 1U;
}

static volatile uint8_t s_u3_rx[BSP_UART_RX_BUF_SIZE];
static volatile uint16_t s_u3_head = 0U;
static volatile uint16_t s_u3_tail = 0U;

void BSP_UART3_Init(uint32_t baud) {
    GPIO_InitTypeDef gpio;
    USART_InitTypeDef usart;
    NVIC_InitTypeDef nvic;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);

    gpio.GPIO_Pin = GPIO_Pin_10;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &gpio);

    gpio.GPIO_Pin = GPIO_Pin_11;
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOB, &gpio);

    usart.USART_BaudRate = baud;
    usart.USART_WordLength = USART_WordLength_8b;
    usart.USART_StopBits = USART_StopBits_1;
    usart.USART_Parity = USART_Parity_No;
    usart.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    usart.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART3, &usart);

    USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);

    nvic.NVIC_IRQChannel = USART3_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 2U;
    nvic.NVIC_IRQChannelSubPriority = 2U;
    nvic.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic);

    USART_Cmd(USART3, ENABLE);
}

void USART3_IRQHandler(void) {
    if (USART_GetFlagStatus(USART3, USART_FLAG_ORE) != RESET) {
        volatile uint32_t sr = USART3->SR;
        volatile uint32_t dr = USART3->DR;
        (void)sr;
        (void)dr;
    }
    if (USART_GetITStatus(USART3, USART_IT_RXNE) != RESET) {
        uint8_t ch = (uint8_t)(USART_ReceiveData(USART3) & 0xFFU);
        uint16_t next = (uint16_t)((s_u3_head + 1U) % BSP_UART_RX_BUF_SIZE);
        if (next != s_u3_tail) {
            s_u3_rx[s_u3_head] = ch;
            s_u3_head = next;
        }
    }
}

void BSP_UART3_PollError(void) {
    if (USART3->SR & USART_SR_ORE) {
        volatile uint32_t tmp = USART3->SR;
        tmp = USART3->DR;
        (void)tmp;
    }
}

void BSP_UART3_SendByte(uint8_t b) {
    uint32_t timeout = 100000U;
    while ((USART_GetFlagStatus(USART3, USART_FLAG_TXE) == RESET) && (timeout > 0U)) {
        timeout--;
    }
    USART_SendData(USART3, b);
}

void BSP_UART3_SendStr(const char *s) {
    while (*s != '\0') {
        BSP_UART3_SendByte((uint8_t)(*s));
        s++;
    }
}

uint8_t BSP_UART3_ReadByte(uint8_t *out) {
    if (s_u3_head == s_u3_tail) {
        return 0U;
    }
    *out = s_u3_rx[s_u3_tail];
    s_u3_tail = (uint16_t)((s_u3_tail + 1U) % BSP_UART_RX_BUF_SIZE);
    return 1U;
}

static void uart_enable_gpio_clk(GPIO_TypeDef *port) {
    if (port == GPIOA) {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    } else if (port == GPIOB) {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    } else if (port == GPIOC) {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    } else if (port == GPIOD) {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);
    }
}

void BSP_RS485_Init(GPIO_TypeDef *de_port, uint16_t de_pin, uint32_t baud) {
    GPIO_InitTypeDef gpio;
    s_rs485_port = de_port;
    s_rs485_pin = de_pin;

    BSP_UART2_Init(baud);
    uart_enable_gpio_clk(de_port);

    gpio.GPIO_Pin = de_pin;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_ResetBits(de_port, de_pin); /* Safe RX mode on boot */
    GPIO_Init(de_port, &gpio);
}

void BSP_RS485_SendBuf(const uint8_t *buf, uint16_t len) {
    uint16_t i;
    uint32_t timeout = 200000U;
    if (s_rs485_port == 0) {
        return;
    }
    GPIO_SetBits(s_rs485_port, s_rs485_pin);
    for (i = 0U; i < len; i++) {
        BSP_UART2_SendByte(buf[i]);
    }
    /* Wait strictly for TC (transmission complete) before switching back to RX */
    while ((USART_GetFlagStatus(USART2, USART_FLAG_TC) == RESET) && (timeout > 0U)) {
        timeout--;
    }
    GPIO_ResetBits(s_rs485_port, s_rs485_pin);
}

void BSP_DFPlayer_SendCmd(uint8_t cmd, uint16_t param) {
    uint8_t frame[10];
    uint16_t sum;
    uint16_t checksum;
    uint8_t i;

    frame[0] = 0x7EU;
    frame[1] = 0xFFU;
    frame[2] = 0x06U;
    frame[3] = cmd;
    frame[4] = 0x00U; /* no feedback */
    frame[5] = (uint8_t)(param >> 8);
    frame[6] = (uint8_t)(param & 0xFFU);

    sum = 0U;
    for (i = 1U; i <= 6U; i++) {
        sum += frame[i];
    }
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
    if (vol > 30U) {
        vol = 30U;
    }
    BSP_DFPlayer_SendCmd(0x06U, vol);
}
