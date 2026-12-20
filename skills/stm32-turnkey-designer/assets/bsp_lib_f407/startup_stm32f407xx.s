; Minimal ARMASM startup file for STM32F407xx (Cortex-M4F + MicroLib)
; Zero external DFP dependency; vector table covers IRQ 0..81 (RM0090).

Stack_Size      EQU     0x00000800
                AREA    STACK, NOINIT, READWRITE, ALIGN=3
Stack_Mem       SPACE   Stack_Size
__initial_sp

Heap_Size       EQU     0x00000200
                AREA    HEAP, NOINIT, READWRITE, ALIGN=3
__heap_base
Heap_Mem        SPACE   Heap_Size
__heap_limit

                PRESERVE8
                THUMB

                AREA    RESET, DATA, READONLY
                EXPORT  __Vectors
                EXPORT  __Vectors_End
                EXPORT  __Vectors_Size

__Vectors       DCD     __initial_sp
                DCD     Reset_Handler
                DCD     NMI_Handler
                DCD     HardFault_Handler
                DCD     MemManage_Handler
                DCD     BusFault_Handler
                DCD     UsageFault_Handler
                DCD     0
                DCD     0
                DCD     0
                DCD     0
                DCD     SVC_Handler
                DCD     DebugMon_Handler
                DCD     0
                DCD     PendSV_Handler
                DCD     SysTick_Handler

                ; External Interrupts (IRQ 0..81)
                DCD     Default_Handler ; 0  WWDG
                DCD     Default_Handler ; 1  PVD
                DCD     Default_Handler ; 2  TAMP_STAMP
                DCD     Default_Handler ; 3  RTC_WKUP
                DCD     Default_Handler ; 4  FLASH
                DCD     Default_Handler ; 5  RCC
                DCD     EXTI0_IRQHandler ; 6
                DCD     EXTI1_IRQHandler ; 7
                DCD     EXTI2_IRQHandler ; 8
                DCD     EXTI3_IRQHandler ; 9
                DCD     EXTI4_IRQHandler ; 10
                DCD     Default_Handler ; 11 DMA1_Stream0
                DCD     Default_Handler ; 12 DMA1_Stream1
                DCD     Default_Handler ; 13 DMA1_Stream2
                DCD     Default_Handler ; 14 DMA1_Stream3
                DCD     Default_Handler ; 15 DMA1_Stream4
                DCD     Default_Handler ; 16 DMA1_Stream5
                DCD     Default_Handler ; 17 DMA1_Stream6
                DCD     Default_Handler ; 18 ADC
                DCD     Default_Handler ; 19 CAN1_TX
                DCD     CAN1_RX0_IRQHandler ; 20
                DCD     Default_Handler ; 21 CAN1_RX1
                DCD     Default_Handler ; 22 CAN1_SCE
                DCD     EXTI9_5_IRQHandler ; 23
                DCD     Default_Handler ; 24 TIM1_BRK_TIM9
                DCD     Default_Handler ; 25 TIM1_UP_TIM10
                DCD     Default_Handler ; 26 TIM1_TRG_COM_TIM11
                DCD     Default_Handler ; 27 TIM1_CC
                DCD     TIM2_IRQHandler ; 28
                DCD     TIM3_IRQHandler ; 29
                DCD     TIM4_IRQHandler ; 30
                DCD     Default_Handler ; 31 I2C1_EV
                DCD     Default_Handler ; 32 I2C1_ER
                DCD     Default_Handler ; 33 I2C2_EV
                DCD     Default_Handler ; 34 I2C2_ER
                DCD     Default_Handler ; 35 SPI1
                DCD     Default_Handler ; 36 SPI2
                DCD     USART1_IRQHandler ; 37
                DCD     USART2_IRQHandler ; 38
                DCD     USART3_IRQHandler ; 39
                DCD     EXTI15_10_IRQHandler ; 40
                DCD     Default_Handler ; 41 RTC_Alarm
                DCD     Default_Handler ; 42 OTG_FS_WKUP
                DCD     Default_Handler ; 43 TIM8_BRK_TIM12
                DCD     Default_Handler ; 44 TIM8_UP_TIM13
                DCD     Default_Handler ; 45 TIM8_TRG_COM_TIM14
                DCD     Default_Handler ; 46 TIM8_CC
                DCD     Default_Handler ; 47 DMA1_Stream7
                DCD     Default_Handler ; 48 FSMC
                DCD     Default_Handler ; 49 SDIO
                DCD     Default_Handler ; 50 TIM5
                DCD     Default_Handler ; 51 SPI3
                DCD     Default_Handler ; 52 UART4
                DCD     Default_Handler ; 53 UART5
                DCD     Default_Handler ; 54 TIM6_DAC
                DCD     Default_Handler ; 55 TIM7
                DCD     Default_Handler ; 56 DMA2_Stream0
                DCD     Default_Handler ; 57 DMA2_Stream1
                DCD     Default_Handler ; 58 DMA2_Stream2
                DCD     Default_Handler ; 59 DMA2_Stream3
                DCD     Default_Handler ; 60 DMA2_Stream4
                DCD     Default_Handler ; 61 ETH
                DCD     Default_Handler ; 62 ETH_WKUP
                DCD     Default_Handler ; 63 CAN2_TX
                DCD     Default_Handler ; 64 CAN2_RX0
                DCD     Default_Handler ; 65 CAN2_RX1
                DCD     Default_Handler ; 66 CAN2_SCE
                DCD     Default_Handler ; 67 OTG_FS
                DCD     Default_Handler ; 68 DMA2_Stream5
                DCD     Default_Handler ; 69 DMA2_Stream6
                DCD     Default_Handler ; 70 DMA2_Stream7
                DCD     Default_Handler ; 71 USART6
                DCD     Default_Handler ; 72 I2C3_EV
                DCD     Default_Handler ; 73 I2C3_ER
                DCD     Default_Handler ; 74 OTG_HS_EP1_OUT
                DCD     Default_Handler ; 75 OTG_HS_EP1_IN
                DCD     Default_Handler ; 76 OTG_HS_WKUP
                DCD     Default_Handler ; 77 OTG_HS
                DCD     Default_Handler ; 78 DCMI
                DCD     Default_Handler ; 79 CRYP
                DCD     Default_Handler ; 80 HASH_RNG
                DCD     Default_Handler ; 81 FPU
