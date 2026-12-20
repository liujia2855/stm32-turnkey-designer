# `assets/bsp_lib_f407/` STM32F407（Cortex-M4F + FPv4-SP）驱动资源清单

> 自包含 RM0090 寄存器级 + STM32F4 HAL 兼容层，**无需额外安装 `STM32F4xx_DFP`**，直接用本机 Keil ARMCC 5.06 `--cpu=Cortex-M4.fp.sp` 编译产出 `firmware.hex` / `firmware.bin`（`SYSCLK=168MHz`, `APB1=42MHz`, `APB2=84MHz`, `TIM1=168MHz`, `TIM2–4=84MHz`, 硬件单精度 FPU + I/D-Cache 开启）。

| 模块 | 占用硬件资源 & AF 编号 | 关键能力与兜底 |
| :--- | :--- | :--- |
| `stm32f407xx_min.h` | 无 | RM0090 核心外设寄存器映射 + `core_cm4.h` |
| `stm32f4xx_hal_compat.h` + `f4_hal_core.c` | `GPIOA–E` (`AHB1`) | HAL 兼容 GPIO 接口、`BSRR` 原子操作（F4 无 `BRR`） |
| `system_stm32f4xx.c` | `CPACR` / `PWR` / `FLASH` / `RCC` | 开启 **FPv4-SP FPU**、**多晶振 `HSE_VALUE_MHZ` (8/25MHz)** → 168MHz PLL + 5WS + I/D-Cache（HSE 失败自动回退 HSI 16MHz） |
| `startup_stm32f407xx.s` | 82 路外部 IRQ 向量表 | MicroLib 启动，栈 2KB / 堆 512B |
| `bsp_f4_systick` | `SysTick` + `DWT->CYCCNT` | 1ms 时基 + 微秒延时 + `HAL_GetTick`/`HAL_Delay` |
| `bsp_f4_watchdog` | `IWDG` (LSI ~32kHz) + `RCC->CSR` | 复位原因（含 BOR 欠压）+ `PVU/RVU` 有界等待 |
| `bsp_f4_fault` | `HardFault/BusFault/UsageFault`、`TIM1–4`、`PC13` | RCC 门控关断 PWM + `HFSR/CFSR/BFAR` 串口转储 + `BSP_FAULT_DISABLE_PC13_SOS` 保护 |
| `bsp_f4_uart` | `USART1/2/3` (`AF7`) | 3 串口环形缓冲、`ORE` 清理、`INT32_MIN` 安全打印、RS-485 `TC`、**DFPlayer Mini** |
| `bsp_f4_selftest` | `USART1`（可选 `I2C1`） | 开机 POST（标明 `FPv4-SP ON`）、I2C 扫地址、单键 CLI |
| `bsp_f4_i2c_soft` | 任意 2 根 `Out_OD` GPIO | 多实例 `SoftI2C_Bus_t`、100k/400k、Clock Stretching 超时、9 时钟解锁 |
| `bsp_f4_oled` | 依赖 `bsp_f4_i2c_soft` (`0x3C`) | 128×64 显存 + 完整 ASCII 字母/数字/常用符号 |
| `bsp_f4_pwm_servo` | `TIM1` (168MHz, `AF1`) / `TIM2–4` (84MHz, `AF1/2`) | 无毛刺多通道复用、`TIM1` 互补死区/BKIN、50Hz 舵机缓动 |
| `bsp_f4_adc_dma` | `ADC1` (`21MHz`) + **`DMA2_Stream0 Ch0`** | `CH16/17` 强制 `480` 周期 (`22.9μs`) + `VREFINT(1210mV)` + **真 16 次 DMA 过采样** |
| `bsp_f4_spi_dev` | `SPI1` (`PA5/6/7 AF5`, `10.5MHz`) | 多 CS 片选、W25Q64 页防回绕、MFRC522 4B UID 防冲突 (`ReadUid4`) |
| `bsp_f4_can` | `CAN1` (`PA11/12` 或 `PB8/9 AF9`) | `42MHz` 下 **500kbps (85.7% 采样点)**、FT 浮空、返回初始化状态 |
| `bsp_f4_sensors` | `I2C1` / `TIM1–4` / **Flash Sector 7 (`0x08060000`)** | DS3231 / MPU6050 / SHT30(`0x2400`) / DHT11(临界区) / HC-SR04 / 编码器 / **FPU PID** / Modbus CRC-16 / Flash CRC-16 块读写 |
| `bsp_f4_ws2812` | **`TIM1_CH1 (PA8 AF1)` + `DMA2_Stream1 Ch6`** | `168MHz` (`ARR=209`) 800kHz GRB 编码 + 50 Reset + 呼吸灯效；缺 `WS2812_LED_COUNT` 则 `#error` |
| `bsp_f4_stepper` | 4 线 `28BYJ-48` 或 3 线 `A4988/TMC2209` | 8 拍半步 + 独立 `home_steps` 超时归零 + **Step/Dir 脉冲与上电禁能** |
| `bsp_f4_io_expand` | 3 线 `74HC595` + 按键 / 跨端口 `4×4` 矩阵 | 3 脚扩 8 路输出、短/长按非阻塞消抖、4×4 矩阵 `5μs` 稳定延时 |
| `bsp_f4_exti` | `SYSCFG->EXTICR` + `EXTI0..15` | **硬件外部中断回调分发器 (`BSP_EXTI_Attach`)**：急停/限位零延时响应 |
