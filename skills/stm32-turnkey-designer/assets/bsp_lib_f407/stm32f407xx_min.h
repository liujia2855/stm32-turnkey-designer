#ifndef __STM32F407XX_MIN_H
#define __STM32F407XX_MIN_H

#include <stdint.h>

/* Cortex-M4 Processor and Core Peripherals configuration (RM0090 / DS8626) */
#define __CM4_REV                 0x0001U
#define __MPU_PRESENT             1U
#define __NVIC_PRIO_BITS          4U
#define __Vendor_SysTickConfig    0U
#define __FPU_PRESENT             1U

typedef enum {
    NonMaskableInt_IRQn   = -14,
    MemoryManagement_IRQn = -12,
    BusFault_IRQn         = -11,
    UsageFault_IRQn       = -10,
    SVCall_IRQn           = -5,
    DebugMonitor_IRQn     = -4,
    PendSV_IRQn           = -2,
    SysTick_IRQn          = -1,
    WWDG_IRQn             = 0,
    PVD_IRQn              = 1,
    EXTI0_IRQn            = 6,
    EXTI1_IRQn            = 7,
    EXTI2_IRQn            = 8,
    EXTI3_IRQn            = 9,
    EXTI4_IRQn            = 10,
    CAN1_TX_IRQn          = 19,
    CAN1_RX0_IRQn         = 20,
    CAN1_RX1_IRQn         = 21,
    EXTI9_5_IRQn          = 23,
    TIM1_BRK_TIM9_IRQn    = 24,
    TIM1_UP_TIM10_IRQn    = 25,
    TIM1_TRG_COM_TIM11_IRQn = 26,
    TIM1_CC_IRQn          = 27,
    TIM2_IRQn             = 28,
    TIM3_IRQn             = 29,
    TIM4_IRQn             = 30,
    SPI1_IRQn             = 35,
    USART1_IRQn           = 37,
    USART2_IRQn           = 38,
    USART3_IRQn           = 39,
    EXTI15_10_IRQn        = 40,
    DMA2_Stream0_IRQn     = 56
} IRQn_Type;

#include "core_cm4.h"

