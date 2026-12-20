#include "bsp_dht11.h"
#include "bsp_systick.h"

static void dht_set_od(GPIO_TypeDef *port, uint16_t pin) {
    GPIO_InitTypeDef g;
    if (port == GPIOA) {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    } else if (port == GPIOB) {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    } else if (port == GPIOC) {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    } else if (port == GPIOD) {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);
    }
    g.GPIO_Pin = pin;
    g.GPIO_Mode = GPIO_Mode_Out_OD; /* Open-drain keeps FT 5V pins safe (no internal pull) */
    g.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_SetBits(port, pin);
    GPIO_Init(port, &g);
}

static uint8_t dht_wait_level(GPIO_TypeDef *port, uint16_t pin, uint8_t level, uint32_t timeout_us) {
    uint32_t start = DWT->CYCCNT;
    uint32_t max_ticks = timeout_us * (SystemCoreClock / 1000000U);
    while (GPIO_ReadInputDataBit(port, pin) != level) {
        if ((DWT->CYCCNT - start) >= max_ticks) {
            return 0U;
        }
    }
    return 1U;
}

uint8_t BSP_DHT11_Read(GPIO_TypeDef *port, uint16_t pin, uint8_t *temp_c, uint8_t *rh_pct) {
    uint8_t data[5] = {0U, 0U, 0U, 0U, 0U};
    uint8_t i, b;
    uint8_t ok = 0U;

    dht_set_od(port, pin);
    /* Start pulse: pull low >= 18 ms then release */
    GPIO_ResetBits(port, pin);
    BSP_DelayMs(20U);

    /* Protect microsecond response + 40-bit capture from SysTick/UART IRQ jitter */
    __disable_irq();
    GPIO_SetBits(port, pin);
    BSP_DelayUs(30U);

    /* Wait DHT11 response: ~80us low then ~80us high */
    if (!dht_wait_level(port, pin, 0U, 100U)) { goto cleanup; }
    if (!dht_wait_level(port, pin, 1U, 120U)) { goto cleanup; }
    if (!dht_wait_level(port, pin, 0U, 120U)) { goto cleanup; }

    /* Read 40 bits */
    for (i = 0U; i < 5U; i++) {
        for (b = 0U; b < 8U; b++) {
            uint32_t t_hi;
            if (!dht_wait_level(port, pin, 1U, 90U)) { goto cleanup; }
            t_hi = DWT->CYCCNT;
            if (!dht_wait_level(port, pin, 0U, 110U)) { goto cleanup; }
            data[i] <<= 1;
            /* >45 us high pulse indicates logic '1' */
            if (((DWT->CYCCNT - t_hi) / (SystemCoreClock / 1000000U)) > 45U) {
                data[i] |= 0x01U;
            }
        }
    }

    if ((uint8_t)(data[0] + data[1] + data[2] + data[3]) == data[4]) {
        *rh_pct = data[0];
        *temp_c = data[2];
        ok = 1U;
    }

cleanup:
    __enable_irq();
    return ok;
}
