#include "bsp_sensors.h"
#include "board_pins.h"
#include "bsp_systick.h"

#ifdef I2C1_SCL_PIN
#include "bsp_i2c_soft.h"

static uint8_t bcd2dec(uint8_t b) {
    return (uint8_t)(((b >> 4) * 10U) + (b & 0x0FU));
}

uint8_t BSP_DS3231_ReadTime(DS3231_Time_t *t) {
    uint8_t buf[3];
    if (!BSP_I2C_ReadRegs(0x68U, 0x00U, buf, 3U)) {
        return 0U;
    }
    t->sec  = bcd2dec(buf[0] & 0x7FU);
    t->min  = bcd2dec(buf[1] & 0x7FU);
    t->hour = bcd2dec(buf[2] & 0x3FU);
    return 1U;
}

uint8_t BSP_MPU6050_Init(void) {
    /* Wake up MPU6050 from sleep (PWR_MGMT_1 = 0x6B -> 0x00) */
    return BSP_I2C_WriteReg(0x68U, 0x6BU, 0x00U);
}

uint8_t BSP_MPU6050_ReadAll(MPU6050_Data_t *d) {
    uint8_t buf[14];
    if (!BSP_I2C_ReadRegs(0x68U, 0x3BU, buf, 14U)) {
        return 0U;
    }
    d->ax = (int16_t)(((uint16_t)buf[0] << 8) | buf[1]);
    d->ay = (int16_t)(((uint16_t)buf[2] << 8) | buf[3]);
    d->az = (int16_t)(((uint16_t)buf[4] << 8) | buf[5]);
    d->gx = (int16_t)(((uint16_t)buf[8] << 8) | buf[9]);
    d->gy = (int16_t)(((uint16_t)buf[10] << 8) | buf[11]);
    d->gz = (int16_t)(((uint16_t)buf[12] << 8) | buf[13]);
    return 1U;
}

static uint8_t sht30_crc8(const uint8_t *data, uint8_t len) {
    uint8_t crc = 0xFFU;
    uint8_t i, b;
    for (i = 0U; i < len; i++) {
        crc ^= data[i];
        for (b = 0U; b < 8U; b++) {
            crc = (crc & 0x80U) ? (uint8_t)((crc << 1) ^ 0x31U) : (uint8_t)(crc << 1);
        }
    }
    return crc;
}

uint8_t BSP_SHT30_Read(int16_t *temp_x10, uint16_t *rh_x10) {
    /* 0x2400 = No-Clock-Stretching High-Repeatability, matches delay-then-read */
    uint8_t cmd[2] = {0x24U, 0x00U};
    uint8_t buf[6];
    uint16_t raw_t, raw_h;

    if (!BSP_I2C_WriteRaw(0x44U, cmd, 2U)) {
        return 0U;
    }
    BSP_DelayMs(15U);
    if (!BSP_I2C_ReadRaw(0x44U, buf, 6U)) {
        return 0U;
    }
    if ((sht30_crc8(&buf[0], 2U) != buf[2]) || (sht30_crc8(&buf[3], 2U) != buf[5])) {
        return 0U;
    }
    raw_t = (uint16_t)(((uint16_t)buf[0] << 8) | buf[1]);
    raw_h = (uint16_t)(((uint16_t)buf[3] << 8) | buf[4]);
    *temp_x10 = (int16_t)(((int32_t)raw_t * 1750) / 65535 - 450);
    *rh_x10 = (uint16_t)(((uint32_t)raw_h * 1000U) / 65535U);
    return 1U;
}
#endif /* I2C1_SCL_PIN */

