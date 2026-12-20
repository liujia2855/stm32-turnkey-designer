#include "bsp_f4_stepper.h"
#include "bsp_f4_systick.h"

static const uint8_t s_seq[8][4] = {
    {1, 0, 0, 0}, {1, 1, 0, 0}, {0, 1, 0, 0}, {0, 1, 1, 0},
    {0, 0, 1, 0}, {0, 0, 1, 1}, {0, 0, 0, 1}, {1, 0, 0, 1},
};

void BSP_Stepper4_CoilOff(Stepper4Wire_t *st) {
    uint8_t i;
    for (i = 0U; i < 4U; i++) { HAL_GPIO_WritePin(st->port[i], st->pin[i], GPIO_PIN_RESET); }
}

void BSP_Stepper4_Init(Stepper4Wire_t *st,
                       GPIO_TypeDef *p0, uint16_t pin0, GPIO_TypeDef *p1, uint16_t pin1,
                       GPIO_TypeDef *p2, uint16_t pin2, GPIO_TypeDef *p3, uint16_t pin3) {
    GPIO_InitTypeDef g; uint8_t i;
    st->port[0] = p0; st->pin[0] = pin0;
    st->port[1] = p1; st->pin[1] = pin1;
    st->port[2] = p2; st->pin[2] = pin2;
    st->port[3] = p3; st->pin[3] = pin3;
    st->step_idx = 0U; st->pos_steps = 0; st->target_steps = 0; st->home_steps = 0;

    g.Mode = GPIO_MODE_OUTPUT_PP; g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW; g.Alternate = 0U;
    for (i = 0U; i < 4U; i++) {
        HAL_GPIO_WritePin(st->port[i], st->pin[i], GPIO_PIN_RESET);
        g.Pin = st->pin[i];
        HAL_GPIO_Init(st->port[i], &g);
    }
}

static void apply_phase(Stepper4Wire_t *st) {
    uint8_t i;
    for (i = 0U; i < 4U; i++) {
        HAL_GPIO_WritePin(st->port[i], st->pin[i], s_seq[st->step_idx][i] ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }
}

uint8_t BSP_Stepper4_TickMove(Stepper4Wire_t *st) {
    if (st->pos_steps == st->target_steps) { BSP_Stepper4_CoilOff(st); return 0U; }
    if (st->target_steps > st->pos_steps) { st->step_idx = (uint8_t)((st->step_idx + 1U) & 0x07U); st->pos_steps++; }
    else { st->step_idx = (uint8_t)((st->step_idx + 7U) & 0x07U); st->pos_steps--; }
    apply_phase(st);
    return 1U;
}

uint8_t BSP_Stepper4_Home(Stepper4Wire_t *st, GPIO_TypeDef *home_port, uint16_t home_pin,
                          uint8_t active_level, int32_t max_steps) {
    if ((uint8_t)HAL_GPIO_ReadPin(home_port, home_pin) == active_level) {
        st->pos_steps = 0; st->target_steps = 0; st->home_steps = 0;
        BSP_Stepper4_CoilOff(st); return 1U;
    }
    if (st->home_steps >= max_steps) {
        st->home_steps = 0; BSP_Stepper4_CoilOff(st); return 2U;
    }
    st->step_idx = (uint8_t)((st->step_idx + 7U) & 0x07U);
    st->pos_steps--; st->home_steps++;
    apply_phase(st);
    return 0U;
}

void BSP_StepDir_Init(StepperStepDir_t *sd,
                      GPIO_TypeDef *step_p, uint16_t step_pin,
                      GPIO_TypeDef *dir_p,  uint16_t dir_pin,
                      GPIO_TypeDef *en_p,   uint16_t en_pin) {
    GPIO_InitTypeDef g;
    sd->step_port = step_p; sd->step_pin = step_pin;
    sd->dir_port = dir_p;   sd->dir_pin = dir_pin;
    sd->en_port = en_p;     sd->en_pin = en_pin;
    sd->pos_steps = 0;

    g.Mode = GPIO_MODE_OUTPUT_PP; g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_HIGH; g.Alternate = 0U;
    HAL_GPIO_WritePin(step_p, step_pin, GPIO_PIN_RESET);
    g.Pin = step_pin; HAL_GPIO_Init(step_p, &g);
    HAL_GPIO_WritePin(dir_p, dir_pin, GPIO_PIN_RESET);
    g.Pin = dir_pin; HAL_GPIO_Init(dir_p, &g);
    /* Safe disabled on boot (EN is active-LOW on A4988/TMC2209) */
    HAL_GPIO_WritePin(en_p, en_pin, GPIO_PIN_SET);
    g.Pin = en_pin; HAL_GPIO_Init(en_p, &g);
}

void BSP_StepDir_Enable(StepperStepDir_t *sd, uint8_t en) {
    HAL_GPIO_WritePin(sd->en_port, sd->en_pin, en ? GPIO_PIN_RESET : GPIO_PIN_SET);
}

void BSP_StepDir_PulseStep(StepperStepDir_t *sd, uint8_t dir) {
    HAL_GPIO_WritePin(sd->dir_port, sd->dir_pin, dir ? GPIO_PIN_SET : GPIO_PIN_RESET);
    BSP_DelayUs(2U);
    HAL_GPIO_WritePin(sd->step_port, sd->step_pin, GPIO_PIN_SET);
    BSP_DelayUs(3U);
    HAL_GPIO_WritePin(sd->step_port, sd->step_pin, GPIO_PIN_RESET);
    sd->pos_steps += dir ? 1 : -1;
}
