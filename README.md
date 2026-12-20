# STM32 Turnkey Designer (v9.0)

> **Dual-backend turnkey STM32 hardware/firmware designer for AI coding agents** — 兼容 **Agent Skills 开放标准 (`npx skills add`)** 与 **Antigravity Plugin (`agy plugin install`)**。

让使用者只做两件事——**按图接线、烧录固件**；其余电气审查、资源冲突化解、确定性工程生成、运行时安全兜底、Keil ARMCC 真编译与二进制/HEX 校验、SSOT 接线与排错手册，全部由 Agent 一次性端到端完成。

---

## 核心特性（v9.0）

- **双满血真实代码后端（Tier 1 真编译产出 `.hex/.bin`）**
  - **`STM32F103C8/CB`（LQFP-48, Cortex-M3）**：19 组 StdPeriph 驱动（含 `bsp_exti`），支持 `HSE_VALUE` 注入。
  - **`STM32F407xx`（VE/VG/ZE/ZG, Cortex-M4F + FPv4-SP FPU）**：16 组自包含 RM0090 / HAL 兼容驱动（含 `ws2812`、`stepper`、`io_expand`、`exti`、DFPlayer Mini），支持 **`8/25MHz` 多晶振 (`HSE_VALUE_MHZ`)**，无需额外安装 `STM32F4xx_DFP`。
- **三层全链路兜底体系**
  1. **设计期校验 (`stm32_design_check.py`)**：严格 Schema 未知字段拦截、`F103C8`/`F103R64`/`F407` 三系芯片数据库、5V/非 FT/`PB5`/`TTa`/`PC13–15`、I2C 地址与上拉并联、`TIM2` 重映射与编码器 `CH1+CH2`、F407 `DMA2` Stream 冲突、`ws2812_count` 隐式冲突、`clocks.hse_mhz` 校验；内置 `calc` 计算器（`--pll`、`--divider`、`--pwm --center-aligned`、`--deadtime`、`--can`、`--uart`、`--adc-settling`、`--i2c-pullup`、`--ldo-thermal`）。
  2. **构建与二进制期校验 (`stm32_scaffold.py` / `stm32_keil_build.py`)**：从 `design.json` 100% 确定性生成 `board_pins.h`、Keil `project.uvprojx`、PlatformIO `platformio.ini`、GCC `CMakeLists.txt` 及带 **Mermaid 电源与总线拓扑图** 的 SSOT `WIRING_AND_FLASH_GUIDE.md`；编译后执行 `verify_firmware_binary()` 校验 `firmware.bin` 向量表（`MSP`、Thumb `Reset_Handler`、自定义 `HardFault_Handler`）及 `firmware.hex` 全记录校验和。
  3. **运行时安全网与回归自检**：双后端内置 `watchdog`（IWDG）、`fault`（RCC 门控 + `PC13` 输入防误驱高 + `HFSR/CFSR/BFAR` 转储）、`selftest`（POST + I2C 扫描 + CLI），附带 **61 项自动化回归测试 (`test_skill_selfcheck.py`)**。
- **跨系列硬拒绝保护**：内置 `STM32F103RB/RC/RD/RE`（LQFP-64）校验数据库；对未内置代码后端的型号（如 `STM32H743` / `G030`），脚手架与编译引擎主动拒绝，防止跨芯片错套代码。

---

## 目录结构

```text
stm32-turnkey-designer/
├── plugin.json                        # Antigravity Plugin 清单
├── README.md                          # 用户说明与安装文档
├── LICENSE                            # MIT 开源协议
├── .gitignore
├── assets/
│   └── logo.svg                       # 插件图标
└── skills/
    └── stm32-turnkey-designer/
        ├── SKILL.md                   # AI 执行主入口
        ├── scripts/                   # 校验 / 计算 / 脚手架 / Keil 构建 / 61 项自检
        ├── references/                # 引脚约束、外设接线图谱、架构与故障恢复手册
        ├── examples/                  # 交钥匙示例
        └── assets/                    # F103 (19组) 与 F407 (16组) 真实 BSP 驱动库
```

---

## 安装方式

### 方式 1：一行命令跨平台安装（推荐，支持 Antigravity / Claude Code / Cursor / Codex 等）

```bash
npx skills add liujia2855/stm32-turnkey-designer
```

### 方式 2：作为 Antigravity Plugin 安装（支持在设置页一键开关管理）

```bash
agy plugin install https://github.com/liujia2855/stm32-turnkey-designer
```

### 方式 3：手动克隆 / 复制目录

- **Antigravity 全局生效**（所有工作区可用）：
  - Skill 目录：`~/.gemini/config/skills/stm32-turnkey-designer/`（复制本仓库中的 `skills/stm32-turnkey-designer/`）
  - 或 Plugin 目录：`~/.gemini/config/plugins/stm32-turnkey-designer/`（复制整个仓库）
- **仅单个项目生效**：复制到目标项目的 `<project>/.agents/skills/stm32-turnkey-designer/`
- **其他工具**：可分别复制到 `~/.claude/skills/`、`~/.cursor/skills/`、`~/.codex/skills/`

---

## 运行环境与降级策略

- **必需**：Python 3.10+（仅使用标准库，无需 `pip install` 第三方包）。
- **可选（用于本机真编译 `.hex/.bin`）**：Keil MDK5（`ARMCC 5.06`）。
  - 脚本会自动探测本机 Keil / DFP / CMSIS 路径，无硬编码路径。
  - **若本机未安装 Keil**：不会中断流程，而是优雅降级为交付已通过全链路电气/Schema 审计的完整源码、`board_pins.h`、`project.uvprojx`、`platformio.ini`、`CMakeLists.txt` 及 SSOT 接线手册。

---

## 安装后自检

进入安装目录的 `skills/stm32-turnkey-designer/` 后运行：

```bash
# 1. 探测本机 Keil ARMCC 编译环境
python scripts/stm32_keil_build.py --probe

# 2. 运行 61 项自动化回归自检（无 Keil 时编译链接项会按环境如实提示）
python scripts/test_skill_selfcheck.py
```

---

## 快速上手示例

安装后直接向你的 AI 助手发送类似需求即可触发：

> 使用 STM32F103C8T6 核心板，外设清单：SHT30（3.3V, I2C 0x44）、0.96 寸 OLED（3.3V, I2C 0x3C）、SG90 舵机（独立 5V 供电），请帮我完成电气防呆校验、生成带看门狗/自检的固件工程、产出接线与烧录手册并编译出 `.hex/.bin`。

或使用 F407 后端：

> 使用 STM32F407VE（25MHz 外部晶振）设计带 bxCAN 500kbps、TIM1 互补死区 PWM 与编码器闭环的控制器，输出 Keil / PlatformIO / CMake 工程和 Mermaid 拓扑接线指南。

---

## 开源协议

[MIT License](./LICENSE)
