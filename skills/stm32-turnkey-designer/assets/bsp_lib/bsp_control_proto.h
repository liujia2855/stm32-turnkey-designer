#ifndef __BSP_CONTROL_PROTO_H
#define __BSP_CONTROL_PROTO_H

#include <stdint.h>

/* Fixed-point / float PID controller with anti-windup integral clamp */
typedef struct {
    float kp, ki, kd;
    float integral;
    float prev_err;
    float int_max;
    float out_min;
    float out_max;
    uint8_t has_prev;
} PID_Ctrl_t;

void BSP_PID_Init(PID_Ctrl_t *p, float kp, float ki, float kd,
                  float int_max, float out_min, float out_max);
float BSP_PID_Update(PID_Ctrl_t *p, float setpoint, float feedback, float dt_s);
void BSP_PID_Reset(PID_Ctrl_t *p);

/* Standard Modbus RTU CRC-16 (poly 0xA001) */
uint16_t BSP_CRC16_Modbus(const uint8_t *data, uint16_t len);

/* OLED multi-page menu cursor helper */
typedef struct {
    uint8_t page;
    uint8_t num_pages;
} MenuState_t;

void BSP_Menu_Step(MenuState_t *m, int8_t delta);

#endif /* __BSP_CONTROL_PROTO_H */
