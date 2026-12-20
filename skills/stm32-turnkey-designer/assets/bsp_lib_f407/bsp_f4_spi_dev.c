#include "bsp_f4_spi_dev.h"
#include "bsp_f4_systick.h"

static GPIO_TypeDef *s_cs_port = GPIOA;
static uint16_t s_cs_pin = GPIO_PIN_4;

static void cs_low(void)  { HAL_GPIO_WritePin(s_cs_port, s_cs_pin, GPIO_PIN_RESET); }
static void cs_high(void) { HAL_GPIO_WritePin(s_cs_port, s_cs_pin, GPIO_PIN_SET); }

void BSP_SPI1_SelectCS(GPIO_TypeDef *cs_port, uint16_t cs_pin) {
    cs_high();
    s_cs_port = cs_port;
    s_cs_pin = cs_pin;
    cs_high();
}

void BSP_SPI1_Init(GPIO_TypeDef *cs_port, uint16_t cs_pin) {
    GPIO_InitTypeDef g;
    s_cs_port = cs_port;
    s_cs_pin = cs_pin;

    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
    g.Pin = GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7; /* SCK, MISO, MOSI */
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF5_SPI1;
    HAL_GPIO_Init(GPIOA, &g);

    HAL_GPIO_WritePin(cs_port, cs_pin, GPIO_PIN_SET);
    g.Pin = cs_pin;
    g.Mode = GPIO_MODE_OUTPUT_PP;
    g.Alternate = 0U;
    HAL_GPIO_Init(cs_port, &g);

    /* Master, Mode 0, SSM=1/SSI=1, BR=/8 (84/8 = 10.5 MHz), SPE=1 */
    SPI1->CR1 = (1UL << 9) | (1UL << 8) | (2UL << 3) | (1UL << 2) | (1UL << 6);
}

uint8_t BSP_SPI1_Transfer(uint8_t tx) {
    uint32_t timeout = 100000U;
    while (((SPI1->SR & (1UL << 1)) == 0U) && (timeout > 0U)) { timeout--; }
    SPI1->DR = tx;
    timeout = 100000U;
    while (((SPI1->SR & (1UL << 0)) == 0U) && (timeout > 0U)) { timeout--; }
    return (uint8_t)(SPI1->DR & 0xFFU);
}

static void w25_we(void) { cs_low(); BSP_SPI1_Transfer(0x06U); cs_high(); }
static void w25_wait(void) {
    uint32_t t0 = BSP_Millis();
    uint8_t st;
    cs_low(); BSP_SPI1_Transfer(0x05U);
    do { st = BSP_SPI1_Transfer(0xFFU); } while (((st & 0x01U) != 0U) && ((BSP_Millis() - t0) < 500U));
    cs_high();
}

uint32_t BSP_W25Q64_ReadJedecID(void) {
    uint32_t id = 0U;
    cs_low(); BSP_SPI1_Transfer(0x9FU);
    id |= ((uint32_t)BSP_SPI1_Transfer(0xFFU)) << 16;
    id |= ((uint32_t)BSP_SPI1_Transfer(0xFFU)) << 8;
    id |= (uint32_t)BSP_SPI1_Transfer(0xFFU);
    cs_high();
    return id;
}

void BSP_W25Q64_EraseSector4K(uint32_t addr) {
    w25_we(); cs_low();
    BSP_SPI1_Transfer(0x20U);
    BSP_SPI1_Transfer((uint8_t)(addr >> 16));
    BSP_SPI1_Transfer((uint8_t)(addr >> 8));
    BSP_SPI1_Transfer((uint8_t)(addr & 0xFFU));
    cs_high(); w25_wait();
}

void BSP_W25Q64_WritePage(uint32_t addr, const uint8_t *buf, uint16_t len) {
    uint16_t i, rem = (uint16_t)(256U - (uint16_t)(addr & 0xFFU));
    if (len > rem) { len = rem; }
    if (len == 0U) { return; }
    w25_we(); cs_low();
    BSP_SPI1_Transfer(0x02U);
    BSP_SPI1_Transfer((uint8_t)(addr >> 16));
    BSP_SPI1_Transfer((uint8_t)(addr >> 8));
    BSP_SPI1_Transfer((uint8_t)(addr & 0xFFU));
    for (i = 0U; i < len; i++) { BSP_SPI1_Transfer(buf[i]); }
    cs_high(); w25_wait();
}

void BSP_W25Q64_ReadData(uint32_t addr, uint8_t *buf, uint16_t len) {
    uint16_t i;
    cs_low(); BSP_SPI1_Transfer(0x03U);
    BSP_SPI1_Transfer((uint8_t)(addr >> 16));
    BSP_SPI1_Transfer((uint8_t)(addr >> 8));
    BSP_SPI1_Transfer((uint8_t)(addr & 0xFFU));
    for (i = 0U; i < len; i++) { buf[i] = BSP_SPI1_Transfer(0xFFU); }
    cs_high();
}

