# STM32 MCU 引脚速查、重映射与硬性红线约束手册

## 一、 STM32F103C8T6（LQFP-48）完整引脚与约束表（DS5319）

| Pin | 引脚 | FT(5V) | 默认/主要复用功能 | 硬约束提醒 |
| :---: | :--- | :---: | :--- | :--- |
| **1** | `VBAT` | — | RTC/BKP 备份供电 | 无电池必须直连 `VDD` |
| **2–4** | `PC13–PC15` | 否 | `TAMPER` / `OSC32_IN` / `OSC32_OUT` | **禁拉电流，≤3mA 灌电流，≤2MHz，同时仅 1 脚输出** |
| **5–6** | `PD0–PD1` | 否 | `OSC_IN` / `OSC_OUT`（8MHz HSE） | 非 FT，优先留给主晶振 |
| **7** | `NRST` | — | 硬件低电平复位 | 内部 ~40kΩ 上拉；外部 100nF 对地，禁大电解电容 |
| **8–9** | `VSSA`/`VDDA` | — | 模拟地 / 模拟电源 | **不用 ADC 也必须供电**（供 POR/PDR/RC/PLL） |
| **10–17** | `PA0–PA7` | **否** | `ADC12_IN0~7`、`TIM2/3`、`USART2`、`SPI1` | **全非 FT**；`PA0` 兼 `WKUP` |
| **18–19** | `PB0–PB1` | **否** | `ADC12_IN8~9`、`TIM3_CH3~4` | **非 FT** |
| **20** | `PB2` | **是** | `BOOT1` | 建议 10kΩ 下拉到地 |
| **21–22** | `PB10–PB11` | **是** | `I2C2_SCL/SDA`、`USART3_TX/RX` | 5V 容忍（用 5V 时须关内部上下拉） |
| **23–24** | `VSS_1`/`VDD_1` | — | 数字地/电源 1 | 就近 100nF 退耦 |
| **25–28** | `PB12–PB15` | **是** | `SPI2`、`TIM1_BKIN / CH1N~3N` | 高级定时器互补与刹车主力脚 |
| **29–31** | `PA8–PA10` | **是** | `PA8=MCO/TIM1_CH1`、`PA9/10=USART1` | USART1 调试打印主力脚 |
| **32–33** | `PA11–PA12` | **是** | `USB_DM/DP`、`CAN_RX/TX` | **F103 上 USB 与 CAN 硬件互斥不可并用** |
| **34** | `PA13` | **是** | **`SWDIO`** (`JTMS`) | **强制保留给 SWD 调试** |
| **35–36** | `VSS_2`/`VDD_2` | — | 数字地/电源 2 | 就近 100nF 退耦 |
| **37** | `PA14` | **是** | **`SWCLK`** (`JTCK`) | **强制保留给 SWD 调试** |
| **38–40** | `PA15/PB3/PB4` | **是** | `JTDI` / `JTDO` / `NJTRST` | 默认 JTAG！作 GPIO 须开 AFIO 关 JTAG 留 SWD |
| **41** | **`PB5`** | **否** | `I2C1_SMBA` / 重映射 `SPI1_MOSI` | **【头号陷阱】PB5 不是 FT！严禁接 5V！** |
| **42–43** | `PB6–PB7` | **是** | `I2C1_SCL/SDA`、`TIM4_CH1~2` | 5V 容忍 |
| **44** | `BOOT0` | — | 启动空间选择（仅输入） | 10kΩ 下拉到地（串口 ISP 时拉高） |
| **45–46** | `PB8–PB9` | **是** | `TIM4_CH3~4` / 重映射 `I2C1`/`CAN` | 5V 容忍 |
| **47–48** | `VSS_3`/`VDD_3` | — | 数字地/电源 3 | 就近 100nF 退耦 |

---

## 二、 常用外设重映射（AFIO Remap）速查表

> 使用任何重映射引脚前，代码必须先使能 `RCC_APB2Periph_AFIO` 时钟！

| 外设 | 默认引脚 | 常用重映射引脚 |
| :--- | :--- | :--- |
| **`USART1`** | `PA9(TX) / PA10(RX)` | 完全重映射：`PB6(TX) / PB7(RX)` |
| **`I2C1`** | `PB6(SCL) / PB7(SDA)` | 完全重映射：`PB8(SCL) / PB9(SDA)` |
| **`CAN1`** | `PA11(RX) / PA12(TX)` | 部分重映射：`PB8(RX) / PB9(TX)`（注意仍不可与 USB 同开！） |
| **`SPI1`** | `PA4(NSS)/PA5(SCK)/PA6(MISO)/PA7(MOSI)` | 完全重映射：`PA15/PB3/PB4/PB5`（需关 JTAG，且 PB5 非 FT） |
| **`TIM2`** | `PA0/PA1/PA2/PA3` | 部分重映射：`PA15/PB3/PB10/PB11`（完全重映射均含 `PA15/PB3/PB10/PB11`） |
| **`TIM3`** | `PA6/PA7/PB0/PB1` | 部分重映射：`PB4/PB5/PB0/PB1` |

---

## 三、 DMA1 7 通道硬连线映射（RM0008，同通道严格互斥）

| 通道 | 可映射请求源（每通道同一时刻只许开 1 个） |
| :---: | :--- |
| **Ch1** | `ADC1`, `TIM2_CH3`, `TIM4_CH1` |
| **Ch2** | `SPI1_RX`, `USART3_TX`, `TIM1_CH1`, `TIM2_UP`, `TIM3_CH3` |
| **Ch3** | `SPI1_TX`, `USART3_RX`, `TIM1_CH2`, `TIM3_CH4`, `TIM3_UP` |
| **Ch4** | `USART1_TX`, `SPI2_RX`, `I2C2_TX`, `TIM1_CH4`/`TRIG`/`COM`, `TIM4_CH2` |
| **Ch5** | `USART1_RX`, `SPI2_TX`, `I2C2_RX`, `TIM1_UP`, `TIM2_CH1`, `TIM4_CH3` |
| **Ch6** | `I2C1_TX`, `USART2_RX`, `TIM1_CH3`, `TIM3_CH1`, `TIM3_TRIG` |
| **Ch7** | `I2C1_RX`, `USART2_TX`, `TIM2_CH2`, `TIM2_CH4`, `TIM4_UP` |

---

## 四、 时钟树与拓展 MCU 差异要点

- **STM32F103**：`SYSCLK ≤ 72MHz`（`FLASH_ACR` 配 `2 WS`）、`APB2 ≤ 72MHz`、`APB1 ≤ 36MHz`（**分频 ≠ 1 时 TIM2/3/4 自动 ×2 = 72MHz**）、`ADCCLK ≤ 14MHz`（72MHz 下 `÷6 = 12MHz`）、`USB = 48MHz`。
- **STM32G0（Cortex-M0+）**：无 JTAG 占用问题、内置高精度 HSI 可省外部晶振、支持灵活 DMAMUX（不再硬连线冲突）。
- **STM32F407（Cortex-M4F）**：最高 168MHz、带硬件 FPU/DSP、DMA 使用 `Stream + Channel` 选择器、GPIO 使用 `MODER/AFR` 寄存器（与 F1 `CRL/CRH` 不同）。
- **STM32H743（Cortex-M7）**：最高 480MHz、**带 L1 D-Cache！DMA 收发缓冲区必须做 Cache Clean/Invalidate 或放入 DTCM / MPU 设为 Non-cacheable**。
