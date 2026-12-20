#include "bsp_f4_can.h"

uint8_t BSP_CAN1_Init500k(uint8_t remap_pb8_pb9) {
    GPIO_InitTypeDef g;
    uint32_t guard;

    RCC->APB1ENR |= RCC_APB1ENR_CAN1EN;
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_NOPULL; /* Preserves 5V tolerance on FT CAN_RX */
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF9_CAN1;
    if (remap_pb8_pb9 != 0U) {
        g.Pin = GPIO_PIN_8 | GPIO_PIN_9;
        HAL_GPIO_Init(GPIOB, &g);
    } else {
        g.Pin = GPIO_PIN_11 | GPIO_PIN_12;
        HAL_GPIO_Init(GPIOA, &g);
    }

    /* Exit sleep & enter init mode */
    CAN1->MCR &= ~(1UL << 1);
    CAN1->MCR |= (1UL << 0) | (1UL << 6); /* INRQ | ABOM */
    guard = 100000U;
    while (((CAN1->MSR & 1UL) == 0U) && (guard > 0U)) { guard--; }
    if ((CAN1->MSR & 1UL) == 0U) { return 0U; }

    /* 42 MHz / (6 * (1 + 11 + 2)) = 500 kbps, sample point = 12/14 = 85.7% */
    CAN1->BTR = (0UL << 24) | (1UL << 20) | (10UL << 16) | (5UL << 0);

    /* Leave init mode */
    CAN1->MCR &= ~(1UL << 0);
    guard = 100000U;
    while (((CAN1->MSR & 1UL) != 0U) && (guard > 0U)) { guard--; }
    if ((CAN1->MSR & 1UL) != 0U) { return 0U; }

    /* Accept-all 32-bit mask filter bank 0 -> FIFO0 */
    CAN1->FMR |= 1UL;
    CAN1->FA1R &= ~1UL;
    CAN1->FS1R |= 1UL;
    CAN1->FM1R &= ~1UL;
    CAN1->FFA1R &= ~1UL;
    CAN1->sFilterRegister[0].FR1 = 0U;
    CAN1->sFilterRegister[0].FR2 = 0U;
    CAN1->FA1R |= 1UL;
    CAN1->FMR &= ~1UL;
    return 1U;
}

uint8_t BSP_CAN1_SendStd(uint16_t std_id, const uint8_t *data, uint8_t len) {
    uint32_t mb;
    uint8_t i;
    if (len > 8U) { len = 8U; }
    if ((CAN1->TSR & (1UL << 26)) != 0U)      { mb = 0U; }
    else if ((CAN1->TSR & (1UL << 27)) != 0U) { mb = 1U; }
    else if ((CAN1->TSR & (1UL << 28)) != 0U) { mb = 2U; }
    else { return 0U; }

    CAN1->sTxMailBox[mb].TDTR = len;
    CAN1->sTxMailBox[mb].TDLR = 0U;
    CAN1->sTxMailBox[mb].TDHR = 0U;
    for (i = 0U; i < len; i++) {
        if (i < 4U) { CAN1->sTxMailBox[mb].TDLR |= ((uint32_t)data[i] << (i * 8U)); }
        else        { CAN1->sTxMailBox[mb].TDHR |= ((uint32_t)data[i] << ((i - 4U) * 8U)); }
    }
    CAN1->sTxMailBox[mb].TIR = ((uint32_t)(std_id & 0x7FFU) << 21) | 1UL; /* TXRQ */
    return 1U;
}

uint8_t BSP_CAN1_RecvStd(uint16_t *std_id, uint8_t *data, uint8_t *len) {
    uint32_t rir, rdtr, rdlr, rdhr;
    uint8_t i, dlc;
    if ((CAN1->RF0R & 0x03U) == 0U) { return 0U; }
    rir  = CAN1->sFIFOMailBox[0].RIR;
    rdtr = CAN1->sFIFOMailBox[0].RDTR;
    rdlr = CAN1->sFIFOMailBox[0].RDLR;
    rdhr = CAN1->sFIFOMailBox[0].RDHR;
    CAN1->RF0R |= (1UL << 5); /* RFOM0 */

    *std_id = (uint16_t)((rir >> 21) & 0x7FFU);
    dlc = (uint8_t)(rdtr & 0x0FU);
    if (dlc > 8U) { dlc = 8U; }
    *len = dlc;
    for (i = 0U; i < dlc; i++) {
        data[i] = (i < 4U) ? (uint8_t)((rdlr >> (i * 8U)) & 0xFFU)
                           : (uint8_t)((rdhr >> ((i - 4U) * 8U)) & 0xFFU);
    }
    return 1U;
}