#ifdef __cplusplus
extern "C" {
#endif

extern uint32_t SystemCoreClock;

/* ========================================================================== */
/* RM0090 Peripheral Register Definitions                                     */
/* ========================================================================== */
typedef struct {
    __IO uint32_t CR;
    __IO uint32_t PLLCFGR;
    __IO uint32_t CFGR;
    __IO uint32_t CIR;
    __IO uint32_t AHB1RSTR;
    __IO uint32_t AHB2RSTR;
    __IO uint32_t AHB3RSTR;
    uint32_t      RESERVED0;
    __IO uint32_t APB1RSTR;
    __IO uint32_t APB2RSTR;
    uint32_t      RESERVED1[2];
    __IO uint32_t AHB1ENR;
    __IO uint32_t AHB2ENR;
    __IO uint32_t AHB3ENR;
    uint32_t      RESERVED2;
    __IO uint32_t APB1ENR;
    __IO uint32_t APB2ENR;
    uint32_t      RESERVED3[2];
    __IO uint32_t AHB1LPENR;
    __IO uint32_t AHB2LPENR;
    __IO uint32_t AHB3LPENR;
    uint32_t      RESERVED4;
    __IO uint32_t APB1LPENR;
    __IO uint32_t APB2LPENR;
    uint32_t      RESERVED5[2];
    __IO uint32_t BDCR;
    __IO uint32_t CSR;
} RCC_TypeDef;

typedef struct {
    __IO uint32_t ACR;
    __IO uint32_t KEYR;
    __IO uint32_t OPTKEYR;
    __IO uint32_t SR;
    __IO uint32_t CR;
    __IO uint32_t OPTCR;
} FLASH_TypeDef;

typedef struct {
    __IO uint32_t CR;
    __IO uint32_t CSR;
} PWR_TypeDef;

typedef struct {
    __IO uint32_t MODER;
    __IO uint32_t OTYPER;
    __IO uint32_t OSPEEDR;
    __IO uint32_t PUPDR;
    __IO uint32_t IDR;
    __IO uint32_t ODR;
    __IO uint32_t BSRR;
    __IO uint32_t LCKR;
    __IO uint32_t AFR[2];
} GPIO_TypeDef;

typedef struct {
    __IO uint32_t MEMRMP;
    __IO uint32_t PMC;
    __IO uint32_t EXTICR[4];
    uint32_t      RESERVED[2];
    __IO uint32_t CMPCR;
} SYSCFG_TypeDef;

typedef struct {
    __IO uint32_t IMR;
    __IO uint32_t EMR;
    __IO uint32_t RTSR;
    __IO uint32_t FTSR;
    __IO uint32_t SWIER;
    __IO uint32_t PR;
} EXTI_TypeDef;

typedef struct {
    __IO uint32_t SR;
    __IO uint32_t DR;
    __IO uint32_t BRR;
    __IO uint32_t CR1;
    __IO uint32_t CR2;
    __IO uint32_t CR3;
    __IO uint32_t GTPR;
} USART_TypeDef;

typedef struct {
    __IO uint32_t CR1;
    __IO uint32_t CR2;
    __IO uint32_t SMCR;
    __IO uint32_t DIER;
    __IO uint32_t SR;
    __IO uint32_t EGR;
    __IO uint32_t CCMR1;
    __IO uint32_t CCMR2;
    __IO uint32_t CCER;
    __IO uint32_t CNT;
    __IO uint32_t PSC;
    __IO uint32_t ARR;
    __IO uint32_t RCR;
    __IO uint32_t CCR1;
    __IO uint32_t CCR2;
    __IO uint32_t CCR3;
    __IO uint32_t CCR4;
    __IO uint32_t BDTR;
    __IO uint32_t DCR;
    __IO uint32_t DMAR;
} TIM_TypeDef;

typedef struct {
    __IO uint32_t CR1;
    __IO uint32_t CR2;
    __IO uint32_t SR;
    __IO uint32_t DR;
    __IO uint32_t CRCPR;
    __IO uint32_t RXCRCR;
    __IO uint32_t TXCRCR;
    __IO uint32_t I2SCFGR;
    __IO uint32_t I2SPR;
} SPI_TypeDef;

typedef struct {
    __IO uint32_t SR;
    __IO uint32_t CR1;
    __IO uint32_t CR2;
    __IO uint32_t SMPR1;
    __IO uint32_t SMPR2;
    __IO uint32_t JOFR1;
    __IO uint32_t JOFR2;
    __IO uint32_t JOFR3;
    __IO uint32_t JOFR4;
    __IO uint32_t HTR;
    __IO uint32_t LTR;
    __IO uint32_t SQR1;
    __IO uint32_t SQR2;
    __IO uint32_t SQR3;
    __IO uint32_t JSQR;
    __IO uint32_t JDR1;
    __IO uint32_t JDR2;
    __IO uint32_t JDR3;
    __IO uint32_t JDR4;
    __IO uint32_t DR;
} ADC_TypeDef;

typedef struct {
    __IO uint32_t CSR;
    __IO uint32_t CCR;
    __IO uint32_t CDR;
} ADC_Common_TypeDef;

typedef struct {
    __IO uint32_t LISR;
    __IO uint32_t HISR;
    __IO uint32_t LIFCR;
    __IO uint32_t HIFCR;
} DMA_TypeDef;

typedef struct {
    __IO uint32_t CR;
    __IO uint32_t NDTR;
    __IO uint32_t PAR;
    __IO uint32_t M0AR;
    __IO uint32_t M1AR;
    __IO uint32_t FCR;
} DMA_Stream_TypeDef;

typedef struct {
    __IO uint32_t TIR;
    __IO uint32_t TDTR;
    __IO uint32_t TDLR;
    __IO uint32_t TDHR;
} CAN_TxMailBox_TypeDef;

typedef struct {
    __IO uint32_t RIR;
    __IO uint32_t RDTR;
    __IO uint32_t RDLR;
    __IO uint32_t RDHR;
} CAN_FIFOMailBox_TypeDef;

typedef struct {
    __IO uint32_t FR1;
    __IO uint32_t FR2;
} CAN_FilterRegister_TypeDef;

typedef struct {
    __IO uint32_t              MCR;
    __IO uint32_t              MSR;
    __IO uint32_t              TSR;
    __IO uint32_t              RF0R;
    __IO uint32_t              RF1R;
    __IO uint32_t              IER;
    __IO uint32_t              ESR;
    __IO uint32_t              BTR;
    uint32_t                   RESERVED0[88];
    CAN_TxMailBox_TypeDef      sTxMailBox[3];
    CAN_FIFOMailBox_TypeDef    sFIFOMailBox[2];
    uint32_t                   RESERVED1[12];
    __IO uint32_t              FMR;
    __IO uint32_t              FM1R;
    uint32_t                   RESERVED2;
    __IO uint32_t              FS1R;
    uint32_t                   RESERVED3;
    __IO uint32_t              FFA1R;
    uint32_t                   RESERVED4;
    __IO uint32_t              FA1R;
    uint32_t                   RESERVED5[8];
    CAN_FilterRegister_TypeDef sFilterRegister[28];
} CAN_TypeDef;

typedef struct {
    __IO uint32_t KR;
    __IO uint32_t PR;
    __IO uint32_t RLR;
    __IO uint32_t SR;
} IWDG_TypeDef;

/* Base Addresses (RM0090 Memory Map) */
#define TIM2_BASE         0x40000000UL
#define TIM3_BASE         0x40000400UL
#define TIM4_BASE         0x40000800UL
#define IWDG_BASE         0x40003000UL
#define USART2_BASE       0x40004400UL
#define USART3_BASE       0x40004800UL
#define CAN1_BASE         0x40006400UL
#define PWR_BASE          0x40007000UL

#define TIM1_BASE         0x40010000UL
#define USART1_BASE       0x40011000UL
#define ADC1_BASE         0x40012000UL
#define ADC_COMMON_BASE   0x40012300UL
#define SPI1_BASE         0x40013000UL
#define SYSCFG_BASE       0x40013800UL
#define EXTI_BASE         0x40013C00UL

#define GPIOA_BASE        0x40020000UL
#define GPIOB_BASE        0x40020400UL
#define GPIOC_BASE        0x40020800UL
#define GPIOD_BASE        0x40020C00UL
#define GPIOE_BASE        0x40021000UL
#define RCC_BASE          0x40023800UL
#define FLASH_BASE        0x40023C00UL
#define DMA1_BASE         0x40026000UL
#define DMA2_BASE         0x40026400UL
#define DMA2_Stream0_BASE 0x40026410UL
#define DMA2_Stream1_BASE 0x40026428UL

#define TIM2         ((TIM_TypeDef *) TIM2_BASE)
#define TIM3         ((TIM_TypeDef *) TIM3_BASE)
#define TIM4         ((TIM_TypeDef *) TIM4_BASE)
#define IWDG         ((IWDG_TypeDef *) IWDG_BASE)
#define USART2       ((USART_TypeDef *) USART2_BASE)
#define USART3       ((USART_TypeDef *) USART3_BASE)
#define CAN1         ((CAN_TypeDef *) CAN1_BASE)
#define PWR          ((PWR_TypeDef *) PWR_BASE)

#define TIM1         ((TIM_TypeDef *) TIM1_BASE)
#define USART1       ((USART_TypeDef *) USART1_BASE)
#define ADC1         ((ADC_TypeDef *) ADC1_BASE)
#define ADC_COMMON   ((ADC_Common_TypeDef *) ADC_COMMON_BASE)
#define SPI1         ((SPI_TypeDef *) SPI1_BASE)
#define SYSCFG       ((SYSCFG_TypeDef *) SYSCFG_BASE)
#define EXTI         ((EXTI_TypeDef *) EXTI_BASE)

#define GPIOA        ((GPIO_TypeDef *) GPIOA_BASE)
#define GPIOB        ((GPIO_TypeDef *) GPIOB_BASE)
#define GPIOC        ((GPIO_TypeDef *) GPIOC_BASE)
#define GPIOD        ((GPIO_TypeDef *) GPIOD_BASE)
#define GPIOE        ((GPIO_TypeDef *) GPIOE_BASE)
#define RCC          ((RCC_TypeDef *) RCC_BASE)
#define FLASH        ((FLASH_TypeDef *) FLASH_BASE)
#define DMA1         ((DMA_TypeDef *) DMA1_BASE)
#define DMA2         ((DMA_TypeDef *) DMA2_BASE)
#define DMA2_Stream0 ((DMA_Stream_TypeDef *) DMA2_Stream0_BASE)
#define DMA2_Stream1 ((DMA_Stream_TypeDef *) DMA2_Stream1_BASE)

/* RCC Clock Enable Bits */
#define RCC_AHB1ENR_GPIOAEN   (1UL << 0)
#define RCC_AHB1ENR_GPIOBEN   (1UL << 1)
#define RCC_AHB1ENR_GPIOCEN   (1UL << 2)
#define RCC_AHB1ENR_GPIODEN   (1UL << 3)
#define RCC_AHB1ENR_GPIOEEN   (1UL << 4)
#define RCC_AHB1ENR_DMA1EN    (1UL << 21)
#define RCC_AHB1ENR_DMA2EN    (1UL << 22)

#define RCC_APB1ENR_TIM2EN    (1UL << 0)
#define RCC_APB1ENR_TIM3EN    (1UL << 1)
#define RCC_APB1ENR_TIM4EN    (1UL << 2)
#define RCC_APB1ENR_USART2EN  (1UL << 17)
#define RCC_APB1ENR_USART3EN  (1UL << 18)
#define RCC_APB1ENR_CAN1EN    (1UL << 25)
#define RCC_APB1ENR_PWREN     (1UL << 28)

#define RCC_APB2ENR_TIM1EN    (1UL << 0)
#define RCC_APB2ENR_USART1EN  (1UL << 4)
#define RCC_APB2ENR_ADC1EN    (1UL << 8)
#define RCC_APB2ENR_SPI1EN    (1UL << 12)
#define RCC_APB2ENR_SYSCFGEN  (1UL << 14)

/* USART Status Bits */
#define USART_SR_ORE          (1UL << 3)
#define USART_SR_RXNE         (1UL << 5)
#define USART_SR_TC           (1UL << 6)
#define USART_SR_TXE          (1UL << 7)

/* TIM Bits */
#define TIM_CR1_CEN           (1UL << 0)
#define TIM_CR1_ARPE          (1UL << 7)
#define TIM_DIER_CC1DE        (1UL << 9)
#define TIM_BDTR_MOE          (1UL << 15)

/* FLASH Bits */
#define FLASH_KEY1            0x45670123UL
#define FLASH_KEY2            0xCDEF89ABUL
#define FLASH_SR_BSY          (1UL << 16)
#define FLASH_CR_PG           (1UL << 0)
#define FLASH_CR_SER          (1UL << 1)
#define FLASH_CR_STRT         (1UL << 16)
#define FLASH_CR_LOCK         (1UL << 31)

void SystemInit(void);

#ifdef __cplusplus
}
#endif

#endif /* __STM32F407XX_MIN_H */
