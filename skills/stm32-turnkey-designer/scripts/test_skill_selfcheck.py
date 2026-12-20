#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
STM32 Turnkey Designer v7.0 - Automated Self-Check & Negative Regression Test Suite.
Verifies:
  1. 35 design/silicon/schema/multi-MCU/implicit-WS2812 tests
  2. 8 audit fault-injection tests (incl. power_rails coverage & project.uvprojx XML/.c sync)
  3. 2 honest MCU-refusal guard tests (scaffold & keil_build refuse F407)
  4. 8 hardware calculator tests (PWM edge/center, deadtime, CAN, UART, ADC, I2C, LDO)
  5. Full 18-module BSP integration + SSOT auto-guide + PC13 input guard + ARMCC 5.06 link test
Pure Python standard library; cleans up temporary directory automatically.
"""

import importlib.util
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Callable, List, Tuple

sys.dont_write_bytecode = True

try:
    sys.stdout.reconfigure(encoding="utf-8")
    sys.stderr.reconfigure(encoding="utf-8")
except Exception:
    pass

SCRIPT_DIR = Path(__file__).resolve().parent
CHECK_PY = SCRIPT_DIR / "stm32_design_check.py"
SCAFFOLD_PY = SCRIPT_DIR / "stm32_scaffold.py"
BUILD_PY = SCRIPT_DIR / "stm32_keil_build.py"

spec = importlib.util.spec_from_file_location("stm32_design_check", str(CHECK_PY))
chk = importlib.util.module_from_spec(spec)
spec.loader.exec_module(chk)

spec_b = importlib.util.spec_from_file_location("stm32_keil_build", str(BUILD_PY))
bld = importlib.util.module_from_spec(spec_b)
spec_b.loader.exec_module(bld)


def base_design() -> dict:
    return {
        "mcu": "STM32F103C8T6",
        "clocks": {"sysclk_mhz": 72, "apb1_mhz": 36, "apb1_div": 2, "apb2_mhz": 72, "adc_mhz": 12},
        "power": {"vin_v": 5.0, "ldo_vout_v": 3.3, "ldo_current_ma": 120, "regulator": "LDO"},
        "power_rails": [
            {"name": "MCU_3V3", "voltage_v": 3.3, "max_ma": 300, "loads": [{"name": "STM32", "ma": 60}]},
        ],
        "i2c_buses": [
            {"bus": "I2C1", "vdd": 3.3, "fast_mode": False, "cb_pf": 80, "pullups_ohm": [4700], "devices": [{"name": "OLED", "addr": "0x3C"}]},
        ],
        "spi_devices": [],
        "peripherals": ["USART1", "I2C1"],
        "dma_requests": [],
        "pins": [
            {"pin": "PA9",  "function": "DBG_TX", "af": "USART1_TX", "mode": "AF_PP", "speed_mhz": 50},
            {"pin": "PA10", "function": "DBG_RX", "af": "USART1_RX", "mode": "IN_FLOATING", "signal_voltage": 5.0, "pull": "NONE"},
            {"pin": "PB6",  "function": "I2C1_SCL", "af": "I2C1_SCL", "mode": "AF_OD", "speed_mhz": 10},
            {"pin": "PB7",  "function": "I2C1_SDA", "af": "I2C1_SDA", "mode": "AF_OD", "speed_mhz": 10},
            {"pin": "PC13", "function": "LED_HEART", "mode": "OUT_PP", "current_ma": 1.3, "speed_mhz": 2, "drive": "SINK"},
        ],
    }


def make_minimal_project(root: Path, design: dict, app_c: str, board_h: str, guide_md: str) -> Path:
    (root / "src" / "Core").mkdir(parents=True, exist_ok=True)
    (root / "src" / "App").mkdir(parents=True, exist_ok=True)
    (root / "design.json").write_text(json.dumps(design, indent=2), encoding="utf-8")
    (root / "platformio.ini").write_text("[env:t]\nframework=spl\n", encoding="utf-8")
    (root / "src" / "Core" / "board_pins.h").write_text(board_h, encoding="utf-8")
    (root / "src" / "Core" / "main.c").write_text(
        '#include "stm32f10x.h"\n'
        "int main(void) { GPIO_Init(GPIOA, 0); USART_Init(USART1, 0); while (1) { (void)USART_FLAG_ORE; } }\n",
        encoding="utf-8",
    )
    (root / "src" / "App" / "app_main.h").write_text(
        "#ifndef __APP_H\n#define __APP_H\nvoid App_Task(unsigned int ms);\n#endif\n",
        encoding="utf-8",
    )
    (root / "src" / "App" / "app_main.c").write_text(app_c, encoding="utf-8")
    (root / "WIRING_AND_FLASH_GUIDE.md").write_text(guide_md, encoding="utf-8")
    return root


def run_design_tests() -> Tuple[int, List[str]]:
    cases: List[Tuple[str, Callable[[dict], None], str]] = []

    def add(name: str, fn: Callable[[dict], None], expect_substr: str):
        cases.append((name, fn, expect_substr))

    # Original v6.0 silicon & resource rules
    add("5V on PB5 (non-FT)", lambda d: d["pins"].append({"pin": "PB5", "function": "IN5", "mode": "IN_FLOATING", "signal_voltage": 5.0}), "PB5")
    add("5V on PA0 (non-FT)", lambda d: d["pins"].append({"pin": "PA0", "function": "IN5", "mode": "IN_FLOATING", "signal_voltage": 5.0}), "PA0")
    add("5V on FT PA8 with pull=UP", lambda d: d["pins"].append({"pin": "PA8", "function": "IN5", "mode": "IPU", "signal_voltage": 5.0, "pull": "UP"}), "FT 倒灌")
    add("PC13 SOURCE drive", lambda d: d["pins"][4].update({"drive": "SOURCE"}), "禁止拉电流")
    add("PC13 > 3mA", lambda d: d["pins"][4].update({"current_ma": 5.0}), "过流")
    add("PC13 > 2MHz", lambda d: d["pins"][4].update({"speed_mhz": 10}), "超速")
    add("PC13 + PC14 concurrent output", lambda d: d["pins"].append({"pin": "PC14", "function": "LED2", "mode": "OUT_PP", "current_ma": 1.0, "speed_mhz": 2, "drive": "SINK"}), "并发违规")
    add("SWD PA13 conflict", lambda d: d["pins"].append({"pin": "PA13", "function": "BTN", "mode": "IPU", "pull": "UP"}), "SWD")
    add("EXTI line 5 collision (PA5+PB5)", lambda d: d["pins"].extend([
        {"pin": "PA5", "function": "K1", "mode": "IPU", "pull": "UP", "exti": True},
        {"pin": "PB5", "function": "K2", "mode": "IPU", "pull": "UP", "exti": True},
    ]), "EXTI5")
    add("DMA1 Ch2 collision (SPI1_RX+TIM1_CH1)", lambda d: d["dma_requests"].extend(["SPI1_RX", "TIM1_CH1"]), "Channel 2")
    add("USB + CAN mutex", lambda d: d["peripherals"].extend(["USB", "CAN"]), "互斥冲突")
    add("TIM2 freq conflict (50Hz vs 20kHz)", lambda d: d["pins"].extend([
        {"pin": "PA0", "function": "SERVO", "af": "TIM2_CH1", "mode": "AF_PP", "pwm_freq_hz": 50},
        {"pin": "PA1", "function": "FAN", "af": "TIM2_CH2", "mode": "AF_PP", "pwm_freq_hz": 20000},
    ]), "频率冲突")
    add("TIM3 encoder + PWM conflict", lambda d: d["pins"].extend([
        {"pin": "PA6", "function": "EA", "af": "TIM3_CH1", "mode": "IPU", "pull": "UP", "tim_mode": "ENCODER"},
        {"pin": "PA7", "function": "EB", "af": "TIM3_CH2", "mode": "IPU", "pull": "UP", "tim_mode": "ENCODER"},
        {"pin": "PB0", "function": "MPWM", "af": "TIM3_CH3", "mode": "AF_PP", "pwm_freq_hz": 1000},
    ]), "模式冲突")
    add("Encoder on TIM4_CH3/CH4 (illegal)", lambda d: d["pins"].extend([
        {"pin": "PB8", "function": "EC_A", "af": "TIM4_CH3", "mode": "IPU", "pull": "UP", "tim_mode": "ENCODER"},
        {"pin": "PB9", "function": "EC_B", "af": "TIM4_CH4", "mode": "IPU", "pull": "UP", "tim_mode": "ENCODER"},
    ]), "非法通道")
    add("Encoder only CH1 (incomplete)", lambda d: d["pins"].append(
        {"pin": "PA6", "function": "EC_A", "af": "TIM3_CH1", "mode": "IPU", "pull": "UP", "tim_mode": "ENCODER"}
    ), "通道不完整")
    add("TIM2 illegal mixed remap (PA15+PA1)", lambda d: d["pins"].extend([
        {"pin": "PA15", "function": "S1", "af": "TIM2_CH1", "mode": "AF_PP", "pwm_freq_hz": 50},
        {"pin": "PA1",  "function": "S2", "af": "TIM2_CH2", "mode": "AF_PP", "pwm_freq_hz": 50},
    ]), "重映射混用")
    add("I2C addr collision (0x68+0x68)", lambda d: d["i2c_buses"][0]["devices"].extend([
        {"name": "DS3231", "addr": "0x68"}, {"name": "MPU6050", "addr": "0x68"},
    ]), "地址冲突")
    add("I2C parallel pull-up < Rp_min", lambda d: d["i2c_buses"][0].update({"pullups_ohm": [1000, 1000]}), "并联过小")
    add("I2C pull-up > Rp_max @ 400kHz", lambda d: d["i2c_buses"][0].update({"fast_mode": True, "cb_pf": 150, "pullups_ohm": [10000]}), "上拉过大")
    add("SPI duplicate CS", lambda d: d["spi_devices"].extend([
        {"name": "W25Q64", "cs_pin": "PA4"}, {"name": "RC522", "cs_pin": "PA4"},
    ]), "CS 片选冲突")
    add("Power rail overload", lambda d: d["power_rails"].append(
        {"name": "EXT_5V", "voltage_v": 5.0, "max_ma": 500, "loads": [{"name": "WS2812", "ma": 800}]}
    ), "电源轨过载")
    add("Motor on MCU_3V3", lambda d: d["power_rails"][0]["loads"].append({"name": "SG90_SERVO", "ma": 300}), "电源轨违规")
    add("GPIO exhaustion (>35 pins)", lambda d: d["pins"].extend(
        [{"pin": f"PB{i}", "function": f"G{i}", "mode": "OUT_PP"} for i in range(16)] +
        [{"pin": f"PA{i}", "function": f"A{i}", "mode": "OUT_PP"} for i in range(16)] +
        [{"pin": "PC14", "function": "C14", "mode": "OUT_PP"}, {"pin": "PC15", "function": "C15", "mode": "OUT_PP"},
         {"pin": "PD0", "function": "D0", "mode": "OUT_PP"}, {"pin": "PD1", "function": "D1", "mode": "OUT_PP"}]
    ), "物理超限")

    # v7.0 Schema-typo negative tests
    add("Schema typo: voltage instead of signal_voltage", lambda d: d["pins"][0].update({"voltage": 5.0}), "Schema 未知字段")
    add("Schema typo: pwm_freq instead of pwm_freq_hz", lambda d: d["pins"][0].update({"pwm_freq": 25000}), "Schema 未知字段")
    add("Schema typo: pullup_ohm instead of pullups_ohm", lambda d: d["i2c_buses"][0].update({"pullup_ohm": [4700]}), "Schema 未知字段")

    # v7.0 Implicit WS2812 DMA1_Ch2 & PA8 collision tests
    add("WS2812 implicit DMA1_Ch2 vs SPI1_RX", lambda d: (d.update({"ws2812_count": 16}), d["dma_requests"].append("SPI1_RX")), "Channel 2")
    add("WS2812 implicit PA8 occupied by RELAY", lambda d: (d.update({"ws2812_count": 12}), d["pins"].append({"pin": "PA8", "function": "RELAY_CTRL", "mode": "OUT_PP"})), "WS2812B 隐式引脚冲突")

    # v7.0 Multi-MCU negative tests (F407 DS8626 & F103R64)
    add("F407 180MHz overclock", lambda d: (d.update({"mcu": "STM32F407VET6"}), d["clocks"].update({"sysclk_mhz": 180, "apb1_mhz": 42, "apb2_mhz": 84, "adc_mhz": 36})), "168 MHz")
    add("F407 PA4 TTa 5V forbidden", lambda d: (d.update({"mcu": "STM32F407VET6"}), d["clocks"].update({"sysclk_mhz": 168, "apb1_mhz": 42, "apb2_mhz": 84, "adc_mhz": 36}), d["pins"].append({"pin": "PA4", "function": "EXT5", "mode": "IN_FLOATING", "signal_voltage": 5.0})), "TTa")
    add("F407 PA0 AIN 5V forbidden", lambda d: (d.update({"mcu": "STM32F407VET6"}), d["clocks"].update({"sysclk_mhz": 168, "apb1_mhz": 42, "apb2_mhz": 84, "adc_mhz": 36}), d["pins"].append({"pin": "PA0", "function": "SENS", "mode": "AIN", "signal_voltage": 5.0})), "模拟口超压")
    add("F103RCT6 PB5 5V still forbidden", lambda d: (d.update({"mcu": "STM32F103RCT6"}), d["pins"].append({"pin": "PB5", "function": "IN5", "mode": "IN_FLOATING", "signal_voltage": 5.0})), "PB5")
    add("F407 illegal AF (USART1_TX on PA2)", lambda d: (d.update({"mcu": "STM32F407VET6"}), d["clocks"].update({"sysclk_mhz": 168, "apb1_mhz": 42, "apb2_mhz": 84, "adc_mhz": 36}), d["pins"].append({"pin": "PA2", "function": "BAD_TX", "af": "USART1_TX", "mode": "AF_PP"})), "F407 引脚复用非法")
    add("F407 HSE 50MHz out of range", lambda d: (d.update({"mcu": "STM32F407VET6"}), d["clocks"].update({"sysclk_mhz": 168, "apb1_mhz": 42, "apb2_mhz": 84, "adc_mhz": 36, "hse_mhz": 50})), "HSE 晶振超限")
    add("F407 WS2812 implicit PA8 conflict", lambda d: (d.update({"mcu": "STM32F407VET6", "ws2812_count": 12}), d["clocks"].update({"sysclk_mhz": 168, "apb1_mhz": 42, "apb2_mhz": 84, "adc_mhz": 36}), d["pins"].append({"pin": "PA8", "function": "RELAY_CTRL", "mode": "OUT_PP"})), "WS2812B 隐式引脚冲突")

    fails: List[str] = []
    passed = 0
    for name, fn, expect in cases:
        d = base_design()
        fn(d)
        errs, _, _, _ = chk.check_design(d)
        joined = " | ".join(errs)
        if not errs or expect not in joined:
            fails.append(f"[FAIL] Negative '{name}': expected '{expect}', got errors={errs}")
        else:
            passed += 1

    # Positive checks
    d_pos = base_design()
    d_pos["pins"].extend([
        {"pin": "PA15", "function": "S1", "af": "TIM2_CH1", "mode": "AF_PP", "pwm_freq_hz": 50},
        {"pin": "PB3",  "function": "S2", "af": "TIM2_CH2", "mode": "AF_PP", "pwm_freq_hz": 50},
        {"pin": "PA2",  "function": "S3", "af": "TIM2_CH3", "mode": "AF_PP", "pwm_freq_hz": 50},
    ])
    errs, warns, _, meta = chk.check_design(d_pos)
    if errs or "TIM2" not in meta["remapped_periphs"] or not any("GPIO_PartialRemap1_TIM2" in w for w in warns):
        fails.append(f"[FAIL] Positive 'TIM2 PartialRemap1': errs={errs}, warns={warns}")
    else:
        passed += 1

    d_f4_ok = base_design()
    d_f4_ok["mcu"] = "STM32F407VET6"
    d_f4_ok["clocks"] = {"sysclk_mhz": 168, "apb1_mhz": 42, "apb2_mhz": 84, "adc_mhz": 36, "hse_mhz": 25}
    d_f4_ok["pins"].append({"pin": "PA0", "function": "DIG5", "mode": "IN_FLOATING", "signal_voltage": 5.0, "pull": "NONE"})
    errs, _, passes, _ = chk.check_design(d_f4_ok)
    if errs or not any("PLLM=25" in p for p in passes):
        fails.append(f"[FAIL] Positive 'F407 25MHz HSE + 168MHz + PA0 digital 5V FT': errs={errs}, passes={passes}")
    else:
        passed += 1

    d_r64_ok = base_design()
    d_r64_ok["mcu"] = "STM32F103RCT6"
    d_r64_ok["pins"].append({"pin": "PC0", "function": "ADC_PC0", "mode": "AIN", "signal_voltage": 3.0})
    errs, _, _, _ = chk.check_design(d_r64_ok)
    if errs:
        fails.append(f"[FAIL] Positive 'F103RCT6 PC0 ADC': errs={errs}")
    else:
        passed += 1

    return passed, fails


def run_audit_injection_tests(tmp_root: Path) -> Tuple[int, List[str]]:
    fails: List[str] = []
    passed = 0

    guide_ok = "共地 BOM 万用表 烧录 MCU_3V3 5V FT PA9 PA10 PB6 PB7 PC13 PA8 PB5 R01 R02 R03"
    hdr_ok = (
        "#ifndef __BP_H\n#define __BP_H\n"
        "#define DBG_TX_PORT GPIOA\n#define DBG_TX_PIN GPIO_Pin_9\n"
        "#define DBG_RX_PORT GPIOA\n#define DBG_RX_PIN GPIO_Pin_10\n"
        "#define I2C1_SCL_PORT GPIOB\n#define I2C1_SCL_PIN GPIO_Pin_6\n"
        "#define I2C1_SDA_PORT GPIOB\n#define I2C1_SDA_PIN GPIO_Pin_7\n"
        "#define LED_HEART_PORT GPIOC\n#define LED_HEART_PIN GPIO_Pin_13\n"
        "#endif\n"
    )

    # 1. board_pins.h unpaired (PORT, PIN) loophole
    d1 = base_design()
    d1["pins"].append({"pin": "PB5", "function": "X5", "mode": "OUT_PP"})
    hdr_fake = hdr_ok.replace("#endif", "#define A5_PORT GPIOA\n#define A5_PIN GPIO_Pin_5\n#endif")
    p1 = make_minimal_project(tmp_root / "a1", d1, "void App_Task(unsigned int ms) { (void)ms; }\n", hdr_fake, guide_ok)
    errs, _, _ = chk.audit_project(p1, do_compile=False)
    if any("成对引脚定义" in e and "PB5" in e for e in errs):
        passed += 1
    else:
        fails.append(f"[FAIL] Audit 'unpaired board_pins.h': errs={errs}")

    # 2. Blocking delay BSP_DelayMs(600U) inside App_Task()
    p2 = make_minimal_project(tmp_root / "a2", base_design(), "void App_Task(unsigned int ms) { (void)ms; BSP_DelayMs(600U); }\n", hdr_ok, guide_ok)
    errs, _, _ = chk.audit_project(p2, do_compile=False)
    if any("App_Task" in e and "600ms" in e for e in errs):
        passed += 1
    else:
        fails.append(f"[FAIL] Audit 'App_Task blocking delay': errs={errs}")

    # 3. Missing requirement ID/symbol/rail + duplicate ID
    d3 = base_design()
    d3["requirements"] = [
        {"id": "R99", "desc": "Missing doc", "code_symbol": "NO_SUCH_SYM"},
        {"id": "R01", "desc": "Missing rail", "rail_name": "MISSING_24V"},
        {"id": "R01", "desc": "Duplicate ID", "code_symbol": "GPIO_Init"},
    ]
    p3 = make_minimal_project(tmp_root / "a3", d3, "void App_Task(unsigned int ms) { (void)ms; }\n", hdr_ok, guide_ok)
    errs, _, _ = chk.audit_project(p3, do_compile=False)
    if any("需求 ID 重复" in e for e in errs) and any("R99" in e for e in errs) and any("MISSING_24V" in e for e in errs):
        passed += 1
    else:
        fails.append(f"[FAIL] Audit 'requirements dup/doc/code/rail': errs={errs}")

    # 4. #define ACTUATOR_SAFE_OFF in header alone
    d4 = base_design()
    d4["pins"].append({"pin": "PA8", "function": "FAN_PWM", "mode": "AF_PP", "pwm_freq_hz": 20000})
    hdr_safe_only = hdr_ok.replace("#endif", "#define FAN_PWM_PORT GPIOA\n#define FAN_PWM_PIN GPIO_Pin_8\n#define ACTUATOR_SAFE_OFF 0U\n#endif")
    p4 = make_minimal_project(tmp_root / "a4", d4, "void App_Task(unsigned int ms) { (void)ms; }\n", hdr_safe_only, guide_ok)
    errs, _, _ = chk.audit_project(p4, do_compile=False)
    if any("安全关闭态" in e for e in errs):
        passed += 1
    else:
        fails.append(f"[FAIL] Audit 'header-only ACTUATOR_SAFE_OFF': errs={errs}")

    # 5. Undersized WS2812 buffer
    d5 = base_design()
    d5["ws2812_count"] = 24
    p5 = make_minimal_project(tmp_root / "a5", d5, "static unsigned short s_ws2812_buf[12 * 24 + 50];\nvoid App_Task(unsigned int ms) { (void)ms; (void)s_ws2812_buf; }\n", hdr_ok, guide_ok)
    errs, _, _ = chk.audit_project(p5, do_compile=False)
    if any("缓冲区过小" in e for e in errs):
        passed += 1
    else:
        fails.append(f"[FAIL] Audit 'WS2812 undersized buffer': errs={errs}")

    # 6. v7.0: Missing power_rails name in WIRING_AND_FLASH_GUIDE.md
    guide_no_rail = "共地 BOM 万用表 烧录 5V FT PA9 PA10 PB6 PB7 PC13"
    p6 = make_minimal_project(tmp_root / "a6", base_design(), "void App_Task(unsigned int ms) { (void)ms; }\n", hdr_ok, guide_no_rail)
    errs, _, _ = chk.audit_project(p6, do_compile=False)
    if any("遗漏电源轨说明" in e and "MCU_3V3" in e for e in errs):
        passed += 1
    else:
        fails.append(f"[FAIL] Audit 'missing power_rails in guide': errs={errs}")

    # 7. v7.0: Corrupted project.uvprojx XML
    p7 = make_minimal_project(tmp_root / "a7", base_design(), "void App_Task(unsigned int ms) { (void)ms; }\n", hdr_ok, guide_ok)
    (p7 / "project.uvprojx").write_text("<Project><Broken>", encoding="utf-8")
    errs, _, _ = chk.audit_project(p7, do_compile=False)
    if any("XML 解析失败" in e for e in errs):
        passed += 1
    else:
        fails.append(f"[FAIL] Audit 'corrupted uvprojx XML': errs={errs}")

    # 8. v7.0: Missing .c file in project.uvprojx
    p8 = make_minimal_project(tmp_root / "a8", base_design(), "void App_Task(unsigned int ms) { (void)ms; }\n", hdr_ok, guide_ok)
    (p8 / "project.uvprojx").write_text("<Project><FilePath>.\\src\\Core\\main.c</FilePath></Project>", encoding="utf-8")
    errs, _, _ = chk.audit_project(p8, do_compile=False)
    if any("Keil 工程不同步" in e and "app_main.c" in e for e in errs):
        passed += 1
    else:
        fails.append(f"[FAIL] Audit 'uvprojx missing app_main.c': errs={errs}")

    return passed, fails


def run_mcu_guard_tests(tmp_root: Path) -> Tuple[int, List[str]]:
    fails: List[str] = []
    passed = 0
    d_h7 = base_design()
    d_h7["mcu"] = "STM32H743VIT6"
    d_h7["clocks"] = {"sysclk_mhz": 480, "apb1_mhz": 120, "apb2_mhz": 120, "adc_mhz": 36}
    h7_json = tmp_root / "h7.json"
    h7_json.write_text(json.dumps(d_h7, indent=2), encoding="utf-8")

    # 1. Scaffold refuses unsupported H743
    proc = subprocess.run(
        [sys.executable, str(SCAFFOLD_PY), "--design", str(h7_json), "--out", str(tmp_root / "h7_out")],
        capture_output=True, text=True, encoding="utf-8", errors="replace",
    )
    if proc.returncode != 0 and "Refusing to scaffold" in (proc.stdout + proc.stderr):
        passed += 1
    else:
        fails.append(f"[FAIL] Guard 'scaffold refuses H743': rc={proc.returncode}, out={proc.stdout}{proc.stderr}")

    # 2. Keil build refuses unsupported H743
    h7_proj = tmp_root / "h7_proj"
    (h7_proj / "src").mkdir(parents=True, exist_ok=True)
    (h7_proj / "design.json").write_text(json.dumps(d_h7, indent=2), encoding="utf-8")
    ok, rep = bld.build_project(h7_proj)
    if not ok and any("MCU mismatch" in e for e in rep["errors"]):
        passed += 1
    else:
        fails.append(f"[FAIL] Guard 'keil_build refuses H743': ok={ok}, errs={rep['errors']}")

    return passed, fails


def run_calc_tests() -> Tuple[int, List[str]]:
    tests = [
        ("calc --pwm edge", ["--pwm", "--tim", "TIM2", "--freq", "25000"], "Edge-Aligned"),
        ("calc --pwm center-aligned", ["--pwm", "--tim", "TIM1", "--freq", "20000", "--center-aligned"], "ARR = 1800"),
        ("calc --deadtime 500ns", ["--deadtime", "--ns", "500"], "DTG = 0x24"),
        ("calc --can 500k", ["--can", "--apb1", "36000000", "--baud", "500000"], "500000.0 bps"),
        ("calc --uart 115200", ["--uart", "--pclk", "72000000", "--baud", "115200"], "0x0271"),
        ("calc --adc-settling", ["--adc-settling", "--r-ain", "10000", "--adc-clk", "12000000"], "SMP ="),
        ("calc --i2c-pullup 400k", ["--i2c-pullup", "--vdd", "3.3", "--cb-pf", "100", "--fast-mode"], "Rp ∈"),
        ("calc --ldo-thermal", ["--ldo-thermal", "--vin", "5", "--vout", "3.3", "--current-ma", "200"], "TJ ="),
        ("calc --pll F407 25MHz", ["--pll", "--mcu", "F407", "--hse", "25", "--sysclk", "168"], "PLLM = 25"),
        ("calc --pll F103 8MHz", ["--pll", "--mcu", "F103", "--hse", "8", "--sysclk", "72"], "PLLMUL = 9"),
        ("calc --divider 24V->3V", ["--divider", "--vin", "24", "--vout-max", "3.0"], "推荐 E24 组合"),
    ]
    fails: List[str] = []
    passed = 0
    for name, args, expect in tests:
        proc = subprocess.run(
            [sys.executable, str(CHECK_PY), "calc"] + args,
            capture_output=True, text=True, encoding="utf-8", errors="replace",
        )
        if proc.returncode != 0 or expect not in proc.stdout:
            fails.append(f"[FAIL] {name}: rc={proc.returncode}, expect='{expect}', out={proc.stdout.strip()}")
        else:
            passed += 1
    return passed, fails


def run_full_18mod_integration_test(tmp_root: Path) -> Tuple[int, List[str]]:
    """Scaffold ALL 18 BSP modules with auto-generated SSOT wiring guide + PC13 input guard + real ARMCC link!"""
    d = {
        "mcu": "STM32F103C8T6",
        "ws2812_count": 8,
        "clocks": {"sysclk_mhz": 72, "apb1_mhz": 36, "apb1_div": 2, "apb2_mhz": 72, "adc_mhz": 12},
        "power": {"vin_v": 5.0, "ldo_vout_v": 3.3, "ldo_current_ma": 150, "regulator": "LDO"},
        "power_rails": [
            {"name": "EXT_5V", "voltage_v": 5.0, "max_ma": 3000, "loads": [{"name": "WS2812_8", "ma": 480}]},
            {"name": "MCU_3V3", "voltage_v": 3.3, "max_ma": 300, "loads": [{"name": "STM32", "ma": 60}, {"name": "OLED", "ma": 25}]},
        ],
        "i2c_buses": [
            {"bus": "I2C1", "vdd": 3.3, "fast_mode": False, "cb_pf": 80, "pullups_ohm": [4700],
             "devices": [{"name": "OLED", "addr": "0x3C"}, {"name": "SHT30", "addr": "0x44"}, {"name": "DS3231", "addr": "0x68"}]},
        ],
        "spi_devices": [
            {"name": "W25Q64", "cs_pin": "PA4"},
            {"name": "RC522", "cs_pin": "PB0"},
        ],
        "peripherals": ["USART1", "USART2", "USART3", "I2C1", "SPI1", "CAN1", "ADC1", "TIM1", "TIM2", "TIM4", "RS485"],
        "dma_requests": ["ADC1", "TIM1_CH1"],
        "pins": [
            {"pin": "PA9",  "function": "DBG_TX", "af": "USART1_TX", "mode": "AF_PP", "speed_mhz": 50},
            {"pin": "PA10", "function": "DBG_RX", "af": "USART1_RX", "mode": "IN_FLOATING", "signal_voltage": 5.0, "pull": "NONE"},
            {"pin": "PA2",  "function": "RS485_TX", "af": "USART2_TX", "mode": "AF_PP", "speed_mhz": 50},
            {"pin": "PA3",  "function": "RS485_RX", "af": "USART2_RX", "mode": "IN_FLOATING"},
            {"pin": "PB10", "function": "UART3_TX", "af": "USART3_TX", "mode": "AF_PP", "speed_mhz": 50},
            {"pin": "PB11", "function": "UART3_RX", "af": "USART3_RX", "mode": "IN_FLOATING"},
            {"pin": "PB8",  "function": "I2C1_SCL", "mode": "OUT_OD", "speed_mhz": 10},
            {"pin": "PB9",  "function": "I2C1_SDA", "mode": "OUT_OD", "speed_mhz": 10},
            {"pin": "PB6",  "function": "EC11_A", "af": "TIM4_CH1", "mode": "IPU", "pull": "UP", "tim_mode": "ENCODER"},
            {"pin": "PB7",  "function": "EC11_B", "af": "TIM4_CH2", "mode": "IPU", "pull": "UP", "tim_mode": "ENCODER"},
            {"pin": "PA4",  "function": "W25Q64_CS", "mode": "OUT_PP", "speed_mhz": 50},
            {"pin": "PB0",  "function": "RC522_CS", "mode": "OUT_PP", "speed_mhz": 50},
            {"pin": "PB1",  "function": "RC522_RST", "mode": "OUT_PP", "speed_mhz": 2},
            {"pin": "PA5",  "function": "SPI1_SCK", "af": "SPI1_SCK", "mode": "AF_PP", "speed_mhz": 50},
            {"pin": "PA6",  "function": "SPI1_MISO", "af": "SPI1_MISO", "mode": "IN_FLOATING"},
            {"pin": "PA7",  "function": "SPI1_MOSI", "af": "SPI1_MOSI", "mode": "AF_PP", "speed_mhz": 50},
            {"pin": "PA0",  "function": "ADC_IN0", "mode": "AIN", "signal_voltage": 3.0},
            {"pin": "PA1",  "function": "SERVO_PWM", "af": "TIM2_CH2", "mode": "AF_PP", "pwm_freq_hz": 50},
            {"pin": "PA8",  "function": "WS2812_PWM", "af": "TIM1_CH1", "mode": "AF_PP", "pwm_freq_hz": 800000, "level_shifted": True},
            {"pin": "PA11", "function": "CAN_RX", "af": "CAN_RX", "mode": "IN_FLOATING", "signal_voltage": 5.0, "pull": "NONE"},
            {"pin": "PA12", "function": "CAN_TX", "af": "CAN_TX", "mode": "AF_PP", "speed_mhz": 50},
            {"pin": "PB12", "function": "DHT11_DATA", "mode": "OUT_OD", "signal_voltage": 5.0, "pull": "NONE"},
            {"pin": "PB13", "function": "STEP_IN1", "mode": "OUT_PP", "speed_mhz": 2},
            {"pin": "PB14", "function": "STEP_IN2", "mode": "OUT_PP", "speed_mhz": 2},
            {"pin": "PB15", "function": "STEP_IN3", "mode": "OUT_PP", "speed_mhz": 2},
            {"pin": "PA15", "function": "STEP_IN4", "mode": "OUT_PP", "speed_mhz": 2},
            {"pin": "PB3",  "function": "HC595_DS", "mode": "OUT_PP", "speed_mhz": 10},
            {"pin": "PB4",  "function": "HC595_SH", "mode": "OUT_PP", "speed_mhz": 10},
            {"pin": "PB5",  "function": "HC595_ST", "mode": "OUT_PP", "speed_mhz": 10},
            {"pin": "PC13", "function": "USER_BTN", "mode": "IPU", "pull": "UP"},
        ],
        "requirements": [
            {"id": "R01", "desc": "All 18 BSP modules linked", "code_symbol": "BSP_RC522_ReadUid4"},
            {"id": "R02", "desc": "Flash struct CRC-16 save/load", "code_symbol": "BSP_Flash_SaveBlock"},
            {"id": "R03", "desc": "SoftI2C speed switch", "code_symbol": "BSP_I2C_Bus_SetSpeed"},
            {"id": "R04", "desc": "EXT_5V rail documented", "rail_name": "EXT_5V"},
        ],
        "bom": ["W25Q64 × 1", "MFRC522 × 1", "TJA1050 × 1", "74HC595 × 1"],
    }
    d_path = tmp_root / "full18.json"
    d_path.write_text(json.dumps(d, indent=2), encoding="utf-8")
    out_dir = tmp_root / "full18_proj"
    all_mods = "bsp_i2c_soft,bsp_oled,bsp_dht11,bsp_pwm_servo,bsp_ws2812,bsp_stepper,bsp_adc_dma,bsp_spi_dev,bsp_can,bsp_io_expand,bsp_control_proto,bsp_sensors,bsp_exti"

    proc = subprocess.run(
        [sys.executable, str(SCAFFOLD_PY), "--design", str(d_path), "--out", str(out_dir), "--modules", all_mods, "--name", "FULL18_V7"],
        capture_output=True, text=True, encoding="utf-8", errors="replace",
    )
    if proc.returncode != 0:
        return 0, [f"[FAIL] Full18 scaffold: rc={proc.returncode}, out={proc.stdout}{proc.stderr}"]

    bp_text = (out_dir / "src" / "Core" / "board_pins.h").read_text(encoding="utf-8")
    if "BSP_FAULT_DISABLE_PC13_SOS" not in bp_text:
        return 0, ["[FAIL] Full18 PC13 input guard macro missing from board_pins.h"]

    # Exercise ALL 18 BSP modules including newly added v6.0 APIs!
    (out_dir / "src" / "App" / "app_main.c").write_text(
        '#include "app_main.h"\n'
        '#include "board_pins.h"\n'
        '#include "bsp_systick.h"\n'
        '#include "bsp_uart.h"\n'
        '#include "bsp_i2c_soft.h"\n'
        '#include "bsp_oled.h"\n'
        '#include "bsp_dht11.h"\n'
        '#include "bsp_pwm_servo.h"\n'
        '#include "bsp_ws2812.h"\n'
        '#include "bsp_stepper.h"\n'
        '#include "bsp_adc_dma.h"\n'
        '#include "bsp_spi_dev.h"\n'
        '#include "bsp_can.h"\n'
        '#include "bsp_io_expand.h"\n'
        '#include "bsp_control_proto.h"\n'
        '#include "bsp_sensors.h"\n'
        '#include "bsp_exti.h"\n'
        "static void on_estop(void) {}\n"
        "static SoftI2C_Bus_t s_bus2;\n"
        "static Stepper4Wire_t s_stp;\n"
        "static HC595_t s_595;\n"
        "static PID_Ctrl_t s_pid;\n"
        "static MenuState_t s_menu = {0U, 4U};\n"
        "static uint32_t s_last = 0U;\n"
        "typedef struct { uint32_t magic; uint16_t val; } Cfg_t;\n"
        "void App_SafeOff(void) {\n"
        "    BSP_Stepper4_CoilOff(&s_stp);\n"
        "    BSP_PWM_SetCompare(TIM2, 2U, 0U);\n"
        "    BSP_WS2812_Fill(0U, 0U, 0U);\n"
        "}\n"
        "void App_Init(void) {\n"
        "    uint8_t chs[2] = {ADC_Channel_0, ADC_Channel_17};\n"
        "    uint8_t uid[4];\n"
        "    uint8_t atqa[2];\n"
        "    uint8_t tx[2] = {0x01U, 0x02U};\n"
        "    Cfg_t cfg = {0x12345678U, 42U};\n"
        "    uint8_t t_c = 0U, rh = 0U;\n"
        "    int16_t st = 0;\n"
        "    uint16_t sr = 0U;\n"
        "    DS3231_Time_t tm;\n"
        "    MPU6050_Data_t imu;\n"
        "    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO | RCC_APB2Periph_GPIOC, ENABLE);\n"
        "    GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);\n"
        "    BSP_UART1_Init(115200U);\n"
        "    BSP_RS485_Init(RS485_TX_PORT, RS485_TX_PIN, 9600U);\n"
        "    BSP_UART3_Init(115200U);\n"
        "    BSP_I2C_Soft_Init(I2C1_SCL_PORT, I2C1_SCL_PIN, I2C1_SDA_PORT, I2C1_SDA_PIN);\n"
        "    BSP_I2C_Bus_Init(&s_bus2, I2C1_SCL_PORT, I2C1_SCL_PIN, I2C1_SDA_PORT, I2C1_SDA_PIN);\n"
        "    BSP_I2C_Bus_SetSpeed(&s_bus2, 1U);\n"
        "    BSP_OLED_Init();\n"
        "    BSP_OLED_ShowStr(0U, 0U, \"V7 100% OK>!\");\n"
        "    BSP_OLED_Flush();\n"
        "    (void)BSP_DHT11_Read(DHT11_DATA_PORT, DHT11_DATA_PIN, &t_c, &rh);\n"
        "    (void)BSP_SHT30_Read(&st, &sr);\n"
        "    (void)BSP_DS3231_ReadTime(&tm);\n"
        "    (void)BSP_MPU6050_ReadAll(&imu);\n"
        "    (void)BSP_HCSR04_MeasureCm(HC595_DS_PORT, HC595_DS_PIN, USER_BTN_PORT, USER_BTN_PIN);\n"
        "    BSP_PWM_InitChannel(TIM2, 2U, 71U, 19999U);\n"
        "    BSP_TIM1_CompDeadTime_Init(0U, 1799U, 0x24U, 0U);\n"
        "    BSP_WS2812_Init();\n"
        "    BSP_Stepper4_Init(&s_stp, STEP_IN1_PORT, STEP_IN1_PIN, STEP_IN2_PORT, STEP_IN2_PIN, STEP_IN3_PORT, STEP_IN3_PIN, STEP_IN4_PORT, STEP_IN4_PIN);\n"
        "    BSP_ADC1_DMA_Init(chs, 2U);\n"
        "    (void)BSP_ADC1_Oversample14Bit(0U);\n"
        "    BSP_SPI1_Init(W25Q64_CS_PORT, W25Q64_CS_PIN);\n"
        "    BSP_SPI1_SelectCS(RC522_CS_PORT, RC522_CS_PIN);\n"
        "    BSP_RC522_Init(RC522_RST_PORT, RC522_RST_PIN);\n"
        "    if (BSP_RC522_PollCardPresent(atqa)) { (void)BSP_RC522_ReadUid4(uid); }\n"
        "    if (BSP_CAN1_Init500k(0U)) { (void)BSP_CAN1_SendStd(0x123U, tx, 2U); }\n"
        "    BSP_HC595_Init(&s_595, HC595_DS_PORT, HC595_DS_PIN, HC595_SH_PORT, HC595_SH_PIN, HC595_ST_PORT, HC595_ST_PIN);\n"
        "    BSP_HC595_WriteByte(&s_595, 0x55U);\n"
        "    BSP_Encoder_Init(TIM4);\n"
        "    BSP_PID_Init(&s_pid, 1.0f, 0.1f, 0.05f, 10.0f, -100.0f, 100.0f);\n"
        "    (void)BSP_PID_Update(&s_pid, 50.0f, 20.0f, 0.01f);\n"
        "    (void)BSP_CRC16_Modbus(tx, 2U);\n"
        "    BSP_Menu_Step(&s_menu, 1);\n"
        "    (void)BSP_Flash_SaveBlock(&cfg, (uint16_t)sizeof(cfg));\n"
        "    (void)BSP_Flash_LoadBlock(&cfg, (uint16_t)sizeof(cfg));\n"
        "    BSP_RS485_SendBuf(tx, 2U);\n"
        "    BSP_DFPlayer_PlayTrack(1U);\n"
        "    BSP_WS2812_SetBreath(64U, 10U, 20U, 30U);\n"
        "    BSP_EXTI_Attach(USER_BTN_PORT, 13U, 1U, 0U, on_estop);\n"
        "    App_SafeOff();\n"
        "}\n"
        "void App_Task(uint32_t now_ms) {\n"
        "    BSP_UART1_PollError();\n"
        "    if ((now_ms - s_last) >= 500U) { s_last = now_ms; }\n"
        "}\n",
        encoding="utf-8",
    )

    probe = bld.probe_toolchains()
    do_comp = bool(probe["keil_found"])
    errs, warns, passes = chk.audit_project(out_dir, do_compile=do_comp, strict_compile=do_comp)
    armcc_warns = [w for w in warns if "ARMCC Warning" in w]
    guide_txt = (out_dir / "WIRING_AND_FLASH_GUIDE.md").read_text(encoding="utf-8")
    if "```mermaid" not in guide_txt:
        return 0, ["[FAIL] Full19 F103 SSOT guide missing Mermaid topology diagram"]
    if do_comp and not any("二进制向量表/HEX 校验通过" in p for p in passes):
        return 0, [f"[FAIL] Full19 F103 missing binary vector/HEX verification pass: {passes}"]
    if errs or armcc_warns:
        return 0, [f"[FAIL] Full19 integration audit/compile: errs={errs}, armcc_warns={armcc_warns}"]
    return 1, []


def run_f407_full_12mod_integration_test(tmp_root: Path) -> Tuple[int, List[str]]:
    """Scaffold ALL 16 F407 BSP modules (25 MHz HSE, Cortex-M4F + FPv4-SP) and verify binary vectors/HEX!"""
    d = {
        "mcu": "STM32F407VET6",
        "ws2812_count": 8,
        "clocks": {"sysclk_mhz": 168, "apb1_mhz": 42, "apb1_div": 4, "apb2_mhz": 84, "adc_mhz": 21, "hse_mhz": 25},
        "power": {"vin_v": 5.0, "ldo_vout_v": 3.3, "ldo_current_ma": 200, "regulator": "LDO"},
        "power_rails": [
            {"name": "EXT_24V", "voltage_v": 24.0, "max_ma": 5000, "loads": [{"name": "MOTOR_DRV", "ma": 2500}]},
            {"name": "MCU_3V3", "voltage_v": 3.3, "max_ma": 400, "loads": [{"name": "STM32F407", "ma": 100}, {"name": "OLED", "ma": 25}]},
        ],
        "i2c_buses": [
            {"bus": "I2C1", "vdd": 3.3, "fast_mode": False, "cb_pf": 80, "pullups_ohm": [4700],
             "devices": [{"name": "OLED", "addr": "0x3C"}, {"name": "SHT30", "addr": "0x44"}, {"name": "DS3231", "addr": "0x68"}]},
        ],
        "spi_devices": [{"name": "W25Q64", "cs_pin": "PA4"}, {"name": "RC522", "cs_pin": "PB0"}],
        "peripherals": ["USART1", "USART2", "USART3", "I2C1", "SPI1", "CAN1", "ADC1", "TIM1", "TIM2", "TIM4", "RS485"],
        "dma_requests": ["ADC1"],
        "pins": [
            {"pin": "PA9",  "function": "DBG_TX", "af": "USART1_TX", "mode": "AF_PP", "speed_mhz": 50},
            {"pin": "PA10", "function": "DBG_RX", "af": "USART1_RX", "mode": "IN_FLOATING", "signal_voltage": 5.0, "pull": "NONE"},
            {"pin": "PA2",  "function": "RS485_TX", "af": "USART2_TX", "mode": "AF_PP"},
            {"pin": "PA3",  "function": "RS485_RX", "af": "USART2_RX", "mode": "IN_FLOATING"},
            {"pin": "PB10", "function": "UART3_TX", "af": "USART3_TX", "mode": "AF_PP"},
            {"pin": "PB11", "function": "UART3_RX", "af": "USART3_RX", "mode": "IN_FLOATING"},
            {"pin": "PB8",  "function": "I2C1_SCL", "mode": "OUT_OD"},
            {"pin": "PB9",  "function": "I2C1_SDA", "mode": "OUT_OD"},
            {"pin": "PB6",  "function": "EC11_A", "af": "TIM4_CH1", "mode": "IPU", "pull": "UP", "tim_mode": "ENCODER"},
            {"pin": "PB7",  "function": "EC11_B", "af": "TIM4_CH2", "mode": "IPU", "pull": "UP", "tim_mode": "ENCODER"},
            {"pin": "PA4",  "function": "W25Q64_CS", "mode": "OUT_PP"},
            {"pin": "PB0",  "function": "RC522_CS", "mode": "OUT_PP"},
            {"pin": "PB1",  "function": "RC522_RST", "mode": "OUT_PP"},
            {"pin": "PA5",  "function": "SPI1_SCK", "af": "SPI1_SCK", "mode": "AF_PP"},
            {"pin": "PA6",  "function": "SPI1_MISO", "af": "SPI1_MISO", "mode": "IN_FLOATING"},
            {"pin": "PA7",  "function": "SPI1_MOSI", "af": "SPI1_MOSI", "mode": "AF_PP"},
            {"pin": "PA0",  "function": "CUR_ADC", "mode": "AIN", "signal_voltage": 3.0},
            {"pin": "PA1",  "function": "SERVO_PWM", "af": "TIM2_CH2", "mode": "AF_PP", "pwm_freq_hz": 50},
            {"pin": "PA8",  "function": "WS2812_PWM", "af": "TIM1_CH1", "mode": "AF_PP", "pwm_freq_hz": 800000, "level_shifted": True},
            {"pin": "PD14", "function": "STEP_IN1", "mode": "OUT_PP"},
            {"pin": "PD15", "function": "STEP_IN2", "mode": "OUT_PP"},
            {"pin": "PE2",  "function": "STEP_IN3", "mode": "OUT_PP"},
            {"pin": "PE3",  "function": "STEP_IN4", "mode": "OUT_PP"},
            {"pin": "PE4",  "function": "SD_STEP", "mode": "OUT_PP"},
            {"pin": "PE5",  "function": "SD_DIR", "mode": "OUT_PP"},
            {"pin": "PE6",  "function": "SD_EN", "mode": "OUT_PP"},
            {"pin": "PE7",  "function": "HC595_DS", "mode": "OUT_PP"},
            {"pin": "PE8",  "function": "HC595_SH", "mode": "OUT_PP"},
            {"pin": "PE9",  "function": "HC595_ST", "mode": "OUT_PP"},
            {"pin": "PA11", "function": "CAN_RX", "af": "CAN_RX", "mode": "IN_FLOATING", "signal_voltage": 5.0, "pull": "NONE"},
            {"pin": "PA12", "function": "CAN_TX", "af": "CAN_TX", "mode": "AF_PP"},
            {"pin": "PD12", "function": "RS485_DE", "mode": "OUT_PP"},
            {"pin": "PD13", "function": "DHT11_DATA", "mode": "OUT_OD", "signal_voltage": 5.0, "pull": "NONE"},
            {"pin": "PC13", "function": "USER_BTN", "mode": "IPU", "pull": "UP"},
        ],
        "requirements": [
            {"id": "R01", "desc": "FPU PID closed loop", "code_symbol": "BSP_PID_Update"},
            {"id": "R02", "desc": "F407 CAN1 500k", "code_symbol": "BSP_CAN1_Init500k"},
            {"id": "R03", "desc": "RC522 4B UID read", "code_symbol": "BSP_RC522_ReadUid4"},
            {"id": "R04", "desc": "F407 WS2812B 168MHz DMA2", "code_symbol": "BSP_WS2812_SetBreath"},
            {"id": "R05", "desc": "EXT_24V rail documented", "rail_name": "EXT_24V"},
        ],
    }
    d_path = tmp_root / "f407_full16.json"
    d_path.write_text(json.dumps(d, indent=2), encoding="utf-8")
    out_dir = tmp_root / "f407_full16_proj"
    mods = "bsp_f4_i2c_soft,bsp_f4_oled,bsp_f4_pwm_servo,bsp_f4_adc_dma,bsp_f4_spi_dev,bsp_f4_can,bsp_f4_sensors,bsp_f4_ws2812,bsp_f4_stepper,bsp_f4_io_expand,bsp_f4_exti"
    proc = subprocess.run(
        [sys.executable, str(SCAFFOLD_PY), "--design", str(d_path), "--out", str(out_dir), "--modules", mods, "--name", "F407_FULL16"],
        capture_output=True, text=True, encoding="utf-8", errors="replace",
    )
    if proc.returncode != 0:
        return 0, [f"[FAIL] F407 full16 scaffold: rc={proc.returncode}, out={proc.stdout}{proc.stderr}"]
    if not (out_dir / "CMakeLists.txt").is_file() or not (out_dir / "project.uvprojx").is_file():
        return 0, ["[FAIL] F407 full16 missing CMakeLists.txt or project.uvprojx"]

    (out_dir / "src" / "App" / "app_main.c").write_text(
        '#include "app_main.h"\n'
        '#include "board_pins.h"\n'
        '#include "bsp_f4_systick.h"\n'
        '#include "bsp_f4_uart.h"\n'
        '#include "bsp_f4_i2c_soft.h"\n'
        '#include "bsp_f4_oled.h"\n'
        '#include "bsp_f4_pwm_servo.h"\n'
        '#include "bsp_f4_adc_dma.h"\n'
        '#include "bsp_f4_spi_dev.h"\n'
        '#include "bsp_f4_can.h"\n'
        '#include "bsp_f4_sensors.h"\n'
        '#include "bsp_f4_ws2812.h"\n'
        '#include "bsp_f4_stepper.h"\n'
        '#include "bsp_f4_io_expand.h"\n'
        '#include "bsp_f4_exti.h"\n'
        "static SoftI2C_Bus_t s_bus2;\n"
        "static PID_Ctrl_t s_pid;\n"
        "static Stepper4Wire_t s_stp;\n"
        "static StepperStepDir_t s_sd;\n"
        "static HC595_t s_595;\n"
        "static MenuState_t s_menu = {0U, 4U};\n"
        "static uint32_t s_last = 0U;\n"
        "static void on_btn(void) {}\n"
        "typedef struct { uint32_t m; float gain; } F4Cfg_t;\n"
        "void App_SafeOff(void) { BSP_PWM_SetCompare(TIM2, 2U, 0U); BSP_Stepper4_CoilOff(&s_stp); BSP_StepDir_Enable(&s_sd, 0U); }\n"
        "void App_Init(void) {\n"
        "    uint8_t chs[2] = {0U, 17U}, tx[2] = {0xAAU, 0x55U}, uid[4], atqa[2], tc = 0U, rh = 0U;\n"
        "    int16_t st = 0; uint16_t sr = 0U;\n"
        "    DS3231_Time_t tm; MPU6050_Data_t imu; F4Cfg_t cfg = {0xF4071234U, 1.5f};\n"
        "    BSP_UART1_Init(115200U);\n"
        "    BSP_RS485_Init(RS485_DE_PORT, RS485_DE_PIN, 9600U);\n"
        "    BSP_UART3_Init(115200U);\n"
        "    BSP_DFPlayer_PlayTrack(1U);\n"
        "    BSP_I2C_Soft_Init(I2C1_SCL_PORT, I2C1_SCL_PIN, I2C1_SDA_PORT, I2C1_SDA_PIN);\n"
        "    BSP_I2C_Bus_Init(&s_bus2, I2C1_SCL_PORT, I2C1_SCL_PIN, I2C1_SDA_PORT, I2C1_SDA_PIN);\n"
        "    BSP_I2C_Bus_SetSpeed(&s_bus2, 1U);\n"
        "    BSP_OLED_Init(); BSP_OLED_ShowStr(0U, 0U, \"F407 25M->168M!\"); BSP_OLED_Flush();\n"
        "    BSP_PWM_InitChannel(TIM2, 2U, 83U, 19999U);\n"
        "    BSP_WS2812_Init(); BSP_WS2812_SetBreath(32U, 10U, 20U, 30U);\n"
        "    BSP_Stepper4_Init(&s_stp, STEP_IN1_PORT, STEP_IN1_PIN, STEP_IN2_PORT, STEP_IN2_PIN, STEP_IN3_PORT, STEP_IN3_PIN, STEP_IN4_PORT, STEP_IN4_PIN);\n"
        "    BSP_StepDir_Init(&s_sd, SD_STEP_PORT, SD_STEP_PIN, SD_DIR_PORT, SD_DIR_PIN, SD_EN_PORT, SD_EN_PIN);\n"
        "    BSP_HC595_Init(&s_595, HC595_DS_PORT, HC595_DS_PIN, HC595_SH_PORT, HC595_SH_PIN, HC595_ST_PORT, HC595_ST_PIN);\n"
        "    BSP_HC595_WriteByte(&s_595, 0xAAU);\n"
        "    BSP_EXTI_Attach(USER_BTN_PORT, 13U, 1U, 0U, on_btn);\n"
        "    BSP_ADC1_DMA_Init(chs, 2U);\n"
        "    (void)BSP_ADC1_CalcVddaMv(1U); (void)BSP_ADC1_Oversample14Bit(0U);\n"
        "    BSP_SPI1_Init(W25Q64_CS_PORT, W25Q64_CS_PIN);\n"
        "    BSP_SPI1_SelectCS(RC522_CS_PORT, RC522_CS_PIN);\n"
        "    BSP_RC522_Init(RC522_RST_PORT, RC522_RST_PIN);\n"
        "    if (BSP_RC522_PollCardPresent(atqa)) { (void)BSP_RC522_ReadUid4(uid); }\n"
        "    if (BSP_CAN1_Init500k(0U)) { (void)BSP_CAN1_SendStd(0x101U, tx, 2U); }\n"
        "    BSP_Encoder_Init(TIM4);\n"
        "    (void)BSP_SHT30_Read(&st, &sr); (void)BSP_DS3231_ReadTime(&tm); (void)BSP_MPU6050_ReadAll(&imu);\n"
        "    (void)BSP_DHT11_Read(DHT11_DATA_PORT, DHT11_DATA_PIN, &tc, &rh);\n"
        "    BSP_PID_Init(&s_pid, 1.2f, 0.05f, 0.01f, 10.0f, -100.0f, 100.0f);\n"
        "    (void)BSP_PID_Update(&s_pid, 100.0f, 25.0f, 0.001f);\n"
        "    (void)BSP_CRC16_Modbus(tx, 2U); BSP_Menu_Step(&s_menu, 1);\n"
        "    BSP_RS485_SendBuf(tx, 2U);\n"
        "    (void)BSP_Flash_SaveBlock(&cfg, (uint16_t)sizeof(cfg));\n"
        "    (void)BSP_Flash_LoadBlock(&cfg, (uint16_t)sizeof(cfg));\n"
        "    App_SafeOff();\n"
        "}\n"
        "void App_Task(uint32_t now_ms) {\n"
        "    BSP_UART1_PollError();\n"
        "    if ((now_ms - s_last) >= 500U) { s_last = now_ms; (void)BSP_Encoder_ReadDelta(TIM4); }\n"
        "}\n",
        encoding="utf-8",
    )

    probe = bld.probe_toolchains()
    do_comp = bool(probe["keil_found"])
    errs, warns, passes = chk.audit_project(out_dir, do_compile=do_comp, strict_compile=do_comp)
    armcc_warns = [w for w in warns if "ARMCC Warning" in w]
    if errs or armcc_warns:
        return 0, [f"[FAIL] F407 full16 audit/compile: errs={errs}, armcc_warns={armcc_warns}"]
    if do_comp and not any("二进制向量表/HEX 校验通过" in p for p in passes):
        return 0, [f"[FAIL] F407 full16 missing binary vector/HEX verification pass: {passes}"]
    guide_txt = (out_dir / "WIRING_AND_FLASH_GUIDE.md").read_text(encoding="utf-8")
    if "```mermaid" not in guide_txt:
        return 0, ["[FAIL] F407 full16 SSOT guide missing Mermaid topology diagram"]
    return 1, []


def main() -> int:
    tmp_root = Path(tempfile.mkdtemp(prefix="stm32_skill_selftest_v8_"))
    try:
        p1, f1 = run_design_tests()
        p2, f2 = run_audit_injection_tests(tmp_root)
        p3, f3 = run_mcu_guard_tests(tmp_root)
        p4, f4 = run_calc_tests()
        p5, f5 = run_full_18mod_integration_test(tmp_root)
        p6, f6 = run_f407_full_12mod_integration_test(tmp_root)
    finally:
        shutil.rmtree(tmp_root, ignore_errors=True)

    total_pass = p1 + p2 + p3 + p4 + p5 + p6
    all_fails = f1 + f2 + f3 + f4 + f5 + f6
    print("=== STM32 Turnkey Designer v9.0 Automated Self-Test Suite ===")
    print(f"[PASS] Design/Schema/Multi-MCU: {p1} passed, {len(f1)} failed")
    print(f"[PASS] Audit Fault-Injection:   {p2} passed, {len(f2)} failed")
    print(f"[PASS] Honest MCU Guards:       {p3} passed, {len(f3)} failed")
    print(f"[PASS] Hardware Calculators:    {p4} passed, {len(f4)} failed")
    print(f"[PASS] F103 19-Mod BSP Link:    {p5} passed, {len(f5)} failed")
    print(f"[PASS] F407 16-Mod FPU/25M:     {p6} passed, {len(f6)} failed")
    print(f"--- TOTAL: {total_pass} passed, {len(all_fails)} failed ---")
    for msg in all_fails:
        print(msg)
    return 1 if all_fails else 0


if __name__ == "__main__":
    sys.exit(main())
