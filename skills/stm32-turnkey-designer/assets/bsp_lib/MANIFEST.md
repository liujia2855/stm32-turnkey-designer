# `assets/bsp_lib/` 真实驱动资源占用清单（MANIFEST）

> 调用任一驱动前先核对硬资源，避免隐性冲突。全部驱动基于 **STM32F10x StdPeriph**，零占位符、纯 ASCII 注释，经 Keil ARMCC 5.06 编译验证。

| 模块 | 占用硬件资源 | 依赖头文件 | 关键能力与兜底 (v6.0) |
| :--- | :--- | :--- | :--- |
| `stm32f10x_conf.h` | 无 | StdPeriph `inc/*.h` | 统一开启全部标准外设库头文件 |
| `bsp_systick` | `SysTick` + `DWT->CYCCNT` | `stm32f10x.h` | 1ms 时基 + 硬件微秒 `BSP_DelayUs` |
| `bsp_watchdog` | `IWDG` (40kHz LSI) + `RCC->CSR` | `stm32f10x.h` | 硬件复位原因读清 + `PVU/RVU` 有界等待 + 100–6500ms 看门狗 |
| `bsp_fault` | `HardFault/BusFault/UsageFault`、`TIM1–4`、`PC13` | `stm32f10x.h` | 关中断 + **时钟门控防二次 Fault** + 打印 **`HFSR/CFSR/BFAR`** + PC13 SOS |
| `bsp_selftest` | `USART1`（可选 `I2C1`） | `board_pins.h`, `bsp_uart.h`, `bsp_watchdog.h` | 开机 POST 报告、复位原因、I2C 自动扫地址、单键 CLI 急停诊断 |
| `bsp_uart` | `USART1` (`PA9/10`), `USART2` (`PA2/3`), **`USART3` (`PB10/11`)** | `stm32f10x.h` | 3 串口并发环形缓冲、`INT32_MIN` 安全打印、`ORE` 清理、RS-485 `TC`、DFPlayer |
| `bsp_i2c_soft` | 任意 2 根 `Out_OD` GPIO（`GPIOA/B/C/D`，支持 **`SoftI2C_Bus_t` 多实例**） | `bsp_systick.h` | 默认 100kHz + `SetSpeed(400k)` + **Clock Stretching 超时** + 9 时钟恢复 |
| `bsp_oled` | 依赖 `bsp_i2c_soft`（地址 `0x3C`） | `bsp_i2c_soft.h`, `bsp_systick.h` | 128×64 显存、ASCII 字母/数字/常用符号 `% / + ! ? < > ( ) , _ # *` |
| `bsp_dht11` | 任意 1 根 `Out_OD` GPIO（5V 须选 FT 脚） | `bsp_systick.h` | 自动开时钟 + **`__disable_irq()` 临界区保护 40-bit 时序** + 校验和与超时 |
| `bsp_pwm_servo` | 任意 `TIM1–4` 通道 | `stm32f10x.h` | **同定时器多通道无毛刺复用**、`TIM1` 互补死区 + `BKIN` 刹车、舵机缓动 |
| `bsp_ws2812` | **`TIM1_CH1 (PA8)` + `DMA1_Channel2`** | `board_pins.h`, `bsp_systick.h` | `UG` 预装载同步 + **DWT 微秒超时** + 50 槽位 Reset + 呼吸灯效 |
| `bsp_stepper` | 任意 4 根 `Out_PP` + 1 根限位输入 | `stm32f10x.h` | 自动开时钟、空闲断电、**独立 `home_steps` 防正起点归零失控** |
| `bsp_adc_dma` | **`ADC1` + `DMA1_Channel1`**（含 `VREFINT CH17`） | `stm32f10x.h` | `12MHz` + 自校准 + **`CH16/17` 强制 `239.5` 周期** + **真 16 次 DMA 过采样** |
| `bsp_spi_dev` | **`SPI1` (`PA5/6/7`)** + **`BSP_SPI1_SelectCS` 多 CS** | `bsp_systick.h` | 页边界防回绕、`500ms` 忙等待、W25Q64 + **MFRC522 4 字节 UID 防冲突 (`ReadUid4`)** |
| `bsp_can` | **`CAN1` (`PA11/12` 或 `PB8/9` 重映射)** | `stm32f10x.h` | 500kbps bxCAN、**`RX` 浮空输入保 5V 容忍**、返回初始化状态、自动离线恢复 |
| `bsp_io_expand` | 3 根 `Out_PP`（`74HC595`）+ 按键 / 4×4 矩阵 | `stm32f10x.h` | 自动开时钟、短/长按非阻塞消抖、**4×4 矩阵 5μs RC 稳定延时** |
| `bsp_control_proto` | 纯算法（无外设占用） | `stdint.h` | **PID 抗饱和 + 首拍无微分冲击 (`has_prev`)**、Modbus CRC-16、多页菜单 |
| `bsp_sensors` | 按需依赖 `I2C1_SCL_PIN` / `TIM1–4` / `Flash 0x0800FC00` | `board_pins.h`, `bsp_systick.h` | DS3231 / MPU6050 / SHT30(`0x2400`) / HC-SR04(DWT) / **`TIM1–4` CH1+CH2 编码器** / **Flash 结构体+CRC16** |
| `bsp_exti` | `AFIO` + `EXTI0..15` | `stm32f10x.h` | **硬件外部中断回调分发器 (`BSP_EXTI_Attach`)**：急停/限位/编码器零延时响应 |
