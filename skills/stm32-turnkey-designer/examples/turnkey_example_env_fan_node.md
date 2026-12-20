# 端到端示范案例：温湿度自动调速风扇节点（STM32F103C8T6 · v6.0）

本例演示激活 `stm32-turnkey-designer` v6.0 Skill 后，当用户仅提供：
> **设备**：STM32F103C8T6 Blue Pill 核心板、DHT11（5V 裸传感器，VCC/DATA/GND）、0.96 寸 I2C OLED（3.3V，GND/VCC/SCL/SDA，地址 0x3C）、1 颗轻触按键、1 个 12V 直流小风扇（需调速）、USB 转串口 CH340（调试）。
> **功能**：每 2 秒读温湿度显示到 OLED 并通过串口打印；温度 > 28°C 自动线性提升风扇转速（25 kHz PWM），按下按键切换“自动/强制全速/强制停机”三挡模式；板载 LED 心跳闪烁；要求带看门狗与开机自检。

AI 必须按 **StdPeriph + 确定性脚手架 + 运行时兜底三件套 + ARMCC 真编译** 产出的标准交钥匙交付物如下：

---

## 1. 经 `stm32_design_check.py check` 校验通过的 `design.json`

```json
{
  "mcu": "STM32F103C8T6",
  "clocks": {
    "sysclk_mhz": 72,
    "apb1_mhz": 36,
    "apb1_div": 2,
    "apb2_mhz": 72,
    "adc_mhz": 12
  },
  "power": {
    "vin_v": 5.0,
    "ldo_vout_v": 3.3,
    "ldo_current_ma": 150,
    "regulator": "LDO"
  },
  "power_rails": [
    {
      "name": "EXT_12V",
      "voltage_v": 12.0,
      "max_ma": 1000,
      "loads": [
        { "name": "FAN_12V", "ma": 300 }
      ]
    },
    {
      "name": "MCU_3V3",
      "voltage_v": 3.3,
      "max_ma": 300,
      "loads": [
        { "name": "STM32", "ma": 60 },
        { "name": "OLED", "ma": 25 }
      ]
    }
  ],
  "i2c_buses": [
    {
      "bus": "I2C1",
      "vdd": 3.3,
      "fast_mode": false,
      "cb_pf": 80,
      "pullups_ohm": [4700],
      "devices": [
        { "name": "OLED", "addr": "0x3C" }
      ]
    }
  ],
  "peripherals": ["USART1", "I2C1", "TIM2"],
  "dma_requests": [],
  "pins": [
    { "pin": "PA8",  "function": "DHT11_DATA",  "mode": "OUT_OD",      "signal_voltage": 5.0, "pull": "NONE", "current_ma": 2,   "speed_mhz": 2 },
    { "pin": "PB6",  "function": "I2C1_SCL",    "mode": "OUT_OD",      "signal_voltage": 3.3, "pull": "NONE", "current_ma": 3,   "speed_mhz": 10 },
    { "pin": "PB7",  "function": "I2C1_SDA",    "mode": "OUT_OD",      "signal_voltage": 3.3, "pull": "NONE", "current_ma": 3,   "speed_mhz": 10 },
    { "pin": "PA0",  "function": "FAN_PWM",     "af": "TIM2_CH1",      "mode": "AF_PP",       "pwm_freq_hz": 25000, "current_ma": 5, "speed_mhz": 50 },
    { "pin": "PA1",  "function": "KEY_MODE",    "mode": "IPU",         "signal_voltage": 3.3, "pull": "UP",   "current_ma": 0,   "exti": true },
    { "pin": "PA9",  "function": "USART1_TX",   "af": "USART1_TX",     "mode": "AF_PP",       "signal_voltage": 3.3, "pull": "NONE", "current_ma": 2, "speed_mhz": 50 },
    { "pin": "PA10", "function": "USART1_RX",   "af": "USART1_RX",     "mode": "IN_FLOATING", "signal_voltage": 5.0, "pull": "NONE", "current_ma": 0 },
    { "pin": "PC13", "function": "LED_HEART",   "mode": "OUT_PP",      "signal_voltage": 3.3, "pull": "NONE", "current_ma": 1.3, "speed_mhz": 2, "drive": "SINK" }
  ],
  "requirements": [
    { "id": "R01", "desc": "DHT11 single-bus 5V FT safe read", "code_symbol": "BSP_DHT11_Read" },
    { "id": "R02", "desc": "OLED I2C1 status display", "code_symbol": "BSP_OLED_Flush" },
    { "id": "R03", "desc": "25kHz fan PWM linear speed control", "code_symbol": "BSP_PWM_InitChannel" },
    { "id": "R04", "desc": "Mode button debounce switch", "code_symbol": "KEY_MODE_PIN" },
    { "id": "R05", "desc": "12V fan isolated power rail", "rail_name": "EXT_12V" },
    { "id": "R06", "desc": "IWDG 2s watchdog + POST + HardFault", "code_symbol": "BSP_IWDG_Init" }
  ]
}
```

> 关键避坑决策：DHT11 是 **5V 信号**，刻意避开 `PA0–PA7`、`PB0–PB1` 和 `PB5`，选用 **`PA8`（FT 引脚，Pin 29）** 并配 `OUT_OD`、关闭内部上下拉；`PC13` 低电平灌电流驱动 LED（≈1.3mA ≤ 3mA）；软件 I2C (`bsp_i2c_soft`) 默认 ~100 kHz 且带 Clock Stretching 超时，避开 F103 硬件 I2C 挂死隐患。

---

## 2. 一键生成脚手架 + Keil `.uvprojx` 工程

