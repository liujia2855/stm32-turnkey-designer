#include "stm32f4xx_hal_compat.h"

void F4_EnableGpioClk(GPIO_TypeDef *port) {
    if (port == GPIOA) {
        RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    } else if (port == GPIOB) {
        RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    } else if (port == GPIOC) {
        RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    } else if (port == GPIOD) {
        RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
    } else if (port == GPIOE) {
        RCC->AHB1ENR |= RCC_AHB1ENR_GPIOEEN;
    }
    (void)RCC->AHB1ENR;
}

void HAL_GPIO_Init(GPIO_TypeDef *port, const GPIO_InitTypeDef *init) {
    uint32_t pos;
    uint32_t mode_val = init->Mode & 0x03U;
    uint32_t otype_val = (init->Mode >> 4) & 0x01U;

    F4_EnableGpioClk(port);
    for (pos = 0U; pos < 16U; pos++) {
        if ((init->Pin & (1UL << pos)) == 0U) {
            continue;
        }
        /* MODER: 2 bits per pin */
        port->MODER &= ~(3UL << (pos * 2U));
        port->MODER |= (mode_val << (pos * 2U));

        /* OTYPER: 1 bit per pin */
        port->OTYPER &= ~(1UL << pos);
        port->OTYPER |= (otype_val << pos);

        /* OSPEEDR: 2 bits per pin */
        port->OSPEEDR &= ~(3UL << (pos * 2U));
        port->OSPEEDR |= ((init->Speed & 0x03U) << (pos * 2U));

        /* PUPDR: 2 bits per pin */
        port->PUPDR &= ~(3UL << (pos * 2U));
        port->PUPDR |= ((init->Pull & 0x03U) << (pos * 2U));

        /* AFR[0..1]: 4 bits per pin */
        if (mode_val == 0x02U) {
            uint32_t reg_idx = pos >> 3;
            uint32_t shift = (pos & 0x07U) * 4U;
            port->AFR[reg_idx] &= ~(0x0FUL << shift);
            port->AFR[reg_idx] |= ((init->Alternate & 0x0FUL) << shift);
        }
    }
}

void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state) {
    /* Atomic BSRR: [15:0] set, [31:16] reset (STM32F4 has no BRR register) */
    if (state != GPIO_PIN_RESET) {
        port->BSRR = (uint32_t)pin;
    } else {
        port->BSRR = (uint32_t)pin << 16;
    }
}

GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint16_t pin) {
    return ((port->IDR & pin) != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET;
}

void HAL_GPIO_TogglePin(GPIO_TypeDef *port, uint16_t pin) {
    uint32_t odr = port->ODR;
    port->BSRR = ((odr & pin) << 16) | (~odr & pin);
}
