---
name: stm32-turnkey-designer
description: >-
  Production-grade dual-backend turnkey STM32 designer (v9.0):
  STM32F103C8/CB (Cortex-M3, StdPeriph, 19 BSP modules) AND
  STM32F407xx (Cortex-M4F + FPv4-SP FPU, RM0090 HAL-Compat, 16 BSP modules).
  Includes multi-HSE (8/25MHz), strict schema guard, F103C8/R64/F407 pin/AF/DMA2 validation,
  SSOT auto-generated guide with Mermaid power/bus topology, binary vector-table & HEX checksum
  verification, Keil .uvprojx / PlatformIO / CMake exports, 61-test self-check suite, and real ARMCC builds.
  Use this skill whenever the user provides an STM32 chip/board model, external
  peripheral/module pinout details, and desired functionality, expecting a complete
  ready-to-build solution: power/level/bus/pin/timer/I2C/DMA conflict checks,
  deterministic scaffolding with runtime safety nets (IWDG watchdog, HardFault safe-off,
  POST self-test & serial CLI), full compilable firmware (.hex/.bin when local Keil
  ARMCC is available), zero-ambiguity physical wiring diagrams, BOM, and flashing SOP.
  当用户提供 STM32/32位单片机型号、外设模块引脚资料与目标功能，要求自动完成连线设计、
  全链路电气防呆校验、带看门狗/故障关断/开机自检兜底的完整真实驱动代码、编译产出可烧录固件
  (.hex/.bin) 及烧录验收指南时使用此 Skill。
---

# STM32 Turnkey Designer v9.0（双满血对等后端：F103C8/CB 19 模块 + F407 16 模块 + 二进制级校验）

本 Skill 的核心使命：**让用户只做两件事——按图接线、烧录固件；其余一切电气审查、资源冲突化解、确定性代码生成、运行时安全兜底、真编译出 `.hex/.bin` 与排错指南，全部由 Agent 一次性端到端交付。**

---

## 适用范围与降级边界

- **双原生满血后端（Tier 1 真编译出 `.hex/.bin`）**：
  - **Backend 1 — `STM32F103C8/CB`（LQFP-48, Cortex-M3）**：DS5319/RM0008 数据库、**19 组 StdPeriph 驱动**（[MANIFEST.md](./assets/bsp_lib/MANIFEST.md)，新增 `bsp_exti`）、Keil `.uvprojx` + `platformio.ini` (`spl`) + `HSE_VALUE` 注入 + `ARMCC 5.06` 真编译。
  - **Backend 2 — `STM32F407xx`（VE/VG/ZE/ZG, Cortex-M4F + FPv4-SP FPU）**：DS8626/RM0090 数据库、**16 组自包含 HAL 兼容驱动**（[MANIFEST_F407.md](./assets/bsp_lib_f407/MANIFEST_F407.md)，`HSE_VALUE_MHZ` 支持 `8/25MHz` → `168MHz` PLL + 5WS + I/D-Cache + 硬件 FPU，新增 `ws2812`/`stepper`/`io_expand`/`exti`/DFPlayer，**无需另装 `STM32F4xx_DFP`**）、Keil `.uvprojx` + `platformio.ini` (`stm32cube`) + GCC `CMakeLists.txt` + `ARMCC --cpu=Cortex-M4.fp.sp` 真编译。
- **校验级支持 + 硬拒绝防错套**：内置 `STM32F103RB/RC/RD/RE`（LQFP-64，51 GPIO）校验数据库；对未内置真实后端的芯片（如 `STM32H743` / `G030`），脚手架与编译引擎 **主动硬拒绝**，严禁跨系列错套代码。
- **不适用**：纯 Linux/MPU（如树莓派/RK3588）、高压市电 220V 直连控制（必须强调隔离/专业安规设计）、未给出任何安全电气边界的强功率电路。

---

## 三层兜底体系（优秀的交钥匙 Skill 必须自带兜底！）

1. **设计期兜底**：`stm32_design_check.py check` + `calc` 内置 **严格 Schema 未知字段拼写拦截**、**`F103C8`/`F103R64`/`F407` 三系芯片数据库**、**`clocks.hse_mhz` 多晶振校验**、**F407 `DMA2` Stream 冲突校验**、**`ws2812_count` 隐式 `PA8`/`DMA1_Ch2` 或 `DMA2_Stream1` 冲突检查**、5V/非 FT/`PB5`/`TTa`/`PC13–15`、电源轨、I2C 地址与上拉并联、**编码器 `CH1+CH2` 强校验**、`TIM2` 4 模式重映射、EXTI/USB+CAN 互斥；`calc` 支持 **`--pll` PLL 时钟树、`--divider` E24 分压阻值**、边沿/中心对齐 PWM、`TIM1 BDTR.DTG` 死区、`bxCAN`、`USART_BRR`、ADC、I2C 上拉与 LDO 结温。
2. **构建与二进制期兜底（SSOT 单一真源）**：`stm32_scaffold.py` 从 `design.json` **100% 确定性生成 `board_pins.h`、`project.uvprojx` 与含 Mermaid 电源/总线拓扑图的 `WIRING_AND_FLASH_GUIDE.md`**（含供电轨表、高危红线、需求矩阵、BOM 与 SOP），并对非 `F103C8/CB` / `F407xx` 执行硬拒绝；`stm32_keil_build.py` 注入 `HSE_VALUE` / `HSE_VALUE_MHZ`，并在产出固件后执行 **`verify_firmware_binary()`（`firmware.bin` 向量表 `MSP`/Thumb `Reset_Handler`/自定义 `HardFault_Handler` + `firmware.hex` 全记录校验和与 EOF 校验）**；`audit --compile` 强校验 **`power_rails` 文档覆盖、5V/电平转换说明、`project.uvprojx` XML 与 `.c` 同步**、成对引脚、`App_Task` 阻塞延时、`.c` 运行时安全关断与精确 `Total ROM Size`。
3. **固件运行时兜底与全量回归自检**：F103/F407 均内置 `watchdog`、`fault`（RCC 门控 + **`PC13` 输入防误驱高** + 打印 `HFSR/CFSR/BFAR`）、`selftest`（POST + 扫 I2C + CLI）、`exti` 硬件中断回调；附带 **`scripts/test_skill_selfcheck.py`（61 项自动化回归：覆盖 F103 19 模块 + F407 16 模块 25MHz/FPU 双后端全量真编译链接 + 二进制向量表/HEX 校验）**。

