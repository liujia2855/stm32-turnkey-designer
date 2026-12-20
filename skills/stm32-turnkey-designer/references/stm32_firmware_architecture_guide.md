# STM32 交钥匙固件分层架构与编码铁律（v7.0）

为了确保用户烧录即可跑、后续易于扩展维护，所有交钥匙工程必须遵守以下 **4 层解耦目录结构** 与 **单一真源（SSOT）原则**。

---

## 一、 统一标准工程目录结构（由 `stm32_scaffold.py` 确定性生成）

```text
<ProjectName>/
├── design.json                     # 【唯一硬件真源】经 stm32_design_check.py 严格 Schema + 电气校验
├── WIRING_AND_FLASH_GUIDE.md       # 自动生成的零歧义接线手册 + 供电轨 + 需求矩阵 + BOM + 烧录验收 SOP
├── project.uvprojx                 # Keil MDK 5 工程（可直接双击打开按 F8 调试/烧录）
├── build_and_verify.bat            # Windows 一键复核与重编译脚本
├── platformio.ini                  # PlatformIO SPL 跨工具链配置（framework = spl）
├── build/                          # 真编译产物（本机有 Keil ARMCC 时生成）
│   ├── firmware.axf
│   ├── firmware.hex                # ST-Link / CubeProgrammer 烧录产物
│   └── firmware.bin
└── src/
    ├── Core/
    │   ├── board_pins.h            # 100% 由 design.json 生成（带宏名清洗与去重、PC13 输入保护）
    │   ├── stm32f10x_conf.h        # StdPeriph 头文件开关
    │   └── main.c                  # SysTick + Fault安全回调 + App_Init + POST + IWDG 2s + CLI
    ├── BSP/                        # 安全五件套（systick/uart/watchdog/fault/selftest）+ 所选外设真实驱动
    └── App/
        ├── app_main.h              # 固定契约：App_Init / App_SafeOff / App_Task
        └── app_main.c              # 完整业务状态机（零占位、非阻塞）
```

---

## 二、 主流工具链交付策略

| 工具链 / 目标 MCU | 交付内容要求 |
| :--- | :--- |
| **Keil MDK5 + StdPeriph（STM32F103C8/CB 原生首选）** | 自动生成 `project.uvprojx`（`STM32F10X_MD, USE_STDPERIPH_DRIVER`、MicroLib、ST-Link），并由 `stm32_keil_build.py` 直接产出 `build/firmware.hex` 与 `firmware.bin` |
| **PlatformIO（SPL 跨平台备选）** | `stm32_scaffold.py` 自动产出 `framework = spl` 与 `-DSTM32F10X_MD -DUSE_STDPERIPH_DRIVER` 的 `platformio.ini` |
| **STM32CubeIDE / HAL（非 F103C8 或用户明确要求 HAL 时）** | 严格遵循降级手册，**拒绝将 F10x StdPeriph 代码硬套到 F407/G0/H7**；输出对应芯片的 CubeMX 引脚/时钟/DMA/NVIC 配置表与 HAL 分层源码 |

---

## 三、 固件编写 8 大可靠性铁律（禁止输出玩具代码）

1. **禁止占位符**：每个 `.c` 函数必须有完整可执行逻辑，严禁出现 `// TODO`、`/* 自行补充 */`、`...` 或 `(void)oc;` 空壳。
2. **严格初始化顺序**：`开启 RCC 时钟 → 配 AFIO（如需重映射/关JTAG）→ 配 GPIO（执行机构先置安全电平）→ 配外设寄存器 → 配 DMA/NVIC → 使能外设`。
3. **执行机构上电安全态**：PWM 通道上电初始化 `TIM_Pulse = 0`，继电器/MOS/蜂鸣器在 `GPIO_Init` **之前** 先写入安全无效电平，且 `App_SafeOff()` 必须提供紧急全关断实现。
4. **原子操作 GPIO**：翻转或置/清单个引脚优先使用 `GPIO_SetBits` / `GPIO_ResetBits`（底层写 `BSRR`/`BRR`），避免中断并发下“读-改-写 `ODR`”冲突。
5. **非阻塞架构**：`main.c` 的 `while(1)` 与 `app_main.c` 的 `App_Task()` 均严禁出现 `>=500ms` 的长阻塞延时（`audit` 会自动拦截 `HAL_Delay` / `BSP_DelayMs` / `delay_ms`）；全部采用 `if ((now_ms - last_ms) >= period)` 模式（免疫 32 位溢出）。
6. **串口健壮性**：接收中断与轮询必须清理 `ORE`（先读 `SR` 再读 `DR`）；RS-485 切换 `DE/RE` 前必等 `USART_FLAG_TC == SET`。
7. **I2C 健壮性**：软件 I2C 默认 ~100 kHz，内置 9 脉冲总线解锁与 Clock Stretching 有界超时，绝不允许 `while(!flag);` 死等。
8. **关键变量加 `volatile`**：凡是在 ISR 与主循环之间共享的标志、缓冲索引或 `s_tick_ms`，必须声明为 `volatile`。

---

## 四、 机械装置与收藏品专项固件模式

1. **舵机平滑缓动插值（防猛甩撞壳体）**：绝不阶跃写大角度！用 `BSP_Servo_RampStep()` 在 `10~20ms` 周期内渐进逼近目标角。
2. **机械归零与限位保护（Homing + 独立 `home_steps` 超时）**：开机低速反向寻找霍尔/微动开关清零，超最大步数立刻停机断电报错。
3. **WS2812B `TIM1_CH1 (PA8) + DMA1_Channel2`**：72MHz 下 `PSC = 0, ARR = 89`（800kHz），帧尾 ≥ 50 个全 `0` 槽位（`> 62.5 μs` Reset 锁存）；`board_pins.h` 必须定义 `WS2812_LED_COUNT`。
4. **掉电记忆防误擦写**：使用 `BSP_Flash_SaveBlock()` / `BSP_Flash_LoadBlock()`（`0x0800FC00`，魔数 + 长度 + CRC-16，擦除前自动喂 `IWDG` 并关中断）。
5. **非阻塞音频串口协议（DFPlayer Mini）**：通过 10 字节定长帧非阻塞发送，绝不用 `delay` 卡死灯效和舵机。
