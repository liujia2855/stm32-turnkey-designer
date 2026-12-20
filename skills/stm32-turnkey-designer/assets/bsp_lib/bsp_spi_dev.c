#include "bsp_spi_dev.h"
#include "bsp_systick.h"

static GPIO_TypeDef *s_cs_port = GPIOA;
static uint16_t s_cs_pin = GPIO_Pin_4;

static void cs_low(void)  { GPIO_ResetBits(s_cs_port, s_cs_pin); }
static void cs_high(void) { GPIO_SetBits(s_cs_port, s_cs_pin); }

static void spi_enable_gpio_clk(GPIO_TypeDef *port) {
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

void BSP_SPI1_SelectCS(GPIO_TypeDef *cs_port, uint16_t cs_pin) {
    GPIO_SetBits(s_cs_port, s_cs_pin); /* Release previous slave */
    s_cs_port = cs_port;
    s_cs_pin = cs_pin;
    GPIO_SetBits(s_cs_port, s_cs_pin);
}

void BSP_SPI1_Init(GPIO_TypeDef *cs_port, uint16_t cs_pin) {
    GPIO_InitTypeDef gpio;
    SPI_InitTypeDef spi;

    s_cs_port = cs_port;
    s_cs_pin = cs_pin;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB | RCC_APB2Periph_SPI1, ENABLE);
    spi_enable_gpio_clk(cs_port);

    /* PA5=SCK, PA7=MOSI (AF_PP) */
    gpio.GPIO_Pin = GPIO_Pin_5 | GPIO_Pin_7;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &gpio);

    /* PA6=MISO (IN_FLOATING) */
    gpio.GPIO_Pin = GPIO_Pin_6;
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &gpio);

    /* Software CS pin */
    gpio.GPIO_Pin = cs_pin;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_SetBits(cs_port, cs_pin);
    GPIO_Init(cs_port, &gpio);

    SPI_StructInit(&spi);
    spi.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
    spi.SPI_Mode = SPI_Mode_Master;
    spi.SPI_DataSize = SPI_DataSize_8b;
    spi.SPI_CPOL = SPI_CPOL_Low;   /* Mode 0 */
    spi.SPI_CPHA = SPI_CPHA_1Edge;
    spi.SPI_NSS = SPI_NSS_Soft;    /* Avoid MODF fault */
    spi.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_8; /* 9 MHz */
    spi.SPI_FirstBit = SPI_FirstBit_MSB;
    SPI_Init(SPI1, &spi);
    SPI_Cmd(SPI1, ENABLE);
}

uint8_t BSP_SPI1_Transfer(uint8_t tx) {
    uint32_t timeout = 50000U;
    while ((SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_TXE) == RESET) && (timeout > 0U)) {
        timeout--;
    }
    SPI_I2S_SendData(SPI1, tx);
    timeout = 50000U;
    while ((SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_RXNE) == RESET) && (timeout > 0U)) {
        timeout--;
    }
    return (uint8_t)(SPI_I2S_ReceiveData(SPI1) & 0xFFU);
}

static void w25_write_enable(void) {
    cs_low();
    BSP_SPI1_Transfer(0x06U);
    cs_high();
}

static void w25_wait_busy(void) {
    uint32_t t0 = BSP_Millis();
    uint8_t st;
    cs_low();
    BSP_SPI1_Transfer(0x05U);
    do {
        st = BSP_SPI1_Transfer(0xFFU);
    } while (((st & 0x01U) != 0U) && ((BSP_Millis() - t0) < 500U));
    cs_high();
}

uint32_t BSP_W25Q64_ReadJedecID(void) {
    uint32_t id = 0U;
    cs_low();
    BSP_SPI1_Transfer(0x9FU);
    id |= ((uint32_t)BSP_SPI1_Transfer(0xFFU)) << 16;
    id |= ((uint32_t)BSP_SPI1_Transfer(0xFFU)) << 8;
    id |= (uint32_t)BSP_SPI1_Transfer(0xFFU);
    cs_high();
    return id;
}

void BSP_W25Q64_EraseSector4K(uint32_t addr) {
    w25_write_enable();
    cs_low();
    BSP_SPI1_Transfer(0x20U);
    BSP_SPI1_Transfer((uint8_t)(addr >> 16));
    BSP_SPI1_Transfer((uint8_t)(addr >> 8));
    BSP_SPI1_Transfer((uint8_t)(addr & 0xFFU));
    cs_high();
    w25_wait_busy();
}

void BSP_W25Q64_WritePage(uint32_t addr, const uint8_t *buf, uint16_t len) {
    uint16_t i;
    uint16_t page_rem = (uint16_t)(256U - (uint16_t)(addr & 0xFFU));
    if (len > page_rem) { len = page_rem; }
    if (len == 0U) { return; }
    w25_write_enable();
    cs_low();
    BSP_SPI1_Transfer(0x02U);
    BSP_SPI1_Transfer((uint8_t)(addr >> 16));
    BSP_SPI1_Transfer((uint8_t)(addr >> 8));
    BSP_SPI1_Transfer((uint8_t)(addr & 0xFFU));
    for (i = 0U; i < len; i++) {
        BSP_SPI1_Transfer(buf[i]);
    }
    cs_high();
    w25_wait_busy();
}

void BSP_W25Q64_ReadData(uint32_t addr, uint8_t *buf, uint16_t len) {
    uint16_t i;
    cs_low();
    BSP_SPI1_Transfer(0x03U);
    BSP_SPI1_Transfer((uint8_t)(addr >> 16));
    BSP_SPI1_Transfer((uint8_t)(addr >> 8));
    BSP_SPI1_Transfer((uint8_t)(addr & 0xFFU));
    for (i = 0U; i < len; i++) {
        buf[i] = BSP_SPI1_Transfer(0xFFU);
    }
    cs_high();
}