void BSP_RC522_WriteReg(uint8_t addr, uint8_t val) {
    cs_low(); BSP_SPI1_Transfer((uint8_t)((addr << 1) & 0x7EU)); BSP_SPI1_Transfer(val); cs_high();
}

uint8_t BSP_RC522_ReadReg(uint8_t addr) {
    uint8_t v;
    cs_low(); BSP_SPI1_Transfer((uint8_t)(((addr << 1) & 0x7EU) | 0x80U)); v = BSP_SPI1_Transfer(0x00U); cs_high();
    return v;
}

void BSP_RC522_Init(GPIO_TypeDef *rst_port, uint16_t rst_pin) {
    GPIO_InitTypeDef g; uint8_t tx;
    g.Pin = rst_pin; g.Mode = GPIO_MODE_OUTPUT_PP; g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW; g.Alternate = 0U;
    HAL_GPIO_Init(rst_port, &g);
    HAL_GPIO_WritePin(rst_port, rst_pin, GPIO_PIN_RESET); BSP_DelayMs(5U);
    HAL_GPIO_WritePin(rst_port, rst_pin, GPIO_PIN_SET);   BSP_DelayMs(10U);
    BSP_RC522_WriteReg(0x01U, 0x0FU); BSP_DelayMs(5U);
    BSP_RC522_WriteReg(0x2AU, 0x8DU); BSP_RC522_WriteReg(0x2BU, 0x3EU);
    BSP_RC522_WriteReg(0x2DU, 30U);   BSP_RC522_WriteReg(0x2CU, 0U);
    BSP_RC522_WriteReg(0x15U, 0x40U); BSP_RC522_WriteReg(0x11U, 0x3DU);
    tx = BSP_RC522_ReadReg(0x14U);
    if ((tx & 0x03U) != 0x03U) { BSP_RC522_WriteReg(0x14U, (uint8_t)(tx | 0x03U)); }
}

uint8_t BSP_RC522_PollCardPresent(uint8_t *atqa_out) {
    uint8_t irq; uint16_t guard = 2000U;
    BSP_RC522_WriteReg(0x0DU, 0x07U); BSP_RC522_WriteReg(0x01U, 0x00U);
    BSP_RC522_WriteReg(0x04U, 0x7FU); BSP_RC522_WriteReg(0x0AU, 0x80U);
    BSP_RC522_WriteReg(0x09U, 0x26U); BSP_RC522_WriteReg(0x01U, 0x0CU);
    BSP_RC522_WriteReg(0x0DU, 0x87U);
    do { irq = BSP_RC522_ReadReg(0x04U); guard--; }
    while (((irq & 0x30U) == 0U) && ((irq & 0x01U) == 0U) && (guard > 0U));
    BSP_RC522_WriteReg(0x0DU, 0x07U);
    if (((irq & 0x30U) != 0U) && (BSP_RC522_ReadReg(0x0AU) >= 2U)) {
        atqa_out[0] = BSP_RC522_ReadReg(0x09U);
        atqa_out[1] = BSP_RC522_ReadReg(0x09U);
        return 1U;
    }
    return 0U;
}

uint8_t BSP_RC522_ReadUid4(uint8_t uid_out[4]) {
    uint8_t irq, err, bcc, i, raw[5]; uint16_t guard = 2000U;
    BSP_RC522_WriteReg(0x0DU, 0x00U); BSP_RC522_WriteReg(0x01U, 0x00U);
    BSP_RC522_WriteReg(0x04U, 0x7FU); BSP_RC522_WriteReg(0x0AU, 0x80U);
    BSP_RC522_WriteReg(0x09U, 0x93U); BSP_RC522_WriteReg(0x09U, 0x20U);
    BSP_RC522_WriteReg(0x01U, 0x0CU); BSP_RC522_WriteReg(0x0DU, 0x80U);
    do { irq = BSP_RC522_ReadReg(0x04U); guard--; }
    while (((irq & 0x30U) == 0U) && ((irq & 0x01U) == 0U) && (guard > 0U));
    BSP_RC522_WriteReg(0x0DU, 0x00U);
    if ((irq & 0x30U) == 0U) { return 0U; }
    err = BSP_RC522_ReadReg(0x06U);
    if (((err & 0x1BU) != 0U) || (BSP_RC522_ReadReg(0x0AU) < 5U)) { return 0U; }
    for (i = 0U; i < 5U; i++) { raw[i] = BSP_RC522_ReadReg(0x09U); }
    bcc = (uint8_t)(raw[0] ^ raw[1] ^ raw[2] ^ raw[3]);
    if (bcc != raw[4]) { return 0U; }
    for (i = 0U; i < 4U; i++) { uid_out[i] = raw[i]; }
    return 1U;
}