__Vectors_End

__Vectors_Size  EQU     __Vectors_End - __Vectors

                AREA    |.text|, CODE, READONLY

Reset_Handler   PROC
                EXPORT  Reset_Handler             [WEAK]
                IMPORT  SystemInit
                IMPORT  __main
                LDR     R0, =SystemInit
                BLX     R0
                LDR     R0, =__main
                BX      R0
                ENDP

NMI_Handler     PROC
                EXPORT  NMI_Handler               [WEAK]
                B       .
                ENDP
HardFault_Handler PROC
                EXPORT  HardFault_Handler         [WEAK]
                B       .
                ENDP
MemManage_Handler PROC
                EXPORT  MemManage_Handler         [WEAK]
                B       .
                ENDP
BusFault_Handler PROC
                EXPORT  BusFault_Handler          [WEAK]
                B       .
                ENDP
UsageFault_Handler PROC
                EXPORT  UsageFault_Handler        [WEAK]
                B       .
                ENDP
SVC_Handler     PROC
                EXPORT  SVC_Handler               [WEAK]
                B       .
                ENDP
DebugMon_Handler PROC
                EXPORT  DebugMon_Handler          [WEAK]
                B       .
                ENDP
PendSV_Handler  PROC
                EXPORT  PendSV_Handler            [WEAK]
                B       .
                ENDP
SysTick_Handler PROC
                EXPORT  SysTick_Handler           [WEAK]
                B       .
                ENDP

Default_Handler PROC
                EXPORT  EXTI0_IRQHandler          [WEAK]
                EXPORT  EXTI1_IRQHandler          [WEAK]
                EXPORT  EXTI2_IRQHandler          [WEAK]
                EXPORT  EXTI3_IRQHandler          [WEAK]
                EXPORT  EXTI4_IRQHandler          [WEAK]
                EXPORT  EXTI9_5_IRQHandler        [WEAK]
                EXPORT  EXTI15_10_IRQHandler      [WEAK]
                EXPORT  CAN1_RX0_IRQHandler       [WEAK]
                EXPORT  TIM2_IRQHandler           [WEAK]
                EXPORT  TIM3_IRQHandler           [WEAK]
                EXPORT  TIM4_IRQHandler           [WEAK]
                EXPORT  USART1_IRQHandler         [WEAK]
                EXPORT  USART2_IRQHandler         [WEAK]
                EXPORT  USART3_IRQHandler         [WEAK]
EXTI0_IRQHandler
EXTI1_IRQHandler
EXTI2_IRQHandler
EXTI3_IRQHandler
EXTI4_IRQHandler
EXTI9_5_IRQHandler
EXTI15_10_IRQHandler
CAN1_RX0_IRQHandler
TIM2_IRQHandler
TIM3_IRQHandler
TIM4_IRQHandler
USART1_IRQHandler
USART2_IRQHandler
USART3_IRQHandler
                B       .
                ENDP

                ALIGN

                IF      :DEF:__MICROLIB
                EXPORT  __initial_sp
                EXPORT  __heap_base
                EXPORT  __heap_limit
                ELSE
                IMPORT  __use_two_region_memory
                EXPORT  __user_initial_stackheap
__user_initial_stackheap
                LDR     R0, =  Heap_Mem
                LDR     R1, =(Stack_Mem + Stack_Size)
                LDR     R2, = (Heap_Mem +  Heap_Size)
                LDR     R3, = Stack_Mem
                BX      LR
                ALIGN
                ENDIF

                END
