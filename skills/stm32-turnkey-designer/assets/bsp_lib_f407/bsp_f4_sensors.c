#include "bsp_f4_sensors.h"
#include "board_pins.h"
#include "bsp_f4_systick.h"
#include "bsp_f4_watchdog.h"

#ifdef I2C1_SCL_PIN
#include "bsp_f4_i2c_soft.h"

static uint8_t bcd2dec(uint8_t b) { return (uint8_t)(((b >> 4) * 10U) + (b & 0x0FU)); }

uint8_t BSP_DS3231_ReadTime(DS3231_Time_t *t) {
    uint8_t buf[3];
    if (!BSP_I2C_ReadRegs(0x68U, 0x00U, buf, 3U)) { return 0U; }
    t->sec  = bcd2dec(buf[0] & 0x7FU);
    t->min  = bcd2dec(buf[1] & 0x7FU);
    t->hour = bcd2dec(buf[2] & 0x3FU);
    return 1U;
}

uint8_t BSP_MPU6050_Init(void) { return BSP_I2C_WriteReg(0x68U, 0x6BU, 0x00U); }

uint8_t BSP_MPU6050_ReadAll(MPU6050_Data_t *d) {
    uint8_t buf[14];
    if (!BSP_I2C_ReadRegs(0x68U, 0x3BU, buf, 14U)) { return 0U; }
    d->ax = (int16_t)(((uint16_t)buf[0] << 8) | buf[1]);
    d->ay = (int16_t)(((uint16_t)buf[2] << 8) | buf[3]);
    d->az = (int16_t)(((uint16_t)buf[4] << 8) | buf[5]);
    d->gx = (int16_t)(((uint16_t)buf[8] << 8) | buf[9]);
    d->gy = (int16_t)(((uint16_t)buf[10] << 8) | buf[11]);
    d->gz = (int16_t)(((uint16_t)buf[12] << 8) | buf[13]);
    return 1U;
}

static uint8_t sht30_crc8(const uint8_t *data, uint8_t len) {
    uint8_t crc = 0xFFU, i, b;
    for (i = 0U; i < len; i++) {
        crc ^= data[i];
        for (b = 0U; b < 8U; b++) {
            crc = (crc & 0x80U) ? (uint8_t)((crc << 1) ^ 0x31U) : (uint8_t)(crc << 1);
        }
    }
    return crc;
}

uint8_t BSP_SHT30_Read(int16_t *temp_x10, uint16_t *rh_x10) {
    uint8_t cmd[2] = {0x24U, 0x00U}, buf[6];
    uint16_t rt, rh;
    if (!BSP_I2C_WriteRaw(0x44U, cmd, 2U)) { return 0U; }
    BSP_DelayMs(15U);
    if (!BSP_I2C_ReadRaw(0x44U, buf, 6U)) { return 0U; }
    if ((sht30_crc8(&buf[0], 2U) != buf[2]) || (sht30_crc8(&buf[3], 2U) != buf[5])) { return 0U; }
    rt = (uint16_t)(((uint16_t)buf[0] << 8) | buf[1]);
    rh = (uint16_t)(((uint16_t)buf[3] << 8) | buf[4]);
    *temp_x10 = (int16_t)(((int32_t)rt * 1750) / 65535 - 450);
    *rh_x10 = (uint16_t)(((uint32_t)rh * 1000U) / 65535U);
    return 1U;
}
#endif /* I2C1_SCL_PIN */

static uint8_t dht_wait(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState lvl, uint32_t timeout_us) {
    uint32_t start = DWT->CYCCNT;
    uint32_t max_t = timeout_us * (SystemCoreClock / 1000000U);
    while (HAL_GPIO_ReadPin(port, pin) != lvl) {
        if ((DWT->CYCCNT - start) >= max_t) { return 0U; }
    }
    return 1U;
}

