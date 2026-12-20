#include "bsp_stepper.h"

/* 8-step half-stepping sequence for 28BYJ-48 + ULN2003 */
static const uint8_t s_seq[8][4] = {
    {1, 0, 0, 0}, {1, 1, 0, 0}, {0, 1, 0, 0}, {0, 1, 1, 0},
    {0, 0, 1, 0}, {0, 0, 1, 1}, {0, 0, 0, 1}, {1, 0, 0, 1},
};

void BSP_Stepper4_CoilOff(Stepper4Wire_t *st) {
    uint8_t i;
    for (i = 0U; i < 4U; i++) {
        GPIO_ResetBits(st->port[i], st->pin[i]);
    }
}

static void stepper_enable_gpio_clk(GPIO_TypeDef *port) {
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

void BSP_Stepper4_Init(Stepper4Wire_t *st,
                       GPIO_TypeDef *p0, uint16_t pin0,
                       GPIO_TypeDef *p1, uint16_t pin1,
                       GPIO_TypeDef *p2, uint16_t pin2,
                       GPIO_TypeDef *p3, uint16_t pin3) {
    GPIO_InitTypeDef gpio;
    uint8_t i;

    st->port[0] = p0; st->pin[0] = pin0;
    st->port[1] = p1; st->pin[1] = pin1;
    st->port[2] = p2; st->pin[2] = pin2;
    st->port[3] = p3; st->pin[3] = pin3;
    st->step_idx = 0U;
    st->pos_steps = 0;
    st->target_steps = 0;
    st->home_steps = 0;

    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    for (i = 0U; i < 4U; i++) {
        stepper_enable_gpio_clk(st->port[i]);
        gpio.GPIO_Pin = st->pin[i];
        GPIO_ResetBits(st->port[i], st->pin[i]);
        GPIO_Init(st->port[i], &gpio);
    }
}

static void apply_phase(Stepper4Wire_t *st) {
    uint8_t i;
    for (i = 0U; i < 4U; i++) {
        if (s_seq[st->step_idx][i] != 0U) {
            GPIO_SetBits(st->port[i], st->pin[i]);
        } else {
            GPIO_ResetBits(st->port[i], st->pin[i]);
        }
    }
}

uint8_t BSP_Stepper4_TickMove(Stepper4Wire_t *st) {
    if (st->pos_steps == st->target_steps) {
        BSP_Stepper4_CoilOff(st); /* Cut power when idle to prevent overheating */
        return 0U;
    }
    if (st->target_steps > st->pos_steps) {
        st->step_idx = (uint8_t)((st->step_idx + 1U) & 0x07U);
        st->pos_steps++;
    } else {
        st->step_idx = (uint8_t)((st->step_idx + 7U) & 0x07U);
        st->pos_steps--;
    }
    apply_phase(st);
    return 1U;
}

uint8_t BSP_Stepper4_Home(Stepper4Wire_t *st, GPIO_TypeDef *home_port, uint16_t home_pin,
                          uint8_t active_level, int32_t max_steps) {
    if (GPIO_ReadInputDataBit(home_port, home_pin) == active_level) {
        st->pos_steps = 0;
        st->target_steps = 0;
        st->home_steps = 0;
        BSP_Stepper4_CoilOff(st);
        return 1U; /* Homed */
    }
    if (st->home_steps >= max_steps) {
        st->home_steps = 0;
        BSP_Stepper4_CoilOff(st);
        return 2U; /* Timeout fault - prevent gear collision */
    }
    st->step_idx = (uint8_t)((st->step_idx + 7U) & 0x07U);
    st->pos_steps--;
    st->home_steps++;
    apply_phase(st);
    return 0U; /* Still homing */
}
