#include "bsp_can.h"

uint8_t BSP_CAN1_Init500k(uint8_t remap_pb8_pb9) {
    GPIO_InitTypeDef g;
    CAN_InitTypeDef can;
    CAN_FilterInitTypeDef flt;
    uint8_t ok;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_CAN1, ENABLE);

    if (remap_pb8_pb9 != 0U) {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO | RCC_APB2Periph_GPIOB, ENABLE);
        GPIO_PinRemapConfig(GPIO_Remap1_CAN1, ENABLE);
        g.GPIO_Pin = GPIO_Pin_8;
        /* Floating input preserves 5V tolerance when connected to 5V transceiver RXD */
        g.GPIO_Mode = GPIO_Mode_IN_FLOATING;
        GPIO_Init(GPIOB, &g);
        g.GPIO_Pin = GPIO_Pin_9;
        g.GPIO_Mode = GPIO_Mode_AF_PP;
        g.GPIO_Speed = GPIO_Speed_50MHz;
        GPIO_Init(GPIOB, &g);
    } else {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
        g.GPIO_Pin = GPIO_Pin_11;
        /* Floating input preserves 5V tolerance when connected to 5V transceiver RXD */
        g.GPIO_Mode = GPIO_Mode_IN_FLOATING;
        GPIO_Init(GPIOA, &g);
        g.GPIO_Pin = GPIO_Pin_12;
        g.GPIO_Mode = GPIO_Mode_AF_PP;
        g.GPIO_Speed = GPIO_Speed_50MHz;
        GPIO_Init(GPIOA, &g);
    }

    CAN_DeInit(CAN1);
    CAN_StructInit(&can);
    can.CAN_TTCM = DISABLE;
    can.CAN_ABOM = ENABLE;  /* Auto bus-off recovery for industrial reliability */
    can.CAN_AWUM = DISABLE;
    can.CAN_NART = DISABLE;
    can.CAN_RFLM = DISABLE;
    can.CAN_TXFP = DISABLE;
    can.CAN_Mode = CAN_Mode_Normal;
    /* APB1 = 36 MHz: 36M / (4 * (1 + 12 + 5)) = 500 kbps (sample point 72.2%) */
    can.CAN_SJW = CAN_SJW_1tq;
    can.CAN_BS1 = CAN_BS1_12tq;
    can.CAN_BS2 = CAN_BS2_5tq;
    can.CAN_Prescaler = 4U;
    ok = (CAN_Init(CAN1, &can) == CAN_InitStatus_Success) ? 1U : 0U;

    /* Accept-all filter bank 0 -> FIFO0 */
    flt.CAN_FilterNumber = 0U;
    flt.CAN_FilterMode = CAN_FilterMode_IdMask;
    flt.CAN_FilterScale = CAN_FilterScale_32bit;
    flt.CAN_FilterIdHigh = 0x0000U;
    flt.CAN_FilterIdLow = 0x0000U;
    flt.CAN_FilterMaskIdHigh = 0x0000U;
    flt.CAN_FilterMaskIdLow = 0x0000U;
    flt.CAN_FilterFIFOAssignment = CAN_Filter_FIFO0;
    flt.CAN_FilterActivation = ENABLE;
    CAN_FilterInit(&flt);
    return ok;
}

uint8_t BSP_CAN1_SendStd(uint16_t std_id, const uint8_t *data, uint8_t len) {
    CanTxMsg msg;
    uint8_t i;
    if (len > 8U) { len = 8U; }
    msg.StdId = std_id;
    msg.ExtId = 0U;
    msg.IDE = CAN_Id_Standard;
    msg.RTR = CAN_RTR_Data;
    msg.DLC = len;
    for (i = 0U; i < len; i++) {
        msg.Data[i] = data[i];
    }
    return (CAN_Transmit(CAN1, &msg) != CAN_TxStatus_NoMailBox) ? 1U : 0U;
}

uint8_t BSP_CAN1_RecvStd(uint16_t *std_id, uint8_t *data, uint8_t *len) {
    CanRxMsg msg;
    uint8_t i;
    if (CAN_MessagePending(CAN1, CAN_FIFO0) == 0U) {
        return 0U;
    }
    CAN_Receive(CAN1, CAN_FIFO0, &msg);
    *std_id = (uint16_t)msg.StdId;
    *len = msg.DLC;
    for (i = 0U; i < msg.DLC; i++) {
        data[i] = msg.Data[i];
    }
    return 1U;
}
