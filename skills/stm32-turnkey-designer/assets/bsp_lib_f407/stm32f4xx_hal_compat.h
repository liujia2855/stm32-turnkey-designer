#ifndef __STM32F4XX_HAL_COMPAT_H
#define __STM32F4XX_HAL_COMPAT_H

#include "stm32f407xx_min.h"

/* STM32F4 HAL-compatible GPIO pin masks (accept both GPIO_PIN_x and GPIO_Pin_x) */
#define GPIO_PIN_0    ((uint16_t)0x0001U)
#define GPIO_PIN_1    ((uint16_t)0x0002U)
#define GPIO_PIN_2    ((uint16_t)0x0004U)
#define GPIO_PIN_3    ((uint16_t)0x0008U)
#define GPIO_PIN_4    ((uint16_t)0x0010U)
#define GPIO_PIN_5    ((uint16_t)0x0020U)
#define GPIO_PIN_6    ((uint16_t)0x0040U)
#define GPIO_PIN_7    ((uint16_t)0x0080U)
#define GPIO_PIN_8    ((uint16_t)0x0100U)
#define GPIO_PIN_9    ((uint16_t)0x0200U)
#define GPIO_PIN_10   ((uint16_t)0x0400U)
#define GPIO_PIN_11   ((uint16_t)0x0800U)
#define GPIO_PIN_12   ((uint16_t)0x1000U)
#define GPIO_PIN_13   ((uint16_t)0x2000U)
#define GPIO_PIN_14   ((uint16_t)0x4000U)
#define GPIO_PIN_15   ((uint16_t)0x8000U)

#define GPIO_Pin_0    GPIO_PIN_0
#define GPIO_Pin_1    GPIO_PIN_1
#define GPIO_Pin_2    GPIO_PIN_2
#define GPIO_Pin_3    GPIO_PIN_3
#define GPIO_Pin_4    GPIO_PIN_4
#define GPIO_Pin_5    GPIO_PIN_5
#define GPIO_Pin_6    GPIO_PIN_6
#define GPIO_Pin_7    GPIO_PIN_7
#define GPIO_Pin_8    GPIO_PIN_8
#define GPIO_Pin_9    GPIO_PIN_9
#define GPIO_Pin_10   GPIO_PIN_10
#define GPIO_Pin_11   GPIO_PIN_11
#define GPIO_Pin_12   GPIO_PIN_12
#define GPIO_Pin_13   GPIO_PIN_13
#define GPIO_Pin_14   GPIO_PIN_14
#define GPIO_Pin_15   GPIO_PIN_15

/* HAL-compatible GPIO modes */
#define GPIO_MODE_INPUT     0x00U
#define GPIO_MODE_OUTPUT_PP 0x01U
#define GPIO_MODE_OUTPUT_OD 0x11U
#define GPIO_MODE_AF_PP     0x02U
#define GPIO_MODE_AF_OD     0x12U
#define GPIO_MODE_ANALOG    0x03U

#define GPIO_NOPULL         0x00U
#define GPIO_PULLUP         0x01U
#define GPIO_PULLDOWN       0x02U

#define GPIO_SPEED_FREQ_LOW       0x00U
#define GPIO_SPEED_FREQ_MEDIUM    0x01U
#define GPIO_SPEED_FREQ_HIGH      0x02U
#define GPIO_SPEED_FREQ_VERY_HIGH 0x03U

/* Common STM32F407 AF numbers (DS8626) */
#define GPIO_AF1_TIM1       1U
#define GPIO_AF1_TIM2       1U
#define GPIO_AF2_TIM3       2U
#define GPIO_AF2_TIM4       2U
#define GPIO_AF5_SPI1       5U
#define GPIO_AF7_USART1     7U
#define GPIO_AF7_USART2     7U
#define GPIO_AF7_USART3     7U
#define GPIO_AF9_CAN1       9U

typedef enum {
    GPIO_PIN_RESET = 0U,
    GPIO_PIN_SET   = 1U
} GPIO_PinState;

typedef struct {
    uint32_t Pin;
    uint32_t Mode;
    uint32_t Pull;
    uint32_t Speed;
    uint32_t Alternate;
} GPIO_InitTypeDef;

void F4_EnableGpioClk(GPIO_TypeDef *port);
void HAL_GPIO_Init(GPIO_TypeDef *port, const GPIO_InitTypeDef *init);
void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state);
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint16_t pin);
void HAL_GPIO_TogglePin(GPIO_TypeDef *port, uint16_t pin);

#endif /* __STM32F4XX_HAL_COMPAT_H */
