#include "bsp_i2c_soft.h"
#include "bsp_systick.h"

static GPIO_TypeDef *s_scl_port = GPIOB;
static uint16_t s_scl_pin = GPIO_Pin_6;
static GPIO_TypeDef *s_sda_port = GPIOB;
static uint16_t s_sda_pin = GPIO_Pin_7;
static uint8_t s_delay_us = 5U; /* Default 100 kHz Standard Mode (t_LOW >= 4.7 us) */

static void enable_gpio_clk(GPIO_TypeDef *port) {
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

/* Release SCL high and wait with bounded timeout for slave clock stretching */
static void scl_high(void) {
    uint32_t start = DWT->CYCCNT;
    uint32_t max_ticks = 2000U * (SystemCoreClock / 1000000U);
    GPIO_SetBits(s_scl_port, s_scl_pin);
    while (GPIO_ReadInputDataBit(s_scl_port, s_scl_pin) == 0U) {
        if ((DWT->CYCCNT - start) >= max_ticks) {
            break;
        }
    }
}
static void scl_low(void)  { GPIO_ResetBits(s_scl_port, s_scl_pin); }
static void sda_high(void) { GPIO_SetBits(s_sda_port, s_sda_pin); }
static void sda_low(void)  { GPIO_ResetBits(s_sda_port, s_sda_pin); }
static uint8_t sda_read(void) { return GPIO_ReadInputDataBit(s_sda_port, s_sda_pin); }

static void i2c_delay(void) {
    BSP_DelayUs((uint32_t)((s_delay_us > 0U) ? s_delay_us : 5U));
}

void BSP_I2C_BusRecover(void) {
    uint8_t i;
    sda_high();
    scl_high();
    i2c_delay();
    /* Clock out 9 pulses to release any slave holding SDA low */
    for (i = 0U; i < 9U; i++) {
        if (sda_read() != 0U) {
            break;
        }
        scl_low();
        i2c_delay();
        scl_high();
        i2c_delay();
    }
    BSP_I2C_Stop();
}

void BSP_I2C_Soft_Init(GPIO_TypeDef *scl_port, uint16_t scl_pin, GPIO_TypeDef *sda_port, uint16_t sda_pin) {
    GPIO_InitTypeDef gpio;
    s_scl_port = scl_port;
    s_scl_pin = scl_pin;
    s_sda_port = sda_port;
    s_sda_pin = sda_pin;

    enable_gpio_clk(scl_port);
    enable_gpio_clk(sda_port);

    gpio.GPIO_Mode = GPIO_Mode_Out_OD;
    gpio.GPIO_Speed = GPIO_Speed_10MHz;

    gpio.GPIO_Pin = scl_pin;
    GPIO_SetBits(scl_port, scl_pin);
    GPIO_Init(scl_port, &gpio);

    gpio.GPIO_Pin = sda_pin;
    GPIO_SetBits(sda_port, sda_pin);
    GPIO_Init(sda_port, &gpio);

    BSP_I2C_BusRecover();
}

void BSP_I2C_Start(void) {
    sda_high();
    scl_high();
    i2c_delay();
    sda_low();
    i2c_delay();
    scl_low();
    i2c_delay();
}

void BSP_I2C_Stop(void) {
    scl_low();
    sda_low();
    i2c_delay();
    scl_high();
    i2c_delay();
    sda_high();
    i2c_delay();
}

uint8_t BSP_I2C_WriteByte(uint8_t data) {
    uint8_t i;
    uint8_t nack;
    for (i = 0U; i < 8U; i++) {
        if ((data & 0x80U) != 0U) {
            sda_high();
        } else {
            sda_low();
        }
        data <<= 1;
        i2c_delay();
        scl_high();
        i2c_delay();
        scl_low();
    }
    /* ACK clock */
    sda_high();
    i2c_delay();
    scl_high();
    i2c_delay();
    nack = sda_read();
    scl_low();
    return (nack == 0U) ? 1U : 0U;
}

uint8_t BSP_I2C_ReadByte(uint8_t ack) {
    uint8_t i;
    uint8_t val = 0U;
    sda_high();
    for (i = 0U; i < 8U; i++) {
        val <<= 1;
        i2c_delay();
        scl_high();
        i2c_delay();
        if (sda_read() != 0U) {
            val |= 0x01U;
        }
        scl_low();
    }
    if (ack != 0U) {
        sda_low();
    } else {
        sda_high();
    }
    i2c_delay();
    scl_high();
    i2c_delay();
    scl_low();
    sda_high();
    return val;
}

uint8_t BSP_I2C_WriteReg(uint8_t addr7, uint8_t reg, uint8_t data) {
    uint8_t ok;
    BSP_I2C_Start();
    ok = BSP_I2C_WriteByte((uint8_t)(addr7 << 1));
    if (ok) { ok = BSP_I2C_WriteByte(reg); }
    if (ok) { ok = BSP_I2C_WriteByte(data); }
    BSP_I2C_Stop();
    return ok;
}

uint8_t BSP_I2C_ReadRegs(uint8_t addr7, uint8_t reg, uint8_t *buf, uint16_t len) {
    uint16_t i;
    uint8_t ok;
    BSP_I2C_Start();
    ok = BSP_I2C_WriteByte((uint8_t)(addr7 << 1));
    if (ok) { ok = BSP_I2C_WriteByte(reg); }
    if (!ok) {
        BSP_I2C_Stop();
        return 0U;
    }
    BSP_I2C_Start();
    ok = BSP_I2C_WriteByte((uint8_t)((addr7 << 1) | 0x01U));
    if (!ok) {
        BSP_I2C_Stop();
        return 0U;
    }
    for (i = 0U; i < len; i++) {
        buf[i] = BSP_I2C_ReadByte((i + 1U < len) ? 1U : 0U);
    }
    BSP_I2C_Stop();
    return 1U;
}

uint8_t BSP_I2C_WriteRaw(uint8_t addr7, const uint8_t *buf, uint16_t len) {
    uint16_t i;
    uint8_t ok;
    BSP_I2C_Start();
    ok = BSP_I2C_WriteByte((uint8_t)(addr7 << 1));
    for (i = 0U; ok && (i < len); i++) {
        ok = BSP_I2C_WriteByte(buf[i]);
    }
    BSP_I2C_Stop();
    return ok;
}

uint8_t BSP_I2C_ReadRaw(uint8_t addr7, uint8_t *buf, uint16_t len) {
    uint16_t i;
    uint8_t ok;
    BSP_I2C_Start();
    ok = BSP_I2C_WriteByte((uint8_t)((addr7 << 1) | 0x01U));
    if (!ok) {
        BSP_I2C_Stop();
        return 0U;
    }
    for (i = 0U; i < len; i++) {
        buf[i] = BSP_I2C_ReadByte((i + 1U < len) ? 1U : 0U);
    }
    BSP_I2C_Stop();
    return 1U;
}

uint8_t BSP_I2C_Probe(uint8_t addr7) {
    uint8_t ack;
    BSP_I2C_Start();
    ack = BSP_I2C_WriteByte((uint8_t)(addr7 << 1));
    BSP_I2C_Stop();
    return ack;
}

static void bus_swap_in(const SoftI2C_Bus_t *bus, SoftI2C_Bus_t *saved) {
    saved->scl_port = s_scl_port; saved->scl_pin = s_scl_pin;
    saved->sda_port = s_sda_port; saved->sda_pin = s_sda_pin;
    saved->delay_us = s_delay_us;
    s_scl_port = bus->scl_port; s_scl_pin = bus->scl_pin;
    s_sda_port = bus->sda_port; s_sda_pin = bus->sda_pin;
    s_delay_us = (bus->delay_us > 0U) ? bus->delay_us : 5U;
}

static void bus_restore(const SoftI2C_Bus_t *saved) {
    s_scl_port = saved->scl_port; s_scl_pin = saved->scl_pin;
    s_sda_port = saved->sda_port; s_sda_pin = saved->sda_pin;
    s_delay_us = saved->delay_us;
}

void BSP_I2C_Bus_Init(SoftI2C_Bus_t *bus, GPIO_TypeDef *scl_port, uint16_t scl_pin,
                      GPIO_TypeDef *sda_port, uint16_t sda_pin) {
    SoftI2C_Bus_t saved;
    bus->scl_port = scl_port; bus->scl_pin = scl_pin;
    bus->sda_port = sda_port; bus->sda_pin = sda_pin;
    bus->delay_us = 5U;
    bus_swap_in(bus, &saved);
    BSP_I2C_Soft_Init(scl_port, scl_pin, sda_port, sda_pin);
    bus_restore(&saved);
}

void BSP_I2C_Bus_SetSpeed(SoftI2C_Bus_t *bus, uint8_t fast_400k) {
    if (bus != 0) {
        bus->delay_us = (fast_400k != 0U) ? 2U : 5U;
    } else {
        s_delay_us = (fast_400k != 0U) ? 2U : 5U;
    }
}

uint8_t BSP_I2C_Bus_Probe(SoftI2C_Bus_t *bus, uint8_t addr7) {
    SoftI2C_Bus_t saved;
    uint8_t r;
    bus_swap_in(bus, &saved);
    r = BSP_I2C_Probe(addr7);
    bus_restore(&saved);
    return r;
}

uint8_t BSP_I2C_Bus_WriteReg(SoftI2C_Bus_t *bus, uint8_t addr7, uint8_t reg, uint8_t data) {
    SoftI2C_Bus_t saved;
    uint8_t r;
    bus_swap_in(bus, &saved);
    r = BSP_I2C_WriteReg(addr7, reg, data);
    bus_restore(&saved);
    return r;
}

uint8_t BSP_I2C_Bus_ReadRegs(SoftI2C_Bus_t *bus, uint8_t addr7, uint8_t reg, uint8_t *buf, uint16_t len) {
    SoftI2C_Bus_t saved;
    uint8_t r;
    bus_swap_in(bus, &saved);
    r = BSP_I2C_ReadRegs(addr7, reg, buf, len);
    bus_restore(&saved);
    return r;
}
