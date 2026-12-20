#include "bsp_f4_io_expand.h"
#include "bsp_f4_systick.h"

void BSP_HC595_Init(HC595_t *dev,
                    GPIO_TypeDef *ds_p, uint16_t ds_pin,
                    GPIO_TypeDef *sh_p, uint16_t sh_pin,
                    GPIO_TypeDef *st_p, uint16_t st_pin) {
    GPIO_InitTypeDef g;
    dev->ds_port = ds_p; dev->ds_pin = ds_pin;
    dev->sh_port = sh_p; dev->sh_pin = sh_pin;
    dev->st_port = st_p; dev->st_pin = st_pin;
    dev->shadow = 0U;

    g.Mode = GPIO_MODE_OUTPUT_PP; g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_MEDIUM; g.Alternate = 0U;
    HAL_GPIO_WritePin(ds_p, ds_pin, GPIO_PIN_RESET); g.Pin = ds_pin; HAL_GPIO_Init(ds_p, &g);
    HAL_GPIO_WritePin(sh_p, sh_pin, GPIO_PIN_RESET); g.Pin = sh_pin; HAL_GPIO_Init(sh_p, &g);
    HAL_GPIO_WritePin(st_p, st_pin, GPIO_PIN_RESET); g.Pin = st_pin; HAL_GPIO_Init(st_p, &g);
    BSP_HC595_WriteByte(dev, 0x00U);
}

void BSP_HC595_WriteByte(HC595_t *dev, uint8_t value) {
    uint8_t i;
    dev->shadow = value;
    HAL_GPIO_WritePin(dev->st_port, dev->st_pin, GPIO_PIN_RESET);
    for (i = 0U; i < 8U; i++) {
        HAL_GPIO_WritePin(dev->sh_port, dev->sh_pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(dev->ds_port, dev->ds_pin, (value & 0x80U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        value <<= 1;
        HAL_GPIO_WritePin(dev->sh_port, dev->sh_pin, GPIO_PIN_SET);
    }
    HAL_GPIO_WritePin(dev->st_port, dev->st_pin, GPIO_PIN_SET);
}

uint8_t BSP_Key_Poll(KeyDebounce_t *k, uint32_t now_ms) {
    uint8_t raw = (uint8_t)HAL_GPIO_ReadPin(k->port, k->pin);
    uint8_t pressed = k->active_low ? (raw == 0U) : (raw != 0U);
    if (pressed != k->stable) {
        if (++k->cnt >= 2U) {
            k->cnt = 0U; k->stable = pressed;
            if (pressed) { k->press_ms = now_ms; k->long_fired = 0U; }
            else if (!k->long_fired) { return 1U; }
        }
    } else {
        k->cnt = 0U;
        if (k->stable && !k->long_fired && ((now_ms - k->press_ms) >= 1000U)) {
            k->long_fired = 1U; return 2U;
        }
    }
    return 0U;
}

uint8_t BSP_Keypad4x4_Scan(GPIO_TypeDef *row_port, const uint16_t row_pins[4],
                           GPIO_TypeDef * const col_ports[4], const uint16_t col_pins[4]) {
    uint8_t r, c, found = 0xFFU;
    for (r = 0U; r < 4U; r++) {
        HAL_GPIO_WritePin(row_port, row_pins[r], GPIO_PIN_RESET);
        BSP_DelayUs(5U);
        for (c = 0U; c < 4U; c++) {
            if (HAL_GPIO_ReadPin(col_ports[c], col_pins[c]) == GPIO_PIN_RESET) {
                found = (uint8_t)(r * 4U + c);
                break;
            }
        }
        HAL_GPIO_WritePin(row_port, row_pins[r], GPIO_PIN_SET);
        BSP_DelayUs(5U);
        if (found != 0xFFU) { break; }
    }
    return found;
}
