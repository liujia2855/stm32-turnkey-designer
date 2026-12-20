#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
STM32 Turnkey Project Scaffolder (v9.0 - Dual Backend: F103C8/CB + F407 Cortex-M4F/FPU + Multi-HSE + Mermaid SSOT).
Deterministically generates a clean, safety-hardened STM32 project skeleton
from a validated design.json (Single Source of Truth):
  - Backend 1: STM32F103C8/CB (Cortex-M3, StdPeriph, 19 BSP modules)
  - Backend 2: STM32F407xx    (Cortex-M4F + FPv4-SP, RM0090 HAL-Compat, 16 BSP modules, 8/25 MHz HSE)
  - Outputs: board_pins.h, main.c, app_main.h, src/BSP/*, WIRING_AND_FLASH_GUIDE.md (with Mermaid topology),
             project.uvprojx, platformio.ini, CMakeLists.txt (F407), build_and_verify.bat
"""

import argparse
import json
import re
import shutil
import sys
from pathlib import Path
from typing import List, Set

sys.dont_write_bytecode = True

try:
    sys.stdout.reconfigure(encoding="utf-8")
except Exception:
    pass

SKILL_ROOT = Path(__file__).resolve().parent.parent
BSP_LIB_DIR = SKILL_ROOT / "assets" / "bsp_lib"
BSP_LIB_F407_DIR = SKILL_ROOT / "assets" / "bsp_lib_f407"
CORE_SAFETY_MODULES = ["bsp_systick", "bsp_uart", "bsp_watchdog", "bsp_fault", "bsp_selftest"]
CORE_SAFETY_F407_MODULES = ["bsp_f4_systick", "bsp_f4_uart", "bsp_f4_watchdog", "bsp_f4_fault", "bsp_f4_selftest"]


def port_pin_macro(pin_str: str):
    p = pin_str.upper().strip()
    return f"GPIO{p[1]}", f"GPIO_Pin_{p[2:]}"


def sanitize_macro_name(raw_name: str, used: Set[str]) -> str:
    clean = re.sub(r"[^A-Z0-9_]", "_", str(raw_name).upper()).strip("_")
    clean = re.sub(r"_+", "_", clean)
    if not clean:
        clean = "PIN"
    if clean[0].isdigit():
        clean = f"PIN_{clean}"
    cand = clean
    idx = 2
    while cand in used:
        cand = f"{clean}_{idx}"
        idx += 1
    used.add(cand)
    return cand


def _xml_escape(s: str) -> str:
    return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;").replace('"', "&quot;")


def generate_keil_uvprojx(out_dir: Path, title: str, all_mods: List[str]) -> Path:
    """Write a minimal valid Keil uVision 5 .uvprojx for STM32F103C8 (MicroLib + StdPeriph + ST-Link)."""
    safe_title = _xml_escape(title)
    bsp_entries = "\n".join(
        f"            <File><FileName>{m}.c</FileName><FileType>1</FileType>"
        f"<FilePath>.\\src\\BSP\\{m}.c</FilePath></File>"
        for m in all_mods
    )
    uvprojx = f"""<?xml version="1.0" encoding="UTF-8" standalone="no" ?>
<Project xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" xsi:noNamespaceSchemaLocation="project_projx.xsd">
  <SchemaVersion>2.1</SchemaVersion>
  <Header>### STM32 Turnkey Designer v7.0 uVision5 Project ###</Header>
  <Targets>
    <Target>
      <TargetName>{safe_title}</TargetName>
      <ToolsetNumber>0x4</ToolsetNumber>
      <ToolsetName>ARM-ADS</ToolsetName>
      <TargetOption>
        <TargetCommonOption>
          <Device>STM32F103C8</Device>
          <Vendor>STMicroelectronics</Vendor>
          <PackID>Keil.STM32F1xx_DFP.2.2.0</PackID>
          <Cpu>IRAM(0x20000000,0x5000) IROM(0x08000000,0x10000) CPUTYPE("Cortex-M3") CLOCK(12000000)</Cpu>
          <OutputDirectory>.\\build\\</OutputDirectory>
          <OutputName>firmware</OutputName>
          <CreateExecutable>1</CreateExecutable>
          <CreateHexFile>1</CreateHexFile>
        </TargetCommonOption>
        <TargetArmAds>
          <ArmAdsMisc>
            <useUlib>1</useUlib>
          </ArmAdsMisc>
          <Cads>
            <Optim>3</Optim>
            <uC99>1</uC99>
            <uGnu>1</uGnu>
            <VariousControls>
              <Define>STM32F10X_MD,USE_STDPERIPH_DRIVER</Define>
              <IncludePath>.\\src\\Core;.\\src\\BSP;.\\src\\App</IncludePath>
            </VariousControls>
          </Cads>
        </TargetArmAds>
        <DebugOption>
          <Driver>STLink\\ST-LINKIII-KEIL_SWO.dll</Driver>
        </DebugOption>
      </TargetOption>
      <Groups>
        <Group>
          <GroupName>Core</GroupName>
          <Files>
            <File><FileName>main.c</FileName><FileType>1</FileType><FilePath>.\\src\\Core\\main.c</FilePath></File>
          </Files>
        </Group>
        <Group>
          <GroupName>App</GroupName>
          <Files>
            <File><FileName>app_main.c</FileName><FileType>1</FileType><FilePath>.\\src\\App\\app_main.c</FilePath></File>
          </Files>
        </Group>
        <Group>
          <GroupName>BSP</GroupName>
          <Files>
{bsp_entries}
          </Files>
        </Group>
      </Groups>
    </Target>
  </Targets>
  <RTE>
    <components>
      <component Cclass="CMSIS" Cgroup="CORE" Cvendor="ARM"/>
      <component Cclass="Device" Cgroup="Startup" Cvendor="Keil"/>
      <component Cclass="Device" Cgroup="StdPeriph Drivers" Csub="Framework" Cvendor="Keil"/>
      <component Cclass="Device" Cgroup="StdPeriph Drivers" Csub="RCC" Cvendor="Keil"/>
      <component Cclass="Device" Cgroup="StdPeriph Drivers" Csub="GPIO" Cvendor="Keil"/>
      <component Cclass="Device" Cgroup="StdPeriph Drivers" Csub="EXTI" Cvendor="Keil"/>
      <component Cclass="Device" Cgroup="StdPeriph Drivers" Csub="TIM" Cvendor="Keil"/>
      <component Cclass="Device" Cgroup="StdPeriph Drivers" Csub="USART" Cvendor="Keil"/>
      <component Cclass="Device" Cgroup="StdPeriph Drivers" Csub="ADC" Cvendor="Keil"/>
      <component Cclass="Device" Cgroup="StdPeriph Drivers" Csub="DMA" Cvendor="Keil"/>
      <component Cclass="Device" Cgroup="StdPeriph Drivers" Csub="SPI" Cvendor="Keil"/>
      <component Cclass="Device" Cgroup="StdPeriph Drivers" Csub="CAN" Cvendor="Keil"/>
      <component Cclass="Device" Cgroup="StdPeriph Drivers" Csub="Flash" Cvendor="Keil"/>
      <component Cclass="Device" Cgroup="StdPeriph Drivers" Csub="IWDG" Cvendor="Keil"/>
    </components>
  </RTE>
</Project>
"""
    proj_path = out_dir / "project.uvprojx"
    proj_path.write_text(uvprojx, encoding="utf-8")
    return proj_path


LQFP48_PIN_NUM = {
    "PC13": 2, "PC14": 3, "PC15": 4, "PD0": 5, "PD1": 6,
    "PA0": 10, "PA1": 11, "PA2": 12, "PA3": 13, "PA4": 14, "PA5": 15, "PA6": 16, "PA7": 17,
    "PB0": 18, "PB1": 19, "PB2": 20, "PB10": 21, "PB11": 22,
    "PB12": 25, "PB13": 26, "PB14": 27, "PB15": 28,
    "PA8": 29, "PA9": 30, "PA10": 31, "PA11": 32, "PA12": 33,
    "PA13": 34, "PA14": 37, "PA15": 38, "PB3": 39, "PB4": 40,
    "PB5": 41, "PB6": 42, "PB7": 43, "PB8": 45, "PB9": 46,
}
JTAG_DEFAULT_PINS = {"PA15", "PB3", "PB4"}


def generate_mermaid_topology(design: dict, title: str) -> List[str]:
    """Emit a clean Mermaid power & bus topology diagram for WIRING_AND_FLASH_GUIDE.md."""
    mcu = str(design.get("mcu", "STM32F103C8T6"))
    hse = int(design.get("clocks", {}).get("hse_mhz", 8) or 8)
    lines = ["```mermaid", "flowchart LR", f'    MCU["{mcu} ({hse}MHz HSE)"]']
    for idx, r in enumerate(design.get("power_rails", [])):
        rname = str(r.get("name", f"RAIL{idx}"))
        rv = r.get("voltage_v", 0)
        lines.append(f'    R{idx}["{rname} ({rv}V)"] --> MCU')
    for idx, b in enumerate(design.get("i2c_buses", [])):
        bname = str(b.get("bus", f"I2C{idx}"))
        devs = ", ".join(f"{d.get('name')}" for d in b.get("devices", []))
        lines.append(f'    MCU --> I2C{idx}["{bname}: {devs}"]')
    if design.get("spi_devices"):
        sdevs = ", ".join(f"{s.get('name')}({s.get('cs_pin')})" for s in design.get("spi_devices", []))
        lines.append(f'    MCU --> SPI["SPI1: {sdevs}"]')
    periphs = {str(p).upper() for p in design.get("peripherals", [])}
    if any("CAN" in p for p in periphs):
        lines.append('    MCU --> CAN["CAN1 500kbps"]')
    if any("RS485" in p for p in periphs):
        lines.append('    MCU --> RS485["RS-485 (TC guard)"]')
    if design.get("ws2812_count"):
        lines.append(f'    MCU --> WS["WS2812B x{int(design["ws2812_count"])} (TIM1 DMA)"]')
    lines.append('    GND["Single-Point GND"] --- MCU')
    lines.append("```")
    return lines


def generate_wiring_guide(design: dict, out_dir: Path, title: str) -> Path:
    """Deterministically generate WIRING_AND_FLASH_GUIDE.md from design.json (SSOT)."""
    mcu = str(design.get("mcu", "STM32F103C8T6"))
    clks = design.get("clocks", {})
    sysclk = clks.get("sysclk_mhz", 72)
    apb1 = clks.get("apb1_mhz", 36)
    apb2 = clks.get("apb2_mhz", 72)
    adc_c = clks.get("adc_mhz", 12)
    hse_c = int(clks.get("hse_mhz", 8) or 8)

    lines: List[str] = [
        f"# {title} — 交钥匙接线、供电、拓扑、需求追踪与烧录手册（SSOT 自动生成）",
        "",
        f"> **主控**：`{mcu}` | **晶振/时钟**：`HSE={hse_c}MHz` → `SYSCLK={sysclk}MHz` / `APB1={apb1}MHz` / `APB2={apb2}MHz` / `ADCCLK={adc_c}MHz`  ",
        "> **`[默认假设]`**：调试口保留 `PA13(SWDIO)/PA14(SWCLK)`；调试串口 `USART1 115200 8N1`；内置 2s `IWDG` + `HardFault` 安全关断 + 开机 `POST`。",
        "",
        "## 一、 供电树、总线拓扑与单点共地说明",
        "",
        *generate_mermaid_topology(design, title),
        "",
        "所有独立电源（`5V` / `12V` / `24V`）负极必须与核心板 **`GND` 单点共地**；严禁把舵机、电机、继电器或大段灯带挂在 `MCU_3V3` 上！",
        "",
    ]
    rails = design.get("power_rails", [])
    if rails:
        lines.extend([
            "| 电源轨 | 电压 | 峰值总电流 / 上限 | 挂载负载明细 |",
            "| :--- | :---: | :---: | :--- |",
        ])
        for r in rails:
            rname = r.get("name", "RAIL")
            rv = r.get("voltage_v", 0)
            rmax = r.get("max_ma", 0)
            loads = r.get("loads", [])
            tot = sum(float(ld.get("ma", 0) or 0) for ld in loads)
            desc = ", ".join(f"{ld.get('name', 'load')}({ld.get('ma', 0)}mA)" for ld in loads) or "—"
            lines.append(f"| **`{rname}`** | `{rv}V` | `{tot:.0f}mA / {rmax}mA` | {desc} |")
        lines.append("")

    lines.extend([
        "## 二、 逐线物理连接总表（与 `board_pins.h` 100% 同源）",
        "",
        "| 功能信号 | MCU 引脚 (Pin号) | AF / 模式 | 信号电压 | 风险提示与辅助器件 |",
        "| :--- | :---: | :---: | :---: | :--- |",
    ])
    redlines: List[str] = []
    for p in design.get("pins", []):
        pin = str(p.get("pin", "")).upper().strip()
        pin_no = LQFP48_PIN_NUM.get(pin, "—")
        fn = p.get("function", "UNKNOWN")
        af = p.get("af", "")
        mode = p.get("mode", "")
        sig_v = float(p.get("signal_voltage", 3.3) or 3.3)
        ls = bool(p.get("level_shifted", False))
        aux = str(p.get("aux_parts", "")).strip()
        tags: List[str] = []
        if ls:
            tags.append("[⚠ 需电平转换/分压]")
            redlines.append(f"`{pin}({fn})` 必须经过电平转换或分压电路再接入！")
        elif sig_v > 3.6:
            tags.append("[⚠ 5V FT 禁内部上下拉]")
            redlines.append(f"`{pin}({fn})` 直连 {sig_v}V 信号：仅限 FT 脚且必须关闭内部上下拉（`pull=NONE`）。")
        if pin in JTAG_DEFAULT_PINS:
            tags.append("[⚠ JTAG默认脚:已关JTAG留SWD]")
        if pin == "PC13":
            if mode in ("IPU", "IPD", "IN_FLOATING", "AIN"):
                tags.append("[⚠ PC13作输入:已禁用Fault SOS输出]")
            else:
                tags.append("[⚠ PC13灌电流<=3mA, <=2MHz]")
        if pin == "PB5":
            redlines.append("`PB5` **不是 5V 容忍(FT)引脚**，严禁直连任何 5V 信号！")
        if aux:
            tags.append(aux)
        af_mode = f"{af} / {mode}" if af else mode
        lines.append(f"| `{fn}` | **`{pin}`** (Pin {pin_no}) | `{af_mode}` | `{sig_v}V` | {' '.join(tags) or '—'} |")
    lines.append("")

    i2c_buses = design.get("i2c_buses", [])
    if i2c_buses:
        lines.extend(["## 三、 I2C 总线地址与上拉汇总", ""])
        for b in i2c_buses:
            devs = ", ".join(f"{d.get('name')} (`{d.get('addr')}`)" for d in b.get("devices", []))
            pu = b.get("pullups_ohm", [])
            r_eq = (1.0 / sum(1.0 / float(x) for x in pu if float(x) > 0)) if pu else 0.0
            lines.append(f"- **`{b.get('bus')}`** (`{b.get('vdd', 3.3)}V`, {'400kHz' if b.get('fast_mode') else '100kHz'}): 上拉 `{pu}Ω` (等效 `{r_eq:.0f}Ω`) → {devs}")
        lines.append("")

    spi_devs = design.get("spi_devices", [])
    if spi_devs:
        lines.extend(["## 四、 SPI 多从机片选 (CS) 分配", ""])
        for sd in spi_devs:
            lines.append(f"- **`{sd.get('name')}`**: 独立 CS = **`{sd.get('cs_pin')}`**")
        lines.append("")

    reqs = design.get("requirements", [])
    if reqs:
        lines.extend([
            "## 五、 需求逐条追踪矩阵",
            "",
            "| ID | 需求说明 | 源码符号 / 电源轨 |",
            "| :---: | :--- | :--- |",
        ])
        for rq in reqs:
            ref = f"Rail `{rq['rail_name']}`" if rq.get("rail_name") else f"`{rq.get('code_symbol', '')}`"
            lines.append(f"| `{rq.get('id', '')}` | {rq.get('desc', '')} | {ref} |")
        lines.append("")

    lines.extend([
        "## 六、 辅助 BOM 物料清单",
        f"- 主控核心板：`{mcu}`（Blue Pill 或同款核心板） × 1",
    ])
    for item in design.get("bom", []):
        lines.append(f"- {item}")
    lines.extend([
        "- 保护与调试辅料：ST-Link V2 烧录器 × 1、USB-TTL (CH340) × 1、上拉/限流电阻与滤波电容若干、杜邦线若干（功率负载另配独立电源与续流二极管/MOS 驱动）",
        "",
        "## 七、 上电前 4 步万用表安全自检（不测别插电！）",
        "1. **断电蜂鸣档测短路**：`3.3V-GND`、`5V-GND`（及电机 `12V/24V-GND`）确认不长鸣短路。",
        "2. **核查供电电压与极性**：确认接给 MCU `3.3V` 排针的确实是 `3.3V`，正负极未接反。",
        "3. **复查高危引脚**：确认 `PA0–PA7`、`PB0–PB1`、**`PB5`**、`PC13–PC15` 未误接 `5V`。",
        "4. **确认独立电源与共地**：大电流负载电源已隔离且与 MCU `GND` 单点连通。",
        "",
        "## 八、 烧录、开机自检与排错 SOP",
        "- **直接烧录**：ST-Link 接 `PA13(SWDIO) / PA14(SWCLK) / GND / 3.3V`，烧录 **`build/firmware.hex`**；",
        "- **Keil 调试**：直接双击 **`project.uvprojx`**，按 `F7` 编译 / `F8` 下载；",
        "- **一键重核**：双击 **`build_and_verify.bat`** 可重新执行全套审计与编译；",
        "- **串口诊断 (`115200 8N1`)**：上电查看 `[POST]` 报告（主频、复位原因、I2C 扫地址），键入 `?` 查帮助、`i` 扫 I2C、**`0` 紧急安全关断**。",
    ])
    if redlines:
        lines.extend(["", "## 九、 本项目重点防烧板红线"])
        for rl in dict.fromkeys(redlines):
            lines.append(f"- {rl}")

    guide_path = out_dir / "WIRING_AND_FLASH_GUIDE.md"
    guide_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return guide_path


def generate_keil_uvprojx_f407(out_dir: Path, title: str, mcu: str, all_mods: List[str], hse_mhz: int = 8) -> Path:
    """Write a Keil uVision 5 .uvprojx for STM32F407VE/VG/ZE/ZG (Cortex-M4F + FPv4-SP + MicroLib)."""
    safe_title = _xml_escape(title)
    is_1m = any(t in mcu for t in ("VG", "ZG"))
    is_z = "Z" in mcu[9:] if len(mcu) > 9 else False
    dev = ("STM32F407ZG" if is_1m else "STM32F407ZE") if is_z else ("STM32F407VG" if is_1m else "STM32F407VE")
    irom_size = "0x100000" if is_1m else "0x80000"
    bsp_entries = "\n".join(
        f"            <File><FileName>{m}.c</FileName><FileType>1</FileType>"
        f"<FilePath>.\\src\\BSP\\{m}.c</FilePath></File>"
        for m in all_mods
    )
    uvprojx = f"""<?xml version="1.0" encoding="UTF-8" standalone="no" ?>
<Project xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" xsi:noNamespaceSchemaLocation="project_projx.xsd">
  <SchemaVersion>2.1</SchemaVersion>
  <Header>### STM32 Turnkey Designer v9.0 uVision5 Project (STM32F407 Cortex-M4F) ###</Header>
  <Targets>
    <Target>
      <TargetName>{safe_title}</TargetName>
      <ToolsetNumber>0x4</ToolsetNumber>
      <ToolsetName>ARM-ADS</ToolsetName>
      <TargetOption>
        <TargetCommonOption>
          <Device>{dev}</Device>
          <Vendor>STMicroelectronics</Vendor>
          <Cpu>IRAM(0x20000000,0x20000) IROM(0x08000000,{irom_size}) CPUTYPE("Cortex-M4") FPU2 CLOCK({hse_mhz * 1000000})</Cpu>
          <OutputDirectory>.\\build\\</OutputDirectory>
          <OutputName>firmware</OutputName>
          <CreateExecutable>1</CreateExecutable>
          <CreateHexFile>1</CreateHexFile>
        </TargetCommonOption>
        <TargetArmAds>
          <ArmAdsMisc><useUlib>1</useUlib></ArmAdsMisc>
          <Cads>
            <Optim>3</Optim>
            <uC99>1</uC99>
            <uGnu>1</uGnu>
            <VariousControls>
              <Define>STM32F407xx,HSE_VALUE_MHZ={hse_mhz}UL</Define>
              <IncludePath>.\\src\\Core;.\\src\\BSP;.\\src\\App</IncludePath>
            </VariousControls>
          </Cads>
        </TargetArmAds>
        <DebugOption><Driver>STLink\\ST-LINKIII-KEIL_SWO.dll</Driver></DebugOption>
      </TargetOption>
      <Groups>
        <Group>
          <GroupName>Core</GroupName>
          <Files>
            <File><FileName>startup_stm32f407xx.s</FileName><FileType>2</FileType><FilePath>.\\src\\Core\\startup_stm32f407xx.s</FilePath></File>
            <File><FileName>system_stm32f4xx.c</FileName><FileType>1</FileType><FilePath>.\\src\\Core\\system_stm32f4xx.c</FilePath></File>
            <File><FileName>f4_hal_core.c</FileName><FileType>1</FileType><FilePath>.\\src\\Core\\f4_hal_core.c</FilePath></File>
            <File><FileName>main.c</FileName><FileType>1</FileType><FilePath>.\\src\\Core\\main.c</FilePath></File>
          </Files>
        </Group>
        <Group>
          <GroupName>App</GroupName>
          <Files>
            <File><FileName>app_main.c</FileName><FileType>1</FileType><FilePath>.\\src\\App\\app_main.c</FilePath></File>
          </Files>
        </Group>
        <Group>
          <GroupName>BSP</GroupName>
          <Files>
{bsp_entries}
          </Files>
        </Group>
      </Groups>
    </Target>
  </Targets>
</Project>
"""
    proj_path = out_dir / "project.uvprojx"
    proj_path.write_text(uvprojx, encoding="utf-8")
    return proj_path


def scaffold_f407(design_path: Path, design: dict, out_dir: Path, modules_csv: str, title: str,
                  gen_keil_proj: bool = True, gen_guide: bool = True) -> int:
    mcu = str(design.get("mcu", "STM32F407VET6")).upper().strip()
    (out_dir / "src" / "Core").mkdir(parents=True, exist_ok=True)
    (out_dir / "src" / "BSP").mkdir(parents=True, exist_ok=True)
    (out_dir / "src" / "App").mkdir(parents=True, exist_ok=True)

    dst_design = out_dir / "design.json"
    if design_path.resolve() != dst_design.resolve():
        shutil.copy2(design_path, dst_design)

    # 1. Copy F407 core runtime + safety 5-pack + requested bsp_f4_* modules
    for cf in ("stm32f407xx_min.h", "stm32f4xx_hal_compat.h", "f4_hal_core.c",
               "system_stm32f4xx.c", "startup_stm32f407xx.s"):
        shutil.copy2(BSP_LIB_F407_DIR / cf, out_dir / "src" / "Core" / cf)

    req_mods = [m.strip() for m in modules_csv.split(",") if m.strip()]
    all_mods: List[str] = []
    for m in CORE_SAFETY_F407_MODULES + req_mods:
        if m not in all_mods:
            all_mods.append(m)
    for m in all_mods:
        h = BSP_LIB_F407_DIR / f"{m}.h"
        c = BSP_LIB_F407_DIR / f"{m}.c"
        if not h.is_file() or not c.is_file():
            print(f"[ERROR] Unknown F407 BSP module '{m}' (check assets/bsp_lib_f407/MANIFEST_F407.md)")
            return 1
        shutil.copy2(h, out_dir / "src" / "BSP" / f"{m}.h")
        shutil.copy2(c, out_dir / "src" / "BSP" / f"{m}.c")

    # 2. Deterministic board_pins.h
    hse_mhz = int(design.get("clocks", {}).get("hse_mhz", 8) or 8)
    lines = [
        "#ifndef __BOARD_PINS_H",
        "#define __BOARD_PINS_H",
        "",
        '#include "stm32f4xx_hal_compat.h"',
        "",
        f'#define PROJECT_TITLE "{title}"',
        "#ifndef HSE_VALUE_MHZ",
        f"#define HSE_VALUE_MHZ {hse_mhz}UL",
        "#endif",
    ]
    if design.get("ws2812_count"):
        lines.append(f"#define WS2812_LED_COUNT {int(design['ws2812_count'])}U")
    if any(
        str(p.get("pin", "")).upper().strip() == "PC13"
        and str(p.get("mode", "")).upper().strip() in ("IPU", "IPD", "IN_FLOATING", "AIN")
        for p in design.get("pins", [])
    ):
        lines.append("#define BSP_FAULT_DISABLE_PC13_SOS 1U")
    lines.append("")
    used_macros: Set[str] = set()
    for p in design.get("pins", []):
        port, gpin = port_pin_macro(p["pin"])
        fn = sanitize_macro_name(str(p["function"]), used_macros)
        lines.append(f"#define {fn}_PORT {port}")
        lines.append(f"#define {fn}_PIN  {gpin}")
    lines.extend(["", "#define ACTUATOR_SAFE_OFF 0U", "", "#endif /* __BOARD_PINS_H */", ""])
    (out_dir / "src" / "Core" / "board_pins.h").write_text("\n".join(lines), encoding="utf-8")

    # 3. Hardened main.c (Cortex-M4F 168 MHz + FPU + POST + IWDG + HardFault + CLI)
    has_i2c = any("I2C1_SCL" in str(p.get("af", "")).upper() or "I2C1_SCL" in str(p.get("function", "")).upper() for p in design.get("pins", []))
    scan_flag = "1U" if has_i2c else "0U"
    main_c = (
        '#include "stm32f4xx_hal_compat.h"\n'
        '#include "board_pins.h"\n'
        '#include "bsp_f4_systick.h"\n'
        '#include "bsp_f4_watchdog.h"\n'
        '#include "bsp_f4_fault.h"\n'
        '#include "bsp_f4_selftest.h"\n'
        '#include "app_main.h"\n\n'
        "int main(void) {\n"
        "    NVIC_SetPriorityGrouping(5U); /* 2-bit preempt, 2-bit sub */\n"
        "    BSP_SysTick_Init();\n"
        "    BSP_Fault_RegisterSafeOff(App_SafeOff);\n"
        "    App_Init();\n"
        f"    BSP_SelfTest_RunPOST(PROJECT_TITLE, {scan_flag});\n"
        "    BSP_IWDG_Init(2000U);\n"
        "    while (1) {\n"
        "        BSP_IWDG_Feed();\n"
        "        BSP_SelfTest_PollCLI(App_SafeOff);\n"
        "        App_Task(BSP_Millis());\n"
        "    }\n"
        "}\n"
    )
    (out_dir / "src" / "Core" / "main.c").write_text(main_c, encoding="utf-8")

    # 4. app_main.h
    (out_dir / "src" / "App" / "app_main.h").write_text(
        "#ifndef __APP_MAIN_H\n#define __APP_MAIN_H\n\n#include <stdint.h>\n\n"
        "void App_Init(void);\nvoid App_SafeOff(void);\nvoid App_Task(uint32_t now_ms);\n\n"
        "#endif /* __APP_MAIN_H */\n",
        encoding="utf-8",
    )

    # 5. Cross-toolchain templates (PlatformIO + GCC CMakeLists.txt + Keil .uvprojx)
    (out_dir / "platformio.ini").write_text(
        "[env:black_f407ve]\nplatform = ststm32\nboard = black_f407ve\n"
        "framework = stm32cube\nupload_protocol = stlink\nmonitor_speed = 115200\n"
        "build_flags = -DSTM32F407xx -mfpu=fpv4-sp-d16 -mfloat-abi=hard -Isrc/Core -Isrc/BSP -Isrc/App\n",
        encoding="utf-8",
    )
    (out_dir / "CMakeLists.txt").write_text(
        f"cmake_minimum_required(VERSION 3.16)\nproject({title} C ASM)\n"
        "set(CMAKE_C_STANDARD 99)\n"
        "add_compile_options(-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -O2 -Wall)\n"
        f"add_compile_definitions(STM32F407xx HSE_VALUE_MHZ={hse_mhz}UL)\n"
        "file(GLOB_RECURSE SRCS src/*.c)\n"
        "add_executable(firmware.elf ${SRCS})\n"
        "target_include_directories(firmware.elf PRIVATE src/Core src/BSP src/App)\n",
        encoding="utf-8",
    )

    if gen_keil_proj:
        proj_path = generate_keil_uvprojx_f407(out_dir, title, mcu, all_mods, hse_mhz=hse_mhz)
        print(f"[PASS] Generated Keil uVision5 F407 project: {proj_path.name}")
    if gen_guide:
        gp = generate_wiring_guide(design, out_dir, title)
        print(f"[PASS] Generated SSOT wiring guide: {gp.name}")

    check_py = SKILL_ROOT / "scripts" / "stm32_design_check.py"
    (out_dir / "build_and_verify.bat").write_text(
        f'@echo off\r\nchcp 65001 >nul\r\npython "{check_py}" audit --project "%~dp0" --compile\r\npause\r\n',
        encoding="utf-8",
    )
    print(f"[PASS] Scaffolded STM32F407 (Cortex-M4F + FPv4-SP) project at: {out_dir}")
    print(f"[PASS] Included F407 BSP modules: {', '.join(all_mods)}")
    return 0


