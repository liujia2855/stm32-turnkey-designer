#include "bsp_control_proto.h"

void BSP_PID_Init(PID_Ctrl_t *p, float kp, float ki, float kd,
                  float int_max, float out_min, float out_max) {
    p->kp = kp; p->ki = ki; p->kd = kd;
    p->integral = 0.0f;
    p->prev_err = 0.0f;
    p->int_max = int_max;
    p->out_min = out_min;
    p->out_max = out_max;
    p->has_prev = 0U;
}

void BSP_PID_Reset(PID_Ctrl_t *p) {
    p->integral = 0.0f;
    p->prev_err = 0.0f;
    p->has_prev = 0U;
}

float BSP_PID_Update(PID_Ctrl_t *p, float setpoint, float feedback, float dt_s) {
    float err = setpoint - feedback;
    float deriv = ((p->has_prev != 0U) && (dt_s > 0.0001f)) ? ((err - p->prev_err) / dt_s) : 0.0f;
    float out;

    p->has_prev = 1U;

    p->integral += err * dt_s;
    if (p->integral > p->int_max) { p->integral = p->int_max; }
    if (p->integral < -p->int_max) { p->integral = -p->int_max; }

    out = p->kp * err + p->ki * p->integral + p->kd * deriv;
    if (out > p->out_max) { out = p->out_max; }
    if (out < p->out_min) { out = p->out_min; }

    p->prev_err = err;
    return out;
}

uint16_t BSP_CRC16_Modbus(const uint8_t *data, uint16_t len) {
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

void BSP_Menu_Step(MenuState_t *m, int8_t delta) {
    int16_t nxt;
    if (m->num_pages == 0U) {
        return;
    }
    nxt = (int16_t)m->page + delta;
    while (nxt < 0) { nxt += m->num_pages; }
    m->page = (uint8_t)(nxt % m->num_pages);
}