---

## 标准 5 阶段执行流程

### Phase 1：需求解析与 1 轮极简澄清
1. 提取主控、工具链、供电树、每个外设的供电/信号电平/峰值电流/I2C 地址/丝印及目标功能。
2. **缺失致命信息时**，按 [stm32_fallback_and_recovery_playbook.md](./references/stm32_fallback_and_recovery_playbook.md) **合并在 1 轮内最多提问 4 项**；非致命参数直接采用安全默认并在交付开头醒目标注 `[默认假设]`。
3. 按需查阅：
   - 引脚与约束：[stm32_mcu_pinout_and_constraints.md](./references/stm32_mcu_pinout_and_constraints.md)
   - 外设接线图谱：[stm32_peripheral_wiring_catalog.md](./references/stm32_peripheral_wiring_catalog.md)
   - 驱动资源清单：F103 [MANIFEST.md](./assets/bsp_lib/MANIFEST.md) | F407 [MANIFEST_F407.md](./assets/bsp_lib_f407/MANIFEST_F407.md)

### Phase 2：资源分配、`design.json` 建模与防呆校验（Gate 1）
1. 默认保留 `PA13(SWDIO)`、`PA14(SWCLK)` 与 `USART1(PA9/PA10)`。
2. 编写完整 `design.json`（含 `clocks`、`power`、`power_rails`、`i2c_buses`、**`spi_devices`**、`peripherals`、`dma_requests`、`pins`，以及对于 **15–30 项复杂系统**必填的 **`requirements`** 追踪列表 `[{"id":"R01","desc":"...","code_symbol":"..."}]`）。
3. 强制运行脚本并达到 **`0 Errors`**（遇到冲突按 [冲突化解手册](./references/stm32_fallback_and_recovery_playbook.md) 自动重新分配）：
   ```powershell
   python "./scripts/stm32_design_check.py" check --file design.json
   python "./scripts/stm32_design_check.py" calc --pll ... # / --divider / --pwm --center-aligned / --deadtime / --can / --uart / --adc-settling / --i2c-pullup / --ldo-thermal
   python "./scripts/test_skill_selfcheck.py"   # 修改脚本或驱动后执行 61 项双后端全量回归自检
   ```

### Phase 3：确定性脚手架生成 + 真实业务编写
1. 运行脚手架一键生成安全加固底座（自动包含 `systick/uart/watchdog/fault/selftest`、确定性 `board_pins.h`、SSOT **`WIRING_AND_FLASH_GUIDE.md`**、Keil `project.uvprojx` 与 `build_and_verify.bat`）：
   ```powershell
   python "./scripts/stm32_scaffold.py" --design design.json --out <项目目录> --modules <模块逗号列表> --name <ASCII项目名>
   ```
2. 对照 [stm32_firmware_architecture_guide.md](./references/stm32_firmware_architecture_guide.md)，编写完整无占位的 `src/App/app_main.c`（实现 `App_Init`、`App_SafeOff`、`App_Task`）。

### Phase 4：物理接线手册 + 强制交叉审计与真编译（Gate 2）
1. 参照 [stm32_flashing_and_bringup_sop.md](./references/stm32_flashing_and_bringup_sop.md) 与 [turnkey_example_env_fan_node.md](./examples/turnkey_example_env_fan_node.md)，产出 **`WIRING_AND_FLASH_GUIDE.md`**（含供电树与共地、逐线连接表、须电平转换醒目标注、辅助 BOM、上电前万用表 4 步自检、烧录与 CLI 排错步骤）。
2. 先探测工具链并执行强制交叉审计 + 编译门禁：
   ```powershell
   python "./scripts/stm32_keil_build.py" --probe
   python "./scripts/stm32_design_check.py" audit --project <项目目录> --compile
   ```
   （必须修复至 **`0 Errors`** 才允许交付！）

### Phase 5：最终交付 Sign-Off 验收清单
向用户交付前逐项确认（全部附上可点击文件链接）：
- [ ] `design.json` 已通过 `check`（`0 Errors`）
- [ ] `WIRING_AND_FLASH_GUIDE.md` 覆盖全部引脚、共地、BOM、万用表自检、烧录与串口 CLI 诊断说明
- [ ] `src/Core/board_pins.h` 与接线表 100% 一致，含 `IWDG`/`HardFault`/`POST` 运行时兜底
- [ ] `audit --compile` 通过（若本机有 Keil，已真实交付 `build/firmware.hex` 与 `build/firmware.bin` 及 Flash/SRAM 占比；若无，已如实说明降级状态）
- [ ] 醒目提示本项目最易接错烧板的 3~5 条防呆红线，以及 `build_and_verify.bat` 一键重编译用法
