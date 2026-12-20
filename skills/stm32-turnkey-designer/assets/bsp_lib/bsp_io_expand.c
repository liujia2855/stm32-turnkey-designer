#include "bsp_io_expand.h"

static void ioexp_enable_gpio_clk(GPIO_TypeDef *port) {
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

void BSP_HC595_Init(HC595_t *dev,
                    GPIO_TypeDef *ds_p, uint16_t ds_pin,
                    GPIO_TypeDef *sh_p, uint16_t sh_pin,
                    GPIO_TypeDef *st_p, uint16_t st_pin) {
    GPIO_InitTypeDef g;
    ioexp_enable_gpio_clk(ds_p);
    ioexp_enable_gpio_clk(sh_p);
    ioexp_enable_gpio_clk(st_p);

    dev->ds_port = ds_p; dev->ds_pin = ds_pin;
    dev->sh_port = sh_p; dev->sh_pin = sh_pin;
    dev->st_port = st_p; dev->st_pin = st_pin;
    dev->shadow = 0U;

    g.GPIO_Mode = GPIO_Mode_Out_PP;
    g.GPIO_Speed = GPIO_Speed_10MHz;

    g.GPIO_Pin = ds_pin; GPIO_ResetBits(ds_p, ds_pin); GPIO_Init(ds_p, &g);
    g.GPIO_Pin = sh_pin; GPIO_ResetBits(sh_p, sh_pin); GPIO_Init(sh_p, &g);
    g.GPIO_Pin = st_pin; GPIO_ResetBits(st_p, st_pin); GPIO_Init(st_p, &g);

    BSP_HC595_WriteByte(dev, 0x00U); /* Safe off */
}

void BSP_HC595_WriteByte(HC595_t *dev, uint8_t value) {
    uint8_t i;
    dev->shadow = value;
    GPIO_ResetBits(dev->st_port, dev->st_pin);
    for (i = 0U; i < 8U; i++) {
        GPIO_ResetBits(dev->sh_port, dev->sh_pin);
        if ((value & 0x80U) != 0U) {
            GPIO_SetBits(dev->ds_port, dev->ds_pin);
        } else {
            GPIO_ResetBits(dev->ds_port, dev->ds_pin);
        }
        value <<= 1;
        GPIO_SetBits(dev->sh_port, dev->sh_pin);
    }
    GPIO_SetBits(dev->st_port, dev->st_pin);
}

uint8_t BSP_Key_Poll(KeyDebounce_t *k, uint32_t now_ms) {
    uint8_t raw = GPIO_ReadInputDataBit(k->port, k->pin);
    uint8_t pressed = k->active_low ? (raw == 0U) : (raw != 0U);
    if (pressed != k->stable) {
        if (++k->cnt >= 2U) {
            k->cnt = 0U;
            k->stable = pressed;
            if (pressed) {
                k->press_ms = now_ms;
                k->long_fired = 0U;
            } else if (!k->long_fired) {
                return 1U; /* Short press on release */
            }
        }
    } else {
        k->cnt = 0U;
        if (k->stable && !k->long_fired && ((now_ms - k->press_ms) >= 1000U)) {
            k->long_fired = 1U;
            return 2U; /* Long press */
        }
    }
    return 0U;
}

uint8_t BSP_Keypad4x4_Scan(GPIO_TypeDef *row_port, const uint16_t row_pins[4],
                           GPIO_TypeDef * const col_ports[4], const uint16_t col_pins[4]) {
    uint8_t r, c;
    volatile uint32_t d;
    uint8_t found = 0xFFU;
    for (r = 0U; r < 4U; r++) {
        GPIO_ResetBits(row_port, row_pins[r]);
        /* ~5 us settling delay to discharge wire/stray RC capacitance */
        for (d = 0U; d < 120U; d++) {}
        for (c = 0U; c < 4U; c++) {
            if (GPIO_ReadInputDataBit(col_ports[c], col_pins[c]) == 0U) {
                found = (uint8_t)(r * 4U + c);
                break;
            }
        }
        GPIO_SetBits(row_port, row_pins[r]);
        for (d = 0U; d < 120U; d++) {}
        if (found != 0xFFU) {
            break;
        }
    }
    return found;
}