void BSP_RC522_WriteReg(uint8_t addr, uint8_t val) {
    cs_low();
    BSP_SPI1_Transfer((uint8_t)((addr << 1) & 0x7EU));
    BSP_SPI1_Transfer(val);
    cs_high();
}

uint8_t BSP_RC522_ReadReg(uint8_t addr) {
    uint8_t val;
    cs_low();
    BSP_SPI1_Transfer((uint8_t)(((addr << 1) & 0x7EU) | 0x80U));
    val = BSP_SPI1_Transfer(0x00U);
    cs_high();
    return val;
}

void BSP_RC522_Init(GPIO_TypeDef *rst_port, uint16_t rst_pin) {
    GPIO_InitTypeDef gpio;
    uint8_t tx_ctl;

    spi_enable_gpio_clk(rst_port);
    gpio.GPIO_Pin = rst_pin;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(rst_port, &gpio);

    GPIO_ResetBits(rst_port, rst_pin);
    BSP_DelayMs(5U);
    GPIO_SetBits(rst_port, rst_pin);
    BSP_DelayMs(10U);

    BSP_RC522_WriteReg(0x01U, 0x0FU); /* Soft reset */
    BSP_DelayMs(5U);
    BSP_RC522_WriteReg(0x2AU, 0x8DU); /* TModeReg */
    BSP_RC522_WriteReg(0x2BU, 0x3EU); /* TPrescalerReg */
    BSP_RC522_WriteReg(0x2DU, 30U);   /* TReloadRegL */
    BSP_RC522_WriteReg(0x2CU, 0U);    /* TReloadRegH */
    BSP_RC522_WriteReg(0x15U, 0x40U); /* TxAutoReg: force 100% ASK */
    BSP_RC522_WriteReg(0x11U, 0x3DU); /* ModeReg */

    /* Turn antenna on */
    tx_ctl = BSP_RC522_ReadReg(0x14U);
    if ((tx_ctl & 0x03U) != 0x03U) {
        BSP_RC522_WriteReg(0x14U, (uint8_t)(tx_ctl | 0x03U));
    }
}

uint8_t BSP_RC522_PollCardPresent(uint8_t *atqa_out) {
    uint8_t irq;
    uint16_t guard = 2000U;
    BSP_RC522_WriteReg(0x0DU, 0x07U); /* 7-bit REQA */
    BSP_RC522_WriteReg(0x01U, 0x00U); /* Idle */
    BSP_RC522_WriteReg(0x04U, 0x7FU); /* Clear ComIrqReg */
    BSP_RC522_WriteReg(0x0AU, 0x80U); /* Flush FIFO */
    BSP_RC522_WriteReg(0x09U, 0x26U); /* PICC_REQIDL */
    BSP_RC522_WriteReg(0x01U, 0x0CU); /* Transceive */
    BSP_RC522_WriteReg(0x0DU, 0x87U); /* StartSend */

    do {
        irq = BSP_RC522_ReadReg(0x04U);
        guard--;
    } while (((irq & 0x30U) == 0U) && ((irq & 0x01U) == 0U) && (guard > 0U));

    BSP_RC522_WriteReg(0x0DU, 0x07U);
    if (((irq & 0x30U) != 0U) && (BSP_RC522_ReadReg(0x0AU) >= 2U)) {
        atqa_out[0] = BSP_RC522_ReadReg(0x09U);
        atqa_out[1] = BSP_RC522_ReadReg(0x09U);
        return 1U;
    }
    return 0U;
}

/* ISO14443A Anticollision CL1 (0x93 0x20) -> 4-byte UID with BCC XOR check */
uint8_t BSP_RC522_ReadUid4(uint8_t uid_out[4]) {
    uint8_t irq, err, bcc, i;
    uint8_t raw[5];
    uint16_t guard = 2000U;

    BSP_RC522_WriteReg(0x0DU, 0x00U); /* 8-bit framing */
    BSP_RC522_WriteReg(0x01U, 0x00U); /* Idle */
    BSP_RC522_WriteReg(0x04U, 0x7FU); /* Clear ComIrqReg */
    BSP_RC522_WriteReg(0x0AU, 0x80U); /* Flush FIFO */
    BSP_RC522_WriteReg(0x09U, 0x93U); /* PICC_ANTICOLL */
    BSP_RC522_WriteReg(0x09U, 0x20U); /* NVB = 2 bytes */
    BSP_RC522_WriteReg(0x01U, 0x0CU); /* Transceive */
    BSP_RC522_WriteReg(0x0DU, 0x80U); /* StartSend */

    do {
        irq = BSP_RC522_ReadReg(0x04U);
        guard--;
    } while (((irq & 0x30U) == 0U) && ((irq & 0x01U) == 0U) && (guard > 0U));

    BSP_RC522_WriteReg(0x0DU, 0x00U);
    if ((irq & 0x30U) == 0U) {
        return 0U;
    }
    err = BSP_RC522_ReadReg(0x06U); /* ErrorReg */
    if ((err & 0x1BU) != 0U) {
        return 0U;
    }
    if (BSP_RC522_ReadReg(0x0AU) < 5U) {
        return 0U;
    }
    for (i = 0U; i < 5U; i++) {
        raw[i] = BSP_RC522_ReadReg(0x09U);
    }
    bcc = (uint8_t)(raw[0] ^ raw[1] ^ raw[2] ^ raw[3]);
    if (bcc != raw[4]) {
        return 0U;
    }
    for (i = 0U; i < 4U; i++) {
        uid_out[i] = raw[i];
    }
    return 1U;
}