```powershell
python ".agents/skills/stm32-turnkey-designer/scripts/stm32_design_check.py" check --file design.json
python ".agents/skills/stm32-turnkey-designer/scripts/stm32_design_check.py" calc --pwm --tim TIM2 --freq 25000
python ".agents/skills/stm32-turnkey-designer/scripts/stm32_scaffold.py" --design design.json --out ./fan_node --modules bsp_dht11,bsp_i2c_soft,bsp_oled,bsp_pwm_servo --name ENV_FAN_NODE
```

脚手架自动产出：
- `src/Core/board_pins.h`（StdPeriph `GPIOA` / `GPIO_Pin_x`，100% 由 `design.json` 确定性生成）
- `src/Core/main.c`（内置 `BSP_SysTick_Init`、`BSP_Fault_RegisterSafeOff`、`BSP_SelfTest_RunPOST`、`BSP_IWDG_Init(2000U)` 与串口 CLI）
- `src/BSP/*`（强制自带 `bsp_systick`、`bsp_uart`、`bsp_watchdog`、`bsp_fault`、`bsp_selftest` 与所选外设驱动）
- `project.uvprojx`（可直接双击用 Keil MDK 5 + ST-Link 调试/烧录）
- `build_and_verify.bat` 与 `platformio.ini`（`framework = spl`）

---

## 3. 逐线物理连接总表（含辅助元器件）

| 模块 | 模块丝印脚 | MCU 引脚 (Pin号) | 串/并联辅助器件 | 说明 |
| :--- | :--- | :--- | :--- | :--- |
| **电源** | USB `5V` → 核心板 `5V` | 核心板 `5V` | — | 核心板 LDO 稳出 `3.3V`（独立 `12V` 专供风扇） |
| **DHT11** | `VCC` / `GND` / `DATA` | `5V` / `GND` / **`PA8 (Pin 29)`** | `DATA`-`5V` 间 **`4.7kΩ`** 上拉 | `PA8` 为 FT 脚，禁止开内部上下拉 |
| **OLED** | `VCC` / `GND` / `SCL` / `SDA` | `3.3V` / `GND` / **`PB6 (Pin 42)`** / **`PB7 (Pin 43)`** | 无内置上拉时补两颗 **`4.7kΩ`** 至 `3.3V` | 7 位地址 `0x3C`，`OUT_OD` |
| **按键** | 脚 1 / 脚 2 | **`PA1 (Pin 11)`** / `GND` | 内部 `IPU`（可选并 `100nF`） | 20ms 非阻塞消抖切换三挡模式 |
| **12V 风扇** | 正极 / 负极 | `+12V` / **`AO3400 D极`** | `PA0 (Pin 10)` → **`100Ω`** → G；G-S 并 **`10kΩ`**；风扇反并 **`1N4007`** | **12V 地与核心板 `GND` 必须共地！** |
| **CH340** | `TXD` / `RXD` / `GND` | **`PA10 (Pin 31)`** / **`PA9 (Pin 30)`** / `GND` | — | `115200 8N1`，`PA10` 为 FT |
| **调试口** | ST-Link `SWDIO`/`SWCLK`/`GND` | **`PA13 (Pin 34)`** / **`PA14 (Pin 37)`** / `GND` | — | 保留 SWD 在线烧录与调试 |

---

## 4. `src/Core/board_pins.h`（StdPeriph 真源示例）

```c
#ifndef __BOARD_PINS_H
#define __BOARD_PINS_H

#include "stm32f10x.h"

#define PROJECT_TITLE "ENV_FAN_NODE"

#define DHT11_DATA_PORT GPIOA
#define DHT11_DATA_PIN  GPIO_Pin_8
#define I2C1_SCL_PORT   GPIOB
#define I2C1_SCL_PIN    GPIO_Pin_6
#define I2C1_SDA_PORT   GPIOB
#define I2C1_SDA_PIN    GPIO_Pin_7
#define FAN_PWM_PORT    GPIOA
#define FAN_PWM_PIN     GPIO_Pin_0
#define KEY_MODE_PORT   GPIOA
#define KEY_MODE_PIN    GPIO_Pin_1
#define USART1_TX_PORT  GPIOA
#define USART1_TX_PIN   GPIO_Pin_9
#define USART1_RX_PORT  GPIOA
#define USART1_RX_PIN   GPIO_Pin_10
#define LED_HEART_PORT  GPIOC
#define LED_HEART_PIN   GPIO_Pin_13

#define ACTUATOR_SAFE_OFF 0U

#endif /* __BOARD_PINS_H */
```

---

## 5. 强制交叉审计与真编译门禁

编写完成 `src/App/app_main.c`（实现 `App_Init` / `App_SafeOff` / `App_Task`）和 `WIRING_AND_FLASH_GUIDE.md` 后运行：

```powershell
python ".agents/skills/stm32-turnkey-designer/scripts/stm32_design_check.py" audit --project ./fan_node --compile --strict-compile
```

验收产出：
- `build/firmware.hex` 与 `build/firmware.bin`（`0 Errors, 0 ARMCC Warnings`，Flash/SRAM 实测占比）
- `project.uvprojx`（Keil uVision 5 工程）
- 需求追踪矩阵 `R01–R06` 100% 覆盖文档、电源轨与源码

---

## 6. 辅助 BOM 与上电验收
- **BOM**：`AO3400` × 1、`1N4007` × 1、`4.7kΩ` × 1~3、`100Ω` × 1、`10kΩ` × 1、`100nF` × 1、杜邦线若干。
- **验收**：万用表确认 `3.3V-GND` / `5V-GND` / `12V-GND` 无短路且共地 → ST-Link 烧录 `build/firmware.hex`（或打开 `project.uvprojx` 按 F8）→ 串口 `115200 8N1` 查看 `[POST]` 报告与 `I2C1 scan: 0x3C` → 键入 `'0'` 测试急停、`?` 查看 CLI。