uint8_t BSP_DHT11_Read(GPIO_TypeDef *port, uint16_t pin, uint8_t *temp_c, uint8_t *rh_pct) {
    GPIO_InitTypeDef g;
    uint8_t data[5] = {0U, 0U, 0U, 0U, 0U};
    uint8_t i, b, ok = 0U;

    g.Pin = pin; g.Mode = GPIO_MODE_OUTPUT_OD; g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW; g.Alternate = 0U;
    HAL_GPIO_WritePin(port, pin, GPIO_PIN_SET);
    HAL_GPIO_Init(port, &g);

    HAL_GPIO_WritePin(port, pin, GPIO_PIN_RESET);
    BSP_DelayMs(20U);

    __disable_irq();
    HAL_GPIO_WritePin(port, pin, GPIO_PIN_SET);
    BSP_DelayUs(30U);
    if (!dht_wait(port, pin, GPIO_PIN_RESET, 100U)) { goto cleanup; }
    if (!dht_wait(port, pin, GPIO_PIN_SET,   120U)) { goto cleanup; }
    if (!dht_wait(port, pin, GPIO_PIN_RESET, 120U)) { goto cleanup; }
    for (i = 0U; i < 5U; i++) {
        for (b = 0U; b < 8U; b++) {
            uint32_t t_hi;
            if (!dht_wait(port, pin, GPIO_PIN_SET, 90U))   { goto cleanup; }
            t_hi = DWT->CYCCNT;
            if (!dht_wait(port, pin, GPIO_PIN_RESET, 110U)){ goto cleanup; }
            data[i] <<= 1;
            if (((DWT->CYCCNT - t_hi) / (SystemCoreClock / 1000000U)) > 45U) { data[i] |= 0x01U; }
        }
    }
    if ((uint8_t)(data[0] + data[1] + data[2] + data[3]) == data[4]) {
        *rh_pct = data[0]; *temp_c = data[2]; ok = 1U;
    }
cleanup:
    __enable_irq();
    return ok;
}

uint16_t BSP_HCSR04_MeasureCm(GPIO_TypeDef *trig_p, uint16_t trig_pin,
                              GPIO_TypeDef *echo_p, uint16_t echo_pin) {
    uint32_t tpu = SystemCoreClock / 1000000U, t0, t_start;
    F4_EnableGpioClk(trig_p);
    F4_EnableGpioClk(echo_p);

    t0 = DWT->CYCCNT;
    while (HAL_GPIO_ReadPin(echo_p, echo_pin) != GPIO_PIN_RESET) {
        if ((DWT->CYCCNT - t0) >= (2000U * tpu)) { return 0U; }
    }
    HAL_GPIO_WritePin(trig_p, trig_pin, GPIO_PIN_SET);
    BSP_DelayUs(12U);
    HAL_GPIO_WritePin(trig_p, trig_pin, GPIO_PIN_RESET);

    t0 = DWT->CYCCNT;
    while (HAL_GPIO_ReadPin(echo_p, echo_pin) == GPIO_PIN_RESET) {
        if ((DWT->CYCCNT - t0) >= (3000U * tpu)) { return 0U; }
    }
    t_start = DWT->CYCCNT;
    while (HAL_GPIO_ReadPin(echo_p, echo_pin) != GPIO_PIN_RESET) {
        if ((DWT->CYCCNT - t_start) >= (25000U * tpu)) { return 0U; }
    }
    return (uint16_t)(((DWT->CYCCNT - t_start) / tpu) / 58U);
}

void BSP_Encoder_Init(TIM_TypeDef *tim) {
    if (tim == TIM1)      { RCC->APB2ENR |= RCC_APB2ENR_TIM1EN; }
    else if (tim == TIM2) { RCC->APB1ENR |= RCC_APB1ENR_TIM2EN; }
    else if (tim == TIM3) { RCC->APB1ENR |= RCC_APB1ENR_TIM3EN; }
    else if (tim == TIM4) { RCC->APB1ENR |= RCC_APB1ENR_TIM4EN; }

    tim->PSC = 0U;
    tim->ARR = 65535U;
    tim->CCMR1 = (1UL << 0) | (1UL << 8) | (6UL << 4) | (6UL << 12); /* TI1/TI2 + filter */
    tim->CCER = 0U;
    tim->SMCR = 3UL; /* SMS=011: Encoder mode 3 (TI1 + TI2, 4x) */
    tim->CNT = 0U;
    tim->CR1 = TIM_CR1_CEN;
}

int16_t BSP_Encoder_ReadDelta(TIM_TypeDef *tim) {
    int16_t delta = (int16_t)tim->CNT;
    tim->CNT = 0U;
    return delta;
}

void BSP_PID_Init(PID_Ctrl_t *p, float kp, float ki, float kd,
                  float int_max, float out_min, float out_max) {
    p->kp = kp; p->ki = ki; p->kd = kd;
    p->integral = 0.0f; p->prev_err = 0.0f;
    p->int_max = int_max; p->out_min = out_min; p->out_max = out_max;
    p->has_prev = 0U;
}

float BSP_PID_Update(PID_Ctrl_t *p, float setpoint, float feedback, float dt_s) {
    float err = setpoint - feedback;
    float deriv = ((p->has_prev != 0U) && (dt_s > 0.0001f)) ? ((err - p->prev_err) / dt_s) : 0.0f;
    float out;
    p->has_prev = 1U;
    p->integral += err * dt_s;
    if (p->integral > p->int_max)  { p->integral = p->int_max; }
    if (p->integral < -p->int_max) { p->integral = -p->int_max; }
    out = p->kp * err + p->ki * p->integral + p->kd * deriv;
    if (out > p->out_max) { out = p->out_max; }
    if (out < p->out_min) { out = p->out_min; }
    p->prev_err = err;
    return out;
}