static void sensors_enable_gpio_clk(GPIO_TypeDef *port) {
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

static uint16_t sensors_crc16(const uint8_t *data, uint16_t len) {
    uint16_t crc = 0xFFFFU;
    uint16_t i;
    uint8_t b;
    for (i = 0U; i < len; i++) {
        crc ^= (uint16_t)data[i];
        for (b = 0U; b < 8U; b++) {
            if ((crc & 0x0001U) != 0U) {
                crc = (uint16_t)((crc >> 1) ^ 0xA001U);
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

uint16_t BSP_HCSR04_MeasureCm(GPIO_TypeDef *trig_p, uint16_t trig_pin,
                              GPIO_TypeDef *echo_p, uint16_t echo_pin) {
    uint32_t ticks_per_us = SystemCoreClock / 1000000U;
    uint32_t t0, t_start, t_end, us;

    sensors_enable_gpio_clk(trig_p);
    sensors_enable_gpio_clk(echo_p);

    /* Ensure Echo is not stuck high before triggering */
    t0 = DWT->CYCCNT;
    while (GPIO_ReadInputDataBit(echo_p, echo_pin) != 0U) {
        if ((DWT->CYCCNT - t0) >= (2000U * ticks_per_us)) {
            return 0U;
        }
    }

    GPIO_SetBits(trig_p, trig_pin);
    BSP_DelayUs(12U);
    GPIO_ResetBits(trig_p, trig_pin);

    /* Wait for rising edge (timeout 3000 us) */
    t0 = DWT->CYCCNT;
    while (GPIO_ReadInputDataBit(echo_p, echo_pin) == 0U) {
        if ((DWT->CYCCNT - t0) >= (3000U * ticks_per_us)) {
            return 0U;
        }
    }
    t_start = DWT->CYCCNT;

    /* Wait for falling edge (timeout 25000 us ~4.3 m max range) */
    while (GPIO_ReadInputDataBit(echo_p, echo_pin) != 0U) {
        if ((DWT->CYCCNT - t_start) >= (25000U * ticks_per_us)) {
            return 0U;
        }
    }
    t_end = DWT->CYCCNT;
    us = (t_end - t_start) / ticks_per_us;
    return (uint16_t)(us / 58U);
}

/* Note: STM32 hardware quadrature encoder (TI12) ONLY works on CH1 + CH2! */
void BSP_Encoder_Init(TIM_TypeDef *tim) {
    TIM_TimeBaseInitTypeDef tb;
    TIM_ICInitTypeDef ic;

    if (tim == TIM1) {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);
    } else if (tim == TIM2) {
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    } else if (tim == TIM3) {
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    } else if (tim == TIM4) {
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);
    }

    TIM_TimeBaseStructInit(&tb);
    tb.TIM_Prescaler = 0U;
    tb.TIM_Period = 65535U;
    tb.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(tim, &tb);

    TIM_EncoderInterfaceConfig(tim, TIM_EncoderMode_TI12,
                               TIM_ICPolarity_Rising, TIM_ICPolarity_Rising);
    TIM_ICStructInit(&ic);
    ic.TIM_ICFilter = 6U;
    TIM_ICInit(tim, &ic);

    TIM_SetCounter(tim, 0U);
    TIM_Cmd(tim, ENABLE);
}

int16_t BSP_Encoder_ReadDelta(TIM_TypeDef *tim) {
    int16_t delta = (int16_t)TIM_GetCounter(tim);
    TIM_SetCounter(tim, 0U);
    return delta;
}

uint8_t BSP_Flash_SaveCfg(uint32_t value) {
    FLASH_Status st;
    uint32_t checksum = BSP_FLASH_CFG_MAGIC ^ value;

    IWDG_ReloadCounter();
    __disable_irq();
    FLASH_Unlock();
    FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPRTERR);
    st = FLASH_ErasePage(BSP_FLASH_CFG_ADDR);
    if (st == FLASH_COMPLETE) {
        st = FLASH_ProgramWord(BSP_FLASH_CFG_ADDR, BSP_FLASH_CFG_MAGIC);
    }
    if (st == FLASH_COMPLETE) {
        st = FLASH_ProgramWord(BSP_FLASH_CFG_ADDR + 4U, value);
    }
    if (st == FLASH_COMPLETE) {
        st = FLASH_ProgramWord(BSP_FLASH_CFG_ADDR + 8U, checksum);
    }
    FLASH_Lock();
    __enable_irq();
    IWDG_ReloadCounter();
    return (st == FLASH_COMPLETE) ? 1U : 0U;
}

uint8_t BSP_Flash_LoadCfg(uint32_t *out_value) {
    uint32_t magic = *(__IO uint32_t *)(BSP_FLASH_CFG_ADDR);
    uint32_t val   = *(__IO uint32_t *)(BSP_FLASH_CFG_ADDR + 4U);
    uint32_t csum  = *(__IO uint32_t *)(BSP_FLASH_CFG_ADDR + 8U);
    if ((magic == BSP_FLASH_CFG_MAGIC) && (csum == (magic ^ val))) {
        *out_value = val;
        return 1U;
    }
    return 0U;
}

uint8_t BSP_Flash_SaveBlock(const void *data, uint16_t len) {
    const uint8_t *bytes = (const uint8_t *)data;
    FLASH_Status st;
    uint16_t crc, i;
    uint32_t hdr, addr;

    if ((data == 0) || (len == 0U) || (len > BSP_FLASH_BLOCK_MAX_BYTES)) {
        return 0U;
    }
    crc = sensors_crc16(bytes, len);
    hdr = ((uint32_t)crc << 16) | (uint32_t)len;

    IWDG_ReloadCounter();
    __disable_irq();
    FLASH_Unlock();
    FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPRTERR);
    st = FLASH_ErasePage(BSP_FLASH_CFG_ADDR);
    if (st == FLASH_COMPLETE) {
        st = FLASH_ProgramWord(BSP_FLASH_CFG_ADDR, BSP_FLASH_BLOCK_MAGIC);
    }
    if (st == FLASH_COMPLETE) {
        st = FLASH_ProgramWord(BSP_FLASH_CFG_ADDR + 4U, hdr);
    }
    addr = BSP_FLASH_CFG_ADDR + 8U;
    for (i = 0U; (i < len) && (st == FLASH_COMPLETE); i = (uint16_t)(i + 4U)) {
        uint32_t word = 0xFFFFFFFFU;
        uint8_t k;
        for (k = 0U; (k < 4U) && ((uint16_t)(i + k) < len); k++) {
            uint32_t mask = (uint32_t)0xFFU << (k * 8U);
            word = (word & (~mask)) | ((uint32_t)bytes[i + k] << (k * 8U));
        }
        st = FLASH_ProgramWord(addr, word);
        addr += 4U;
    }
    FLASH_Lock();
    __enable_irq();
    IWDG_ReloadCounter();
    return (st == FLASH_COMPLETE) ? 1U : 0U;
}

uint8_t BSP_Flash_LoadBlock(void *data, uint16_t len) {
    uint8_t *out = (uint8_t *)data;
    uint32_t magic = *(__IO uint32_t *)(BSP_FLASH_CFG_ADDR);
    uint32_t hdr   = *(__IO uint32_t *)(BSP_FLASH_CFG_ADDR + 4U);
    uint16_t stored_len = (uint16_t)(hdr & 0xFFFFU);
    uint16_t stored_crc = (uint16_t)(hdr >> 16);
    const uint8_t *src = (const uint8_t *)(BSP_FLASH_CFG_ADDR + 8U);
    uint16_t i;

    if ((data == 0) || (magic != BSP_FLASH_BLOCK_MAGIC) || (stored_len != len) ||
        (len == 0U) || (len > BSP_FLASH_BLOCK_MAX_BYTES)) {
        return 0U;
    }
    if (sensors_crc16(src, len) != stored_crc) {
        return 0U;
    }
    for (i = 0U; i < len; i++) {
        out[i] = src[i];
    }
    return 1U;
}