def scaffold(design_path: Path, out_dir: Path, modules_csv: str, title: str,
             gen_keil_proj: bool = True, gen_guide: bool = True) -> int:
    design = json.loads(design_path.read_text(encoding="utf-8-sig"))

    # Auto-dispatch by MCU: F407 (Cortex-M4F) vs F103C8/CB (Cortex-M3); refuse unsupported!
    mcu = str(design.get("mcu", "STM32F103C8T6")).upper().strip()
    if "STM32F407" in mcu:
        return scaffold_f407(design_path, design, out_dir, modules_csv, title, gen_keil_proj, gen_guide)
    if not ("STM32F103C8" in mcu or "STM32F103CB" in mcu or mcu == "STM32F103"):
        print(
            f"[ERROR] Refusing to scaffold for unsupported MCU '{mcu}'. "
            "Supported native backends: STM32F103C8/CB (Cortex-M3) and STM32F407xx (Cortex-M4F/FPv4-SP)."
        )
        return 1

    (out_dir / "src" / "Core").mkdir(parents=True, exist_ok=True)
    (out_dir / "src" / "BSP").mkdir(parents=True, exist_ok=True)
    (out_dir / "src" / "App").mkdir(parents=True, exist_ok=True)

    # Copy design.json into project root
    dst_design = out_dir / "design.json"
    if design_path.resolve() != dst_design.resolve():
        shutil.copy2(design_path, dst_design)

    # 1. Copy conf + safety core + requested BSP modules
    shutil.copy2(BSP_LIB_DIR / "stm32f10x_conf.h", out_dir / "src" / "Core" / "stm32f10x_conf.h")
    req_mods = [m.strip() for m in modules_csv.split(",") if m.strip()]
    all_mods = []
    for m in CORE_SAFETY_MODULES + req_mods:
        if m not in all_mods:
            all_mods.append(m)
    for m in all_mods:
        h = BSP_LIB_DIR / f"{m}.h"
        c = BSP_LIB_DIR / f"{m}.c"
        if not h.is_file() or not c.is_file():
            print(f"[ERROR] Unknown BSP module '{m}' (check assets/bsp_lib/MANIFEST.md)")
            return 1
        shutil.copy2(h, out_dir / "src" / "BSP" / f"{m}.h")
        shutil.copy2(c, out_dir / "src" / "BSP" / f"{m}.c")

    # 2. Deterministic board_pins.h from design.json
    lines = [
        "#ifndef __BOARD_PINS_H",
        "#define __BOARD_PINS_H",
        "",
        '#include "stm32f10x.h"',
        "",
        f'#define PROJECT_TITLE "{title}"',
    ]
    if design.get("ws2812_count"):
        lines.append(f"#define WS2812_LED_COUNT {int(design['ws2812_count'])}U")
    # Protect PC13 if user wired it as an input (button/sensor) so HardFault never drives it HIGH
    if any(
        str(p.get("pin", "")).upper().strip() == "PC13"
        and str(p.get("mode", "")).upper().strip() in ("IPU", "IPD", "IN_FLOATING", "AIN")
        for p in design.get("pins", [])
    ):
        lines.append("#define BSP_FAULT_DISABLE_PC13_SOS 1U")
    lines.append("")
    used_macros: Set[str] = set()
    for p in design.get("pins", []):
        port, gpin = port_pin_macro(p["pin"])
        fn = sanitize_macro_name(str(p["function"]), used_macros)
        lines.append(f"#define {fn}_PORT {port}")
        lines.append(f"#define {fn}_PIN  {gpin}")
    lines.extend([
        "",
        "#define ACTUATOR_SAFE_OFF 0U",
        "",
        "#endif /* __BOARD_PINS_H */",
        "",
    ])
    (out_dir / "src" / "Core" / "board_pins.h").write_text("\n".join(lines), encoding="utf-8")

    # 3. Hardened main.c (SysTick + HardFault safe-off + POST + IWDG 2s + CLI)
    has_i2c = any("I2C1_SCL" in str(p.get("af", "")).upper() or "I2C1_SCL" in str(p.get("function", "")).upper() for p in design.get("pins", []))
    scan_flag = "1U" if has_i2c else "0U"
    main_c = (
        '#include "stm32f10x.h"\n'
        '#include "board_pins.h"\n'
        '#include "bsp_systick.h"\n'
        '#include "bsp_watchdog.h"\n'
        '#include "bsp_fault.h"\n'
        '#include "bsp_selftest.h"\n'
        '#include "app_main.h"\n\n'
        "int main(void) {\n"
        "    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);\n"
        "    BSP_SysTick_Init();\n"
        "    BSP_Fault_RegisterSafeOff(App_SafeOff);\n"
        "    App_Init();\n"
        f"    BSP_SelfTest_RunPOST(PROJECT_TITLE, {scan_flag});\n"
        "    BSP_IWDG_Init(2000U);\n"
        "    while (1) {\n"
        "        BSP_IWDG_Feed();\n"
        "        BSP_SelfTest_PollCLI(App_SafeOff);\n"
        "        App_Task(BSP_Millis());\n"
        "    }\n"
        "}\n"
    )
    (out_dir / "src" / "Core" / "main.c").write_text(main_c, encoding="utf-8")

    # 4. app_main.h contract
    app_h = (
        "#ifndef __APP_MAIN_H\n"
        "#define __APP_MAIN_H\n\n"
        "#include <stdint.h>\n\n"
        "void App_Init(void);\n"
        "void App_SafeOff(void);\n"
        "void App_Task(uint32_t now_ms);\n\n"
        "#endif /* __APP_MAIN_H */\n"
    )
    (out_dir / "src" / "App" / "app_main.h").write_text(app_h, encoding="utf-8")

    # 5. platformio.ini metadata (matches StdPeriph / SPL codebase)
    (out_dir / "platformio.ini").write_text(
        "[env:bluepill_f103c8]\nplatform = ststm32\nboard = bluepill_f103c8\n"
        "framework = spl\nupload_protocol = stlink\nmonitor_speed = 115200\n"
        "build_flags = -DSTM32F10X_MD -DUSE_STDPERIPH_DRIVER -Isrc/Core -Isrc/BSP -Isrc/App\n",
        encoding="utf-8",
    )

    # 6. Optional Keil uVision 5 project file
    if gen_keil_proj:
        proj_path = generate_keil_uvprojx(out_dir, title, all_mods)
        print(f"[PASS] Generated Keil uVision5 project: {proj_path.name}")

    # 7. Deterministic SSOT WIRING_AND_FLASH_GUIDE.md
    if gen_guide:
        gp = generate_wiring_guide(design, out_dir, title)
        print(f"[PASS] Generated SSOT wiring guide: {gp.name}")

    # 8. One-click build_and_verify.bat for Windows user convenience
    check_py = SKILL_ROOT / "scripts" / "stm32_design_check.py"
    bat = (
        "@echo off\r\n"
        "chcp 65001 >nul\r\n"
        f'python "{check_py}" audit --project "%~dp0" --compile\r\n'
        "pause\r\n"
    )
    (out_dir / "build_and_verify.bat").write_text(bat, encoding="utf-8")

    print(f"[PASS] Scaffolded hardened project at: {out_dir}")
    print(f"[PASS] Included BSP modules: {', '.join(all_mods)}")
    print("[NEXT] Write real src/App/app_main.c implementing App_Init/App_SafeOff/App_Task and WIRING_AND_FLASH_GUIDE.md, then run audit --compile.")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="STM32 Dual-Backend Turnkey Project Scaffolder v9.0")
    parser.add_argument("--design", required=True, help="Path to validated design.json")
    parser.add_argument("--out", required=True, help="Output project directory")
    parser.add_argument("--modules", default="", help="Comma-separated BSP module names from MANIFEST.md")
    parser.add_argument("--name", default="STM32_TURNKEY_APP", help="ASCII project banner name for POST")
    parser.add_argument("--no-keil-proj", action="store_true", help="Skip generating project.uvprojx")
    parser.add_argument("--no-guide", action="store_true", help="Skip auto-generating WIRING_AND_FLASH_GUIDE.md")
    args = parser.parse_args()
    return scaffold(Path(args.design), Path(args.out), args.modules, args.name,
                    gen_keil_proj=not args.no_keil_proj, gen_guide=not args.no_guide)


if __name__ == "__main__":
    sys.exit(main())