uint16_t BSP_CRC16_Modbus(const uint8_t *data, uint16_t len) {
    uint16_t crc = 0xFFFFU, i; uint8_t b;
    for (i = 0U; i < len; i++) {
        crc ^= (uint16_t)data[i];
        for (b = 0U; b < 8U; b++) {
            crc = ((crc & 0x0001U) != 0U) ? (uint16_t)((crc >> 1) ^ 0xA001U) : (uint16_t)(crc >> 1);
        }
    }
    return crc;
}

void BSP_Menu_Step(MenuState_t *m, int8_t delta) {
    int16_t nxt;
    if (m->num_pages == 0U) { return; }
    nxt = (int16_t)m->page + delta;
    while (nxt < 0) { nxt += m->num_pages; }
    m->page = (uint8_t)(nxt % m->num_pages);
}

static void flash_wait_bsy(void) {
    uint32_t guard = 2000000UL;
    while (((FLASH->SR & FLASH_SR_BSY) != 0U) && (guard > 0U)) { guard--; }
}

uint8_t BSP_Flash_SaveBlock(const void *data, uint16_t len) {
    const uint8_t *bytes = (const uint8_t *)data;
    uint16_t crc, i;
    uint32_t hdr, addr;

    if ((data == 0) || (len == 0U) || (len > BSP_FLASH_BLOCK_MAX_BYTES)) { return 0U; }
    crc = BSP_CRC16_Modbus(bytes, len);
    hdr = ((uint32_t)crc << 16) | (uint32_t)len;

    BSP_IWDG_Feed();
    __disable_irq();
    if ((FLASH->CR & FLASH_CR_LOCK) != 0U) {
        FLASH->KEYR = FLASH_KEY1;
        FLASH->KEYR = FLASH_KEY2;
    }
    flash_wait_bsy();
    FLASH->SR = 0x1F3UL; /* Clear error flags */
    /* Erase Sector 7 (PSIZE = 10 -> x32 word access @ 2.7-3.6V) */
    FLASH->CR = FLASH_CR_SER | (BSP_F4_FLASH_CFG_SECTOR << 3) | (2UL << 8);
    FLASH->CR |= FLASH_CR_STRT;
    flash_wait_bsy();

    FLASH->CR = FLASH_CR_PG | (2UL << 8);
    *(__IO uint32_t *)BSP_F4_FLASH_CFG_ADDR = BSP_FLASH_BLOCK_MAGIC;
    flash_wait_bsy();
    *(__IO uint32_t *)(BSP_F4_FLASH_CFG_ADDR + 4U) = hdr;
    flash_wait_bsy();

    addr = BSP_F4_FLASH_CFG_ADDR + 8U;
    for (i = 0U; i < len; i = (uint16_t)(i + 4U)) {
        uint32_t word = 0xFFFFFFFFUL;
        uint8_t k;
        for (k = 0U; (k < 4U) && ((uint16_t)(i + k) < len); k++) {
            uint32_t mask = (uint32_t)0xFFU << (k * 8U);
            word = (word & ~mask) | ((uint32_t)bytes[i + k] << (k * 8U));
        }
        *(__IO uint32_t *)addr = word;
        flash_wait_bsy();
        addr += 4U;
    }
    FLASH->CR = FLASH_CR_LOCK;
    __enable_irq();
    BSP_IWDG_Feed();
    return 1U;
}

uint8_t BSP_Flash_LoadBlock(void *data, uint16_t len) {
    uint8_t *out = (uint8_t *)data;
    uint32_t magic = *(__IO uint32_t *)BSP_F4_FLASH_CFG_ADDR;
    uint32_t hdr   = *(__IO uint32_t *)(BSP_F4_FLASH_CFG_ADDR + 4U);
    uint16_t slen = (uint16_t)(hdr & 0xFFFFU), scrc = (uint16_t)(hdr >> 16), i;
    const uint8_t *src = (const uint8_t *)(BSP_F4_FLASH_CFG_ADDR + 8U);

    if ((data == 0) || (magic != BSP_FLASH_BLOCK_MAGIC) || (slen != len) ||
        (len == 0U) || (len > BSP_FLASH_BLOCK_MAX_BYTES)) { return 0U; }
    if (BSP_CRC16_Modbus(src, len) != scrc) { return 0U; }
    for (i = 0U; i < len; i++) { out[i] = src[i]; }
    return 1U;
}
