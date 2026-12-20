#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
STM32 Turnkey Designer v9.0 - Dual-Backend (F103C8/R64 + F407 Cortex-M4F) Checker, Schema Guard, PLL/Divider & Auditor.
Pure Python standard library (zero external dependencies).
"""

import argparse
import difflib
import json
import math
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path
from typing import Dict, List, Set, Tuple

sys.dont_write_bytecode = True

try:
    sys.stdout.reconfigure(encoding="utf-8")
    sys.stderr.reconfigure(encoding="utf-8")
except Exception:
    pass


# =============================================================================
# STM32F103C8T6 (LQFP-48) Complete Pin Database (verified against DS5319)
# =============================================================================
STM32F103C8T6_PINS: Dict[str, dict] = {
    "PC13": {"pin": 2, "ft": False, "adc": False, "backup_3ma": True, "swd": False, "jtag_default": False},
    "PC14": {"pin": 3, "ft": False, "adc": False, "backup_3ma": True, "swd": False, "jtag_default": False},
    "PC15": {"pin": 4, "ft": False, "adc": False, "backup_3ma": True, "swd": False, "jtag_default": False},
    "PD0":  {"pin": 5, "ft": False, "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PD1":  {"pin": 6, "ft": False, "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PA0":  {"pin": 10, "ft": False, "adc": True, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PA1":  {"pin": 11, "ft": False, "adc": True, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PA2":  {"pin": 12, "ft": False, "adc": True, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PA3":  {"pin": 13, "ft": False, "adc": True, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PA4":  {"pin": 14, "ft": False, "adc": True, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PA5":  {"pin": 15, "ft": False, "adc": True, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PA6":  {"pin": 16, "ft": False, "adc": True, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PA7":  {"pin": 17, "ft": False, "adc": True, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PB0":  {"pin": 18, "ft": False, "adc": True, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PB1":  {"pin": 19, "ft": False, "adc": True, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PB2":  {"pin": 20, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False, "note": "BOOT1"},
    "PB10": {"pin": 21, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PB11": {"pin": 22, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PB12": {"pin": 25, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PB13": {"pin": 26, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PB14": {"pin": 27, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PB15": {"pin": 28, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PA8":  {"pin": 29, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PA9":  {"pin": 30, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PA10": {"pin": 31, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PA11": {"pin": 32, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False, "usb_can": True},
    "PA12": {"pin": 33, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False, "usb_can": True},
    "PA13": {"pin": 34, "ft": True,  "adc": False, "backup_3ma": False, "swd": True,  "jtag_default": False},
    "PA14": {"pin": 37, "ft": True,  "adc": False, "backup_3ma": False, "swd": True,  "jtag_default": False},
    "PA15": {"pin": 38, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": True},
    "PB3":  {"pin": 39, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": True},
    "PB4":  {"pin": 40, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": True},
    "PB5":  {"pin": 41, "ft": False, "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False, "note": "NOT FT!"},
    "PB6":  {"pin": 42, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PB7":  {"pin": 43, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PB8":  {"pin": 45, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False},
    "PB9":  {"pin": 46, "ft": True,  "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False},
}

# RM0008 Pin-to-AF legal map: AF_NAME -> (default_pin, remap_pins_tuple)
# For remap checks, each peripheral tracks whether default or remap pins are used.
STM32F103_AF_MAP: Dict[str, Tuple[str, Set[str], str]] = {
    # USART1
    "USART1_TX": ("PA9",  {"PB6"}, "USART1"),
    "USART1_RX": ("PA10", {"PB7"}, "USART1"),
    # USART2
    "USART2_TX": ("PA2",  set(),   "USART2"),
    "USART2_RX": ("PA3",  set(),   "USART2"),
    # USART3
    "USART3_TX": ("PB10", set(),   "USART3"),
    "USART3_RX": ("PB11", set(),   "USART3"),
    # I2C1
    "I2C1_SCL":  ("PB6",  {"PB8"}, "I2C1"),
    "I2C1_SDA":  ("PB7",  {"PB9"}, "I2C1"),
    # I2C2
    "I2C2_SCL":  ("PB10", set(),   "I2C2"),
    "I2C2_SDA":  ("PB11", set(),   "I2C2"),
    # SPI1
    "SPI1_NSS":  ("PA4",  {"PA15"}, "SPI1"),
    "SPI1_SCK":  ("PA5",  {"PB3"},  "SPI1"),
    "SPI1_MISO": ("PA6",  {"PB4"},  "SPI1"),
    "SPI1_MOSI": ("PA7",  {"PB5"},  "SPI1"),
    # SPI2
    "SPI2_NSS":  ("PB12", set(), "SPI2"),
    "SPI2_SCK":  ("PB13", set(), "SPI2"),
    "SPI2_MISO": ("PB14", set(), "SPI2"),
    "SPI2_MOSI": ("PB15", set(), "SPI2"),
    # CAN1
    "CAN_RX":    ("PA11", {"PB8"}, "CAN1"),
    "CAN_TX":    ("PA12", {"PB9"}, "CAN1"),
    # USB
    "USB_DM":    ("PA11", set(), "USB"),
    "USB_DP":    ("PA12", set(), "USB"),
    # TIM1
    "TIM1_CH1":  ("PA8",  set(), "TIM1"),
    "TIM1_CH2":  ("PA9",  set(), "TIM1"),
    "TIM1_CH3":  ("PA10", set(), "TIM1"),
    "TIM1_CH4":  ("PA11", set(), "TIM1"),
    "TIM1_BKIN": ("PB12", {"PA6"}, "TIM1"),
    "TIM1_CH1N": ("PB13", {"PA7"}, "TIM1"),
    "TIM1_CH2N": ("PB14", {"PB0"}, "TIM1"),
    "TIM1_CH3N": ("PB15", {"PB1"}, "TIM1"),
    # TIM2
    "TIM2_CH1":  ("PA0",  {"PA15"}, "TIM2"),
    "TIM2_CH2":  ("PA1",  {"PB3"},  "TIM2"),
    "TIM2_CH3":  ("PA2",  {"PB10"}, "TIM2"),
    "TIM2_CH4":  ("PA3",  {"PB11"}, "TIM2"),
    # TIM3
    "TIM3_CH1":  ("PA6",  {"PB4"}, "TIM3"),
    "TIM3_CH2":  ("PA7",  {"PB5"}, "TIM3"),
    "TIM3_CH3":  ("PB0",  set(),   "TIM3"),
    "TIM3_CH4":  ("PB1",  set(),   "TIM3"),
    # TIM4
    "TIM4_CH1":  ("PB6",  set(), "TIM4"),
    "TIM4_CH2":  ("PB7",  set(), "TIM4"),
    "TIM4_CH3":  ("PB8",  set(), "TIM4"),
    "TIM4_CH4":  ("PB9",  set(), "TIM4"),
}

# RM0008 DMA1 Channel request mapping (STM32F103 medium-density)
STM32F103_DMA1_MAP: Dict[str, int] = {
    "ADC1": 1, "TIM2_CH3": 1, "TIM4_CH1": 1,
    "SPI1_RX": 2, "USART3_TX": 2, "TIM1_CH1": 2, "TIM2_UP": 2, "TIM3_CH3": 2,
    "SPI1_TX": 3, "USART3_RX": 3, "TIM1_CH2": 3, "TIM3_CH4": 3, "TIM3_UP": 3,
    "USART1_TX": 4, "SPI2_RX": 4, "I2C2_TX": 4, "TIM1_CH4": 4, "TIM1_TRIG": 4, "TIM1_COM": 4, "TIM4_CH2": 4,
    "USART1_RX": 5, "SPI2_TX": 5, "I2C2_RX": 5, "TIM1_UP": 5, "TIM2_CH1": 5, "TIM4_CH3": 5,
    "I2C1_TX": 6, "USART2_RX": 6, "TIM1_CH3": 6, "TIM3_CH1": 6, "TIM3_TRIG": 6,
    "I2C1_RX": 7, "USART2_TX": 7, "TIM2_CH2": 7, "TIM2_CH4": 7, "TIM4_UP": 7,
}

# RM0008 TIM2 4-mode remap table: (mode_name, macro_hint, {af: pin})
TIM2_REMAP_MODES = [
    ("Default",  None,                    {"TIM2_CH1": "PA0",  "TIM2_CH2": "PA1", "TIM2_CH3": "PA2",  "TIM2_CH4": "PA3"}),
    ("Partial1", "GPIO_PartialRemap1_TIM2", {"TIM2_CH1": "PA15", "TIM2_CH2": "PB3", "TIM2_CH3": "PA2",  "TIM2_CH4": "PA3"}),
    ("Partial2", "GPIO_PartialRemap2_TIM2", {"TIM2_CH1": "PA0",  "TIM2_CH2": "PA1", "TIM2_CH3": "PB10", "TIM2_CH4": "PB11"}),
    ("Full",     "GPIO_FullRemap_TIM2",     {"TIM2_CH1": "PA15", "TIM2_CH2": "PB3", "TIM2_CH3": "PB10", "TIM2_CH4": "PB11"}),
]

# Known remap macro hints for code audit
REMAP_MACRO_HINTS: Dict[str, List[str]] = {
    "USART1": ["__HAL_AFIO_REMAP_USART1_ENABLE", "GPIO_Remap_USART1"],
    "I2C1":   ["__HAL_AFIO_REMAP_I2C1_ENABLE", "GPIO_Remap_I2C1"],
    "SPI1":   ["__HAL_AFIO_REMAP_SPI1_ENABLE", "GPIO_Remap_SPI1"],
    "CAN1":   ["__HAL_AFIO_REMAP_CAN1_2", "GPIO_Remap1_CAN1"],
    "TIM1":   ["__HAL_AFIO_REMAP_TIM1_PARTIAL", "GPIO_PartialRemap_TIM1"],
    "TIM2":   ["__HAL_AFIO_REMAP_TIM2_PARTIAL", "__HAL_AFIO_REMAP_TIM2_ENABLE", "GPIO_PartialRemap1_TIM2", "GPIO_PartialRemap2_TIM2", "GPIO_FullRemap_TIM2"],
    "TIM3":   ["__HAL_AFIO_REMAP_TIM3_PARTIAL", "GPIO_PartialRemap_TIM3"],
}


def extract_pin_index(pin_name: str) -> str:
    return "".join(ch for ch in pin_name if ch.isdigit())


def extract_tim_name(text: str) -> str:
    m = re.search(r"\b(TIM[1-8])\b", text.upper())
    if m:
        return m.group(1)
    m2 = re.search(r"\b(TIM[1-8])_", text.upper())
    return m2.group(1) if m2 else ""


# =============================================================================
# Strict design.json Schema Key Sets (v7.0 - prevents silent typo bypass!)
# =============================================================================
TOP_KEYS = {
    "mcu", "clocks", "power", "power_rails", "i2c_buses", "spi_devices",
    "peripherals", "dma_requests", "pins", "requirements", "ws2812_count",
    "checks", "notes", "project_name", "bom",
}
CLOCK_KEYS = {"sysclk_mhz", "apb1_mhz", "apb1_div", "apb2_mhz", "adc_mhz", "hse_mhz"}
POWER_KEYS = {"vin_v", "ldo_vout_v", "ldo_current_ma", "regulator"}
RAIL_KEYS = {"name", "voltage_v", "max_ma", "loads"}
RAIL_LOAD_KEYS = {"name", "ma"}
I2C_KEYS = {"bus", "vdd", "fast_mode", "cb_pf", "pullups_ohm", "devices"}
I2C_DEV_KEYS = {"name", "addr"}
SPI_KEYS = {"name", "cs_pin"}
PIN_KEYS = {
    "pin", "function", "af", "mode", "signal_voltage", "pull", "current_ma",
    "speed_mhz", "exti", "drive", "level_shifted", "pwm_freq_hz", "tim_mode",
    "module", "aux_parts", "note",
}
REQ_KEYS = {"id", "desc", "code_symbol", "rail_name"}


def _check_keys(obj: dict, allowed: Set[str], section: str, errors: List[str]) -> None:
    if not isinstance(obj, dict):
        errors.append(f"Schema 错误: '{section}' 必须是 JSON 对象")
        return
    for k in obj.keys():
        if k not in allowed:
            match = difflib.get_close_matches(str(k), sorted(allowed), n=2, cutoff=0.5)
            hint = f"（是否想写 {match}？）" if match else f"（允许字段: {sorted(allowed)}）"
            errors.append(f"Schema 未知字段: {section}.{k} {hint}")


def validate_design_schema(design: dict, errors: List[str]) -> None:
    _check_keys(design, TOP_KEYS, "root", errors)
    if "clocks" in design:
        _check_keys(design["clocks"], CLOCK_KEYS, "clocks", errors)
    if "power" in design:
        _check_keys(design["power"], POWER_KEYS, "power", errors)
    for idx, r in enumerate(design.get("power_rails", [])):
        _check_keys(r, RAIL_KEYS, f"power_rails[{idx}]", errors)
        for j, ld in enumerate(r.get("loads", []) if isinstance(r, dict) else []):
            _check_keys(ld, RAIL_LOAD_KEYS, f"power_rails[{idx}].loads[{j}]", errors)
    for idx, b in enumerate(design.get("i2c_buses", [])):
        _check_keys(b, I2C_KEYS, f"i2c_buses[{idx}]", errors)
        for j, dv in enumerate(b.get("devices", []) if isinstance(b, dict) else []):
            _check_keys(dv, I2C_DEV_KEYS, f"i2c_buses[{idx}].devices[{j}]", errors)
    for idx, sd in enumerate(design.get("spi_devices", [])):
        _check_keys(sd, SPI_KEYS, f"spi_devices[{idx}]", errors)
    for idx, p in enumerate(design.get("pins", [])):
        _check_keys(p, PIN_KEYS, f"pins[{idx}]", errors)
    for idx, rq in enumerate(design.get("requirements", [])):
        _check_keys(rq, REQ_KEYS, f"requirements[{idx}]", errors)


# =============================================================================
# Core Design Validation (v7.0)
# =============================================================================
STM32F103R64_PINS: Dict[str, dict] = dict(STM32F103C8T6_PINS)
for _pc_idx in range(0, 6):
    STM32F103R64_PINS[f"PC{_pc_idx}"] = {"pin": 0, "ft": False, "adc": True, "backup_3ma": False, "swd": False, "jtag_default": False}
for _pc_idx in range(6, 13):
    STM32F103R64_PINS[f"PC{_pc_idx}"] = {"pin": 0, "ft": True, "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False}
STM32F103R64_PINS["PD2"] = {"pin": 0, "ft": True, "adc": False, "backup_3ma": False, "swd": False, "jtag_default": False}

STM32F407_NON_FT_PINS: Set[str] = {
    "PA4", "PA5",  # DS8626: TTa (3.6V max, NOT 5V tolerant!)
    "PC13", "PC14", "PC15", "PH0", "PH1",
}

# DS8626 legal alternate-function pin map for STM32F407 common peripherals
STM32F407_AF_MAP: Dict[str, Set[str]] = {
    "USART1_TX": {"PA9", "PB6"},   "USART1_RX": {"PA10", "PB7"},
    "USART2_TX": {"PA2", "PD5"},   "USART2_RX": {"PA3", "PD6"},
    "USART3_TX": {"PB10", "PC10", "PD8"}, "USART3_RX": {"PB11", "PC11", "PD9"},
    "I2C1_SCL":  {"PB6", "PB8"},   "I2C1_SDA":  {"PB7", "PB9"},
    "I2C2_SCL":  {"PB10", "PF1"},  "I2C2_SDA":  {"PB11", "PF0"},
    "SPI1_SCK":  {"PA5", "PB3"},   "SPI1_MISO": {"PA6", "PB4"},  "SPI1_MOSI": {"PA7", "PB5"},
    "SPI2_SCK":  {"PB10", "PB13"}, "SPI2_MISO": {"PB14", "PC2"}, "SPI2_MOSI": {"PB15", "PC3"},
    "CAN_RX":    {"PA11", "PB8", "PD0"}, "CAN_TX": {"PA12", "PB9", "PD1"},
    "TIM1_CH1":  {"PA8", "PE9"},   "TIM1_CH1N": {"PA7", "PB13", "PE8"},
    "TIM1_CH2":  {"PA9", "PE11"},  "TIM1_CH3":  {"PA10", "PE13"}, "TIM1_CH4": {"PA11", "PE14"},
    "TIM1_BKIN": {"PA6", "PB12", "PE15"},
    "TIM2_CH1":  {"PA0", "PA5", "PA15"}, "TIM2_CH2": {"PA1", "PB3"},
    "TIM2_CH3":  {"PA2", "PB10"},        "TIM2_CH4": {"PA3", "PB11"},
    "TIM3_CH1":  {"PA6", "PB4", "PC6"},  "TIM3_CH2": {"PA7", "PB5", "PC7"},
    "TIM3_CH3":  {"PB0", "PC8"},         "TIM3_CH4": {"PB1", "PC9"},
    "TIM4_CH1":  {"PB6", "PD12"},        "TIM4_CH2": {"PB7", "PD13"},
    "TIM4_CH3":  {"PB8", "PD14"},        "TIM4_CH4": {"PB9", "PD15"},
}
STM32F407_ADC1_PINS: Set[str] = {f"PA{i}" for i in range(8)} | {"PB0", "PB1"} | {f"PC{i}" for i in range(6)}


def check_design(design: dict) -> Tuple[List[str], List[str], List[str], Dict[str, Set[str]]]:
    errors: List[str] = []
    warnings: List[str] = []
    passes: List[str] = []
    meta: Dict[str, Set[str]] = {
        "remapped_periphs": set(),
        "jtag_gpio_pins": set(),
        "has_pwm_or_actuator": set(),
        "has_uart_rx": set(),
        "has_rs485": set(),
    }

    # 0. Strict Schema validation (catch silent typos immediately)
    validate_design_schema(design, errors)

    mcu = str(design.get("mcu", "STM32F103C8T6")).upper().strip()
    is_f103c8 = "STM32F103C8" in mcu or "STM32F103CB" in mcu or mcu == "STM32F103"
    is_f103r64 = any(tag in mcu for tag in ("STM32F103RB", "STM32F103RC", "STM32F103RD", "STM32F103RE"))
    is_f103 = is_f103c8 or is_f103r64
    is_f407 = "STM32F407" in mcu
    is_h7 = "STM32H7" in mcu
    pin_db = STM32F103R64_PINS if is_f103r64 else STM32F103C8T6_PINS

    if is_f103c8:
        passes.append(f"主控型号: {mcu}（已启用 DS5319 LQFP-48 / RM0008 全套精确引脚、AF重映射与 DMA1 数据库校验）")
    elif is_f103r64:
        passes.append(f"主控型号: {mcu}（已启用 F103 LQFP-64 / 51可用GPIO / RM0008 校验数据库）")
    elif is_f407:
        passes.append(f"主控型号: {mcu}（已启用 STM32F407 DS8626 校验数据库：168/42/84/36MHz、TTa PA4/PA5 与 FT 模拟禁5V）")
    else:
        warnings.append(
            f"主控型号 {mcu} 非内置 STM32F103C8/R64/F407 数据库，已执行通用电气/EXTI/I2C/电源轨校验；"
            "请务必再次核对目标芯片官方 Datasheet！"
        )

    if is_h7:
        warnings.append(
            "STM32H7 (Cortex-M7) 带 L1 D-Cache：DMA 缓冲区务必处理 Cache 一致性（Clean/Invalidate 或 DTCM/MPU Non-cacheable）！"
        )

    # 1. Clock validation
    clocks = design.get("clocks", {})
    default_sysclk = 72 if is_f103 else (168 if is_f407 else 0)
    sysclk = float(clocks.get("sysclk_mhz", default_sysclk) or 0)
    apb1 = float(clocks.get("apb1_mhz", 0) or 0)
    apb2 = float(clocks.get("apb2_mhz", 0) or 0)
    adcclk = float(clocks.get("adc_mhz", 0) or 0)
    apb1_div = int(clocks.get("apb1_div", 2 if (is_f103 and sysclk > 36) else (4 if is_f407 else 1)))
    hse_mhz = clocks.get("hse_mhz")
    if hse_mhz is not None:
        hse_f = float(hse_mhz)
        if is_f103:
            if not (4.0 <= hse_f <= 16.0):
                errors.append(f"HSE 晶振超限: {hse_f} MHz 不在 STM32F103 允许范围 4~16 MHz 内！")
            elif abs(hse_f - 8.0) > 0.01:
                warnings.append(f"HSE 非默认提示: F103 使用 {hse_f} MHz 晶振，请确认 PLL 倍频已匹配（默认 Blue Pill 为 8 MHz）")
        elif is_f407:
            if not (4.0 <= hse_f <= 26.0):
                errors.append(f"HSE 晶振超限: {hse_f} MHz 不在 STM32F407 允许范围 4~26 MHz 内！")
            else:
                passes.append(f"HSE = {hse_f:.0f} MHz 合法（system_stm32f4xx.c 自动配置 PLLM={int(hse_f)} → 168 MHz & 48 MHz USB）")

    if is_f103 and sysclk > 0:
        if sysclk > 72:
            errors.append(f"时钟超限: SYSCLK = {sysclk} MHz > STM32F103 官方上限 72 MHz")
        else:
            ws = 0 if sysclk <= 24 else (1 if sysclk <= 48 else 2)
            passes.append(f"SYSCLK = {sysclk} MHz 合法（提醒: FLASH_ACR.LATENCY 需设为 {ws} Wait States）")

        if apb1 > 36:
            errors.append(f"时钟超限: APB1 (PCLK1) = {apb1} MHz > STM32F103 官方上限 36 MHz")
        elif apb1 > 0:
            tim_clk = apb1 if apb1_div == 1 else apb1 * 2
            passes.append(f"APB1 = {apb1} MHz 合法（apb1_div={apb1_div} → TIM2/3/4 实际时钟 {tim_clk} MHz）")

        if apb2 > 72:
            errors.append(f"时钟超限: APB2 (PCLK2) = {apb2} MHz > STM32F103 官方上限 72 MHz")

        if adcclk > 14:
            errors.append(f"时钟超限: ADCCLK = {adcclk} MHz > STM32F103 官方上限 14 MHz（72MHz 下请选择 ÷6=12MHz 或 ÷8=9MHz）")
        elif adcclk > 0:
            passes.append(f"ADCCLK = {adcclk} MHz <= 14 MHz 合法")
    elif is_f407 and sysclk > 0:
        if sysclk > 168:
            errors.append(f"时钟超限: SYSCLK = {sysclk} MHz > STM32F407 官方上限 168 MHz")
        else:
            passes.append(f"SYSCLK = {sysclk} MHz <= 168 MHz 合法（Cortex-M4F，注意 FLASH_ACR 5 WS @ 168MHz）")
        if apb1 > 42:
            errors.append(f"时钟超限: APB1 (PCLK1) = {apb1} MHz > STM32F407 官方上限 42 MHz")
        if apb2 > 84:
            errors.append(f"时钟超限: APB2 (PCLK2) = {apb2} MHz > STM32F407 官方上限 84 MHz")
        if adcclk > 36:
            errors.append(f"时钟超限: ADCCLK = {adcclk} MHz > STM32F407 官方上限 36 MHz")

    # 2. Power / LDO check
    power = design.get("power", {})
    if power:
        vin = float(power.get("vin_v", 0) or 0)
        vout = float(power.get("ldo_vout_v", 0) or 0)
        imax_ma = float(power.get("ldo_current_ma", 0) or 0)
        reg_type = str(power.get("regulator", "")).upper()
        if "LDO" in reg_type and vin > 0 and vout > 0 and imax_ma > 0:
            p_loss = (vin - vout) * (imax_ma / 1000.0)
            if p_loss > 1.2:
                errors.append(f"LDO 严重过热风险: ({vin}V - {vout}V) × {imax_ma}mA = {p_loss:.2f}W > 1.2W！必须改用 DC-DC Buck！")
            elif p_loss > 0.7:
                warnings.append(f"LDO 功耗偏高: {p_loss:.2f}W（建议核查散热或改用 Buck）")
            else:
                passes.append(f"LDO 功耗核算通过: {p_loss:.2f}W")

    # 3. Power rail current budget check (v2.0)
    power_rails = design.get("power_rails", [])
    rail_ok = True
    for rail in power_rails:
        r_name = str(rail.get("name", "UNKNOWN"))
        r_v = float(rail.get("voltage_v", 0) or 0)
        r_max = float(rail.get("max_ma", 0) or 0)
        loads = rail.get("loads", [])
        total_ma = 0.0
        for ld in loads:
            l_name = str(ld.get("name", "load"))
            l_ma = float(ld.get("ma", 0) or 0)
            total_ma += l_ma
            if ("MCU_3V3" in r_name.upper() or "BOARD_3V3" in r_name.upper()) and (
                l_ma > 150 or any(k in l_name.upper() for k in ("SERVO", "SG90", "MG996", "MOTOR", "WS2812", "STEPPER", "RELAY"))
            ):
                errors.append(
                    f"电源轨违规: 大电流/感性/灯带负载 '{l_name}' ({l_ma:.0f}mA) 误挂在 '{r_name}' 轨上！会拉塌 MCU 供电导致复位！"
                )
                rail_ok = False
        if r_max > 0 and total_ma > r_max:
            errors.append(
                f"电源轨过载: '{r_name}' ({r_v}V) 峰值总电流 {total_ma:.0f}mA > 额定上限 {r_max:.0f}mA！请升级独立电源或限流！"
            )
            rail_ok = False
        elif r_max > 0:
            passes.append(f"电源轨预算通过: '{r_name}' ({r_v}V) 峰值 {total_ma:.0f}mA / 上限 {r_max:.0f}mA")
    if power_rails and rail_ok:
        passes.append(f"全部 {len(power_rails)} 条电源轨电流预算均安全")

    # 4. I2C bus address collision & parallel pull-up check (v2.0)
    i2c_buses = design.get("i2c_buses", [])
    for bus in i2c_buses:
        b_name = str(bus.get("bus", "I2C"))
        vdd = float(bus.get("vdd", 3.3))
        fast_mode = bool(bus.get("fast_mode", False))
        cb_pf = float(bus.get("cb_pf", 100.0))
        pullups = [float(r) for r in bus.get("pullups_ohm", []) if float(r) > 0]
        devices = bus.get("devices", [])

        # Address collision
        addr_map: Dict[str, List[str]] = {}
        for dev in devices:
            d_name = str(dev.get("name", "dev"))
            d_addr_raw = str(dev.get("addr", "")).strip().lower()
            try:
                norm_addr = f"0x{int(d_addr_raw, 0):02X}"
            except ValueError:
                errors.append(f"I2C 地址格式错误: {b_name} 设备 '{d_name}' 地址 '{d_addr_raw}' 无法解析")
                continue
            addr_map.setdefault(norm_addr, []).append(d_name)
        for addr, owners in addr_map.items():
            if len(owners) > 1:
                errors.append(
                    f"I2C 地址冲突: {b_name} 总线上 7 位地址 {addr} 被多个设备占用 -> {', '.join(owners)}！请改跳线地址或分到另一条 I2C。"
                )

        # Parallel pull-up equivalence
        r_min = (vdd - 0.4) / 0.003
        tr_max = 300e-9 if fast_mode else 1000e-9
        r_max = tr_max / (0.8473 * (cb_pf * 1e-12))
        if not pullups:
            errors.append(f"I2C 缺失上拉: {b_name} 未配置任何上拉电阻！")
        else:
            r_eq = 1.0 / sum(1.0 / r for r in pullups)
            if r_eq < r_min:
                std_ok = [r for r in (1000, 1500, 2200, 3300, 4700, 6800, 10000) if r_min <= r <= r_max]
                errors.append(
                    f"I2C 上拉并联过小: {b_name} 上拉电阻 {pullups} 并联等效 {r_eq:.0f}Ω < 下限 {r_min:.0f}Ω！"
                    f"灌电流过大将抬高低电平 VOL，请拆除多余板载上拉并控制在合法标准阻值 {std_ok}Ω。"
                )
            elif r_eq > r_max:
                std_ok = [r for r in (1000, 1500, 2200, 3300, 4700, 6800, 10000) if r_min <= r <= r_max]
                errors.append(
                    f"I2C 上拉过大: {b_name} 等效上拉 {r_eq:.0f}Ω > 上限 {r_max:.0f}Ω（高速上升沿拖垮），"
                    f"请换用合法区间内的更小标准阻值 {std_ok}Ω！"
                )
            else:
                passes.append(
                    f"I2C 总线通过: {b_name} 共 {len(devices)} 设备无地址冲突，等效上拉 {r_eq:.0f}Ω ∈ [{r_min:.0f}, {r_max:.0f}]Ω"
                )

    # 5. USB & CAN mutual exclusion check
    peripherals_enabled = {str(p).upper().strip() for p in design.get("peripherals", [])}
    if is_f103 and "USB" in peripherals_enabled and "CAN" in peripherals_enabled:
        errors.append("硬件互斥冲突: STM32F103 中/大容量芯片上 USB 与 CAN 共用 PA11/PA12 及 512B 分组缓冲区，绝对不可同时开启！")
    if any("RS485" in p or "RS-485" in p for p in peripherals_enabled):
        meta["has_rs485"].add("RS485")

    # 6. DMA request conflict check (F103 DMA1 + F407 DMA2, incl. implicit ws2812_count -> TIM1_CH1!)
    ws2812_n = int(design.get("ws2812_count", 0) or 0)
    dma_requests = [str(r).upper().strip() for r in design.get("dma_requests", [])]
    effective_dma = list(dma_requests)
    if (is_f103 or is_f407) and ws2812_n > 0 and "TIM1_CH1" not in effective_dma:
        effective_dma.append("TIM1_CH1")
    if is_f103 and effective_dma:
        ch_owners: Dict[int, List[str]] = {}
        for req in effective_dma:
            if req not in STM32F103_DMA1_MAP:
                warnings.append(f"未在内置 DMA1 映射表中找到请求源 '{req}'，请人工核对 RM0008")
                continue
            ch = STM32F103_DMA1_MAP[req]
            label = f"{req}(ws2812隐式)" if (req == "TIM1_CH1" and req not in dma_requests and ws2812_n > 0) else req
            ch_owners.setdefault(ch, []).append(label)
        dma_conflict = False
        for ch, owners in sorted(ch_owners.items()):
            if len(owners) > 1:
                errors.append(f"DMA1 通道冲突: Channel {ch} 被多个外设同时占用 -> {', '.join(owners)}")
                dma_conflict = True
        if not dma_conflict:
            passes.append(f"DMA1 通道映射检查通过（已核验 {len(effective_dma)} 个请求源无冲突）")
    elif is_f407 and effective_dma:
        f4_dma2_streams = {
            "ADC1": 0, "TIM1_CH1": 1, "SPI1_RX": 2, "SPI1_TX": 3, "USART1_RX": 5, "USART1_TX": 7,
        }
        st_owners: Dict[int, List[str]] = {}
        for req in effective_dma:
            if req in f4_dma2_streams:
                label = f"{req}(ws2812隐式)" if (req == "TIM1_CH1" and req not in dma_requests and ws2812_n > 0) else req
                st_owners.setdefault(f4_dma2_streams[req], []).append(label)
        d2_conflict = False
        for st_n, owners in sorted(st_owners.items()):
            if len(owners) > 1:
                errors.append(f"F407 DMA2 Stream 冲突: Stream{st_n} 被多个外设同时占用 -> {', '.join(owners)}")
                d2_conflict = True
        if not d2_conflict:
            passes.append(f"F407 DMA2 Stream 映射检查通过（{len(effective_dma)} 个请求源无冲突：ADC1=S0, WS2812/TIM1_CH1=S1）")

    # 7. Pin assignment, AF legality, Remap consistency, Timer conflict & electrical rules
    pins = design.get("pins", [])
    used_pin_map: Dict[str, str] = {}
    exti_line_map: Dict[str, List[str]] = {}
    backup_outputs: List[str] = []
    periph_remap_state: Dict[str, Dict[str, List[str]]] = {}  # periph -> {"default": [...], "remap": [...]}
    tim_freqs: Dict[str, List[Tuple[float, str]]] = {}
    tim_modes: Dict[str, List[Tuple[str, str]]] = {}
    tim_enc_channels: Dict[str, List[Tuple[int, str, str, str]]] = {}
    tim2_ch_pins: Dict[str, str] = {}

    for item in pins:
        pin = str(item.get("pin", "")).upper().strip()
        func = str(item.get("function", "UNKNOWN")).strip()
        af = str(item.get("af", "")).upper().strip()
        mode = str(item.get("mode", "")).upper().strip()
        sig_v = float(item.get("signal_voltage", 3.3))
        pull = str(item.get("pull", "NONE")).upper().strip()
        current_ma = float(item.get("current_ma", 0) or 0)
        speed_mhz = float(item.get("speed_mhz", 2) or 2)
        exti = bool(item.get("exti", False))
        drive_dir = str(item.get("drive", "")).upper().strip()
        has_level_shifter = bool(item.get("level_shifted", False))
        pwm_freq = item.get("pwm_freq_hz")
        tim_mode = str(item.get("tim_mode", "")).upper().strip()

        if not pin:
            errors.append(f"存在未填写引脚名的配置项: {item}")
            continue

        # Metadata for firmware audit
        fu = func.upper()
        if any(k in fu for k in ("PWM", "MOTOR", "SERVO", "RELAY", "BUZZER", "HEATER", "FAN")):
            meta["has_pwm_or_actuator"].add(func)
        if "RX" in fu and ("UART" in fu or "USART" in fu or "BT" in fu or "MP3" in fu or "485" in fu or "GPS" in fu):
            meta["has_uart_rx"].add(func)
        if "485" in fu or "DE_RE" in fu:
            meta["has_rs485"].add(func)

        # Duplicate physical pin check
        if pin in used_pin_map:
            errors.append(f"物理引脚重复分配: {pin} 同时被 '{used_pin_map[pin]}' 与 '{func}' 占用！")
        else:
            used_pin_map[pin] = func

        # EXTI check
        if exti:
            line = extract_pin_index(pin)
            if line:
                exti_line_map.setdefault(line, []).append(f"{pin}({func})")

        # Timer conflict tracking (v2.0)
        tim_name = extract_tim_name(af) or extract_tim_name(func)
        if tim_name:
            if pwm_freq is not None:
                tim_freqs.setdefault(tim_name, []).append((float(pwm_freq), f"{pin}({func})"))
                tim_modes.setdefault(tim_name, []).append(("PWM", f"{pin}({func})"))
            elif tim_mode:
                tim_modes.setdefault(tim_name, []).append((tim_mode, f"{pin}({func})"))
                if tim_mode == "ENCODER":
                    cm = re.search(r"TIM[1-8]_CH([1-4])\b", af)
                    if cm:
                        ch_num = int(cm.group(1))
                        if ch_num not in (1, 2):
                            errors.append(
                                f"硬件正交编码器非法通道: {pin}({func}) 映射到 {af}！"
                                "STM32 硬件编码器模式 (TI12) 仅支持 CH1 与 CH2，严禁接在 CH3/CH4！"
                            )
                        tim_enc_channels.setdefault(tim_name, []).append((ch_num, pin, af, func))
                    else:
                        errors.append(
                            f"硬件正交编码器非法通道: {pin}({func}) 缺少合法的 TIMx_CH1/CH2 af 定义 (当前 af='{af}')！"
                        )
                        tim_enc_channels.setdefault(tim_name, []).append((0, pin, af, func))

        # I2C open-drain check
        if ("I2C" in fu or "SCL" in fu or "SDA" in fu) and "I2S" not in fu:
            if mode and mode not in ("AF_OD", "OUT_OD", "OD"):
                errors.append(f"I2C 模式错误: {pin}({func}) 配为 {mode}；I2C 必须使用开漏模式 (AF_OD 或 Out_OD) + 外部上拉！")

        # Implicit WS2812 PA8 occupancy check (v7.0/v9.0 - F103 & F407)
        if (is_f103 or is_f407) and ws2812_n > 0 and pin == "PA8":
            if not any(k in fu for k in ("WS2812", "LED", "TIM1_CH1")) and af != "TIM1_CH1":
                errors.append(
                    f"WS2812B 隐式引脚冲突: ws2812_count={ws2812_n} 默认占用 PA8 (TIM1_CH1 DMA)，"
                    f"不可再分配给 '{func}'！"
                )

        # STM32F407 DS8626 pin-level & AF rules (v8.0)
        if is_f407:
            if pin in ("PA13", "PA14"):
                errors.append(f"调试口冲突: {pin}({func}) 占用了 SWD 核心调试引脚（PA13/PA14）！")
            if af and af in STM32F407_AF_MAP and pin not in STM32F407_AF_MAP[af]:
                errors.append(
                    f"F407 引脚复用非法: {pin} 不支持 '{af}'！DS8626 允许引脚: {sorted(STM32F407_AF_MAP[af])}"
                )
            if mode == "AIN" and pin not in STM32F407_ADC1_PINS:
                warnings.append(f"F407 ADC 提示: {pin}({func}) 不在 ADC1 常用通道脚 (PA0-7/PB0-1/PC0-5) 内，请核对 ADC2/ADC3")
            if sig_v > 3.6 and not has_level_shifter:
                if pin in STM32F407_NON_FT_PINS:
                    errors.append(
                        f"F407 超压烧毁风险: {pin}({func}) 为 TTa/非 FT 引脚（最高 3.6V），严禁直连 {sig_v}V！"
                    )
                elif mode == "AIN":
                    errors.append(
                        f"F407 模拟口超压: {pin}({func}) 为 FT 脚但配在 AIN 模拟模式，DS8626 规定模拟模式下仅耐受 VDDA(3.6V)，严禁直连 {sig_v}V！"
                    )
                elif pull != "NONE":
                    errors.append(f"F407 FT 倒灌风险: {pin}({func}) 接入 {sig_v}V 时必须关闭内部上下拉 (pull=NONE)！")
            if pin in ("PC13", "PC14", "PC15"):
                is_out = any(k in mode for k in ("OUT", "AF_PP", "AF_OD"))
                if is_out:
                    backup_outputs.append(f"{pin}({func})")
                if current_ma > 3.0:
                    errors.append(f"备份域过流: {pin}({func}) 电流 {current_ma}mA > 3.0mA！")
            if current_ma > 20.0:
                errors.append(f"GPIO 过流: {pin}({func}) 电流 {current_ma}mA > 20mA，必须加驱动管/驱动芯片！")

        # STM32F103C8T6 / R64 specific checks
        if is_f103:
            if pin not in pin_db:
                warnings.append(f"引脚 {pin}({func}) 不在 {mcu} 内置常用 GPIO 列表中，请核对")
                continue
            info = pin_db[pin]

            # Pin-to-AF legality check (v2.0)
            if af and af in STM32F103_AF_MAP:
                def_pin, remap_pins, periph_grp = STM32F103_AF_MAP[af]
                if pin == def_pin:
                    if periph_grp == "TIM2" and af.startswith("TIM2_CH"):
                        tim2_ch_pins[af] = pin
                    else:
                        periph_remap_state.setdefault(periph_grp, {"default": [], "remap": []})["default"].append(f"{pin}({af})")
                elif pin in remap_pins:
                    if periph_grp == "TIM2" and af.startswith("TIM2_CH"):
                        tim2_ch_pins[af] = pin
                    else:
                        periph_remap_state.setdefault(periph_grp, {"default": [], "remap": []})["remap"].append(f"{pin}({af})")
                        meta["remapped_periphs"].add(periph_grp)
                else:
                    allowed = [def_pin] + sorted(remap_pins)
                    errors.append(
                        f"引脚复用非法: {pin} 不支持硬件功能 '{af}'！{af} 仅允许接在 {', '.join(allowed)}"
                    )

            # SWD reservation
            if info["swd"]:
                errors.append(f"调试口冲突: {pin}({func}) 占用了 SWD 核心调试引脚（PA13/PA14），请改选其他 GPIO！")

            # JTAG default hint
            if info["jtag_default"]:
                meta["jtag_gpio_pins"].add(pin)
                warnings.append(
                    f"JTAG 默认复用提示: {pin}({func}) 上电默认为 JTAG，代码初始化必须开启 AFIO 并关闭 JTAG（保留 SWD）。"
                )

            # 5V tolerance check
            if sig_v > 3.6 and not has_level_shifter:
                if not info["ft"]:
                    errors.append(
                        f"超压烧毁风险: {pin}({func}, Pin {info['pin']}) 不是 FT (5V容忍) 引脚，严禁直连 {sig_v}V！"
                        "请换用 FT 引脚或加电阻分压/BSS138 电平转换。"
                    )
                elif pull != "NONE":
                    errors.append(
                        f"FT 倒灌风险: {pin}({func}) 虽为 FT，但接入 {sig_v}V 时开启了内部上下拉 (pull={pull})！必须设为 NONE。"
                    )
                else:
                    warnings.append(f"5V 容忍提示: {pin}({func}) 以 FT 直连 {sig_v}V，请确保 VDD 上电且关闭内部上下拉。")

            # ADC pin check
            if mode == "AIN" or ("ADC" in fu and not has_level_shifter and "TX" not in fu):
                if not info["adc"]:
                    errors.append(f"ADC 引脚错误: {pin}({func}) 在 {mcu} 上不支持片内 ADC！")
                if sig_v > 3.6 and not has_level_shifter:
                    errors.append(f"ADC 超压: {pin}({func}) 输入 {sig_v}V > VDDA(3.3V)，必须分压+钳位！")
                if mode and mode != "AIN":
                    warnings.append(f"ADC 模式建议: {pin}({func}) 当前为 {mode}，建议配为 AIN")

            # Backup domain pins PC13/PC14/PC15 rules
            if info["backup_3ma"]:
                is_out = any(k in mode for k in ("OUT", "AF_PP", "AF_OD"))
                if is_out:
                    backup_outputs.append(f"{pin}({func})")
                if drive_dir == "SOURCE":
                    errors.append(f"备份域红线: {pin}({func}) 禁止拉电流输出（仅限 ≤3mA 灌电流）！")
                if current_ma > 3.0:
                    errors.append(f"备份域过流: {pin}({func}) 电流 {current_ma}mA > DS5319 上限 3.0mA！")
                if is_out and speed_mhz > 2.0:
                    errors.append(f"备份域超速: {pin}({func}) 速度 {speed_mhz}MHz > DS5319 上限 2.0MHz！")

            if current_ma > 20.0:
                errors.append(f"GPIO 过流: {pin}({func}) 电流 {current_ma}mA > 20mA，必须加驱动管/驱动芯片！")

            if info.get("usb_can") and "USB" in peripherals_enabled and "CAN" in fu:
                errors.append(f"引脚复用冲突: {pin}({func}) 与已启用的 USB 冲突！")

    # Exact RM0008 TIM2 4-mode remap legality check (v6.0)
    if tim2_ch_pins:
        matched_mode = None
        for m_name, m_macro, m_map in TIM2_REMAP_MODES:
            if all(m_map.get(af_k) == pin_v for af_k, pin_v in tim2_ch_pins.items()):
                matched_mode = (m_name, m_macro)
                break
        if matched_mode is None:
            detail = ", ".join(f"{af_k}={pin_v}" for af_k, pin_v in sorted(tim2_ch_pins.items()))
            errors.append(
                f"外设重映射混用: TIM2 通道分配 ({detail}) 不匹配 RM0008 任意一种合法重映射模式 "
                "(Default / Partial1 / Partial2 / Full)！请统一调整通道引脚。"
            )
        elif matched_mode[1] is not None:
            meta["remapped_periphs"].add("TIM2")
            detail = ", ".join(f"{af_k}={pin_v}" for af_k, pin_v in sorted(tim2_ch_pins.items()))
            warnings.append(
                f"AFIO 重映射提示: TIM2 使用 {matched_mode[0]} 重映射 ({detail})，"
                f"代码初始化必须开启 AFIO 并调用 {matched_mode[1]}。"
            )

    # Check mixed default/remap pins on same peripheral (v2.0)
    for grp, state in periph_remap_state.items():
        if state["default"] and state["remap"]:
            errors.append(
                f"外设重映射混用: {grp} 同时使用了默认脚 {state['default']} 与重映射脚 {state['remap']}！"
                "STM32F1 不支持单外设拆开映射，请统一全部用默认脚或全部用重映射脚。"
            )
        elif state["remap"]:
            warnings.append(f"AFIO 重映射提示: {grp} 使用重映射脚 {state['remap']}，代码初始化必须开启 AFIO 并调用重映射宏。")

    # Check timer frequency / mode conflicts (v2.0)
    for tim, freq_list in tim_freqs.items():
        uniq_freqs = sorted({f for f, _ in freq_list})
        if len(uniq_freqs) > 1:
            detail = ", ".join(f"{name}={freq:.0f}Hz" for freq, name in freq_list)
            errors.append(
                f"定时器频率冲突: {tim} 共用同一套 PSC/ARR，不能同时输出多种频率 ({detail})！请拆分到不同定时器。"
            )
    for tim, mode_list in tim_modes.items():
        uniq_modes = sorted({m for m, _ in mode_list})
        if "ENCODER" in uniq_modes and len(uniq_modes) > 1:
            detail = ", ".join(f"{name}({m})" for m, name in mode_list)
            errors.append(
                f"定时器模式冲突: {tim} 正交编码器模式占用全部计数器资源，不可复用做其他 PWM/捕获 ({detail})！"
            )
    # Check encoder CH1+CH2 completeness (v6.0)
    for tim, ch_list in tim_enc_channels.items():
        ch_nums = {c for c, _, _, _ in ch_list if c in (1, 2)}
        if not ({1, 2}.issubset(ch_nums)):
            detail = ", ".join(f"{p}({af or fn})" for _, p, af, fn in ch_list)
            errors.append(
                f"硬件正交编码器通道不完整: {tim} 必须同时接入 CH1 与 CH2 (TI1+TI2)，当前仅配置 {detail}！"
            )

    if len(backup_outputs) > 1:
        errors.append(f"备份域并发违规: PC13/14/15 同一时刻只能有 1 脚输出，当前 -> {', '.join(backup_outputs)}")

    exti_conflict = False
    for line, owners in sorted(exti_line_map.items(), key=lambda x: int(x[0])):
        if len(owners) > 1:
            errors.append(f"EXTI 中断线冲突: EXTI{line} 被多个引脚共享 -> {', '.join(owners)}！")
            exti_conflict = True
    if exti_line_map and not exti_conflict:
        passes.append(f"EXTI 外部中断线检查通过（共 {len(exti_line_map)} 条线无同号冲突）")

    for note_item in design.get("checks", []):
        if str(note_item).lower() == "inductive_without_flyback":
            errors.append("感性负载保护缺失: 检测到未加续流二极管！")

    # v5.0: Multi-slave SPI CS uniqueness check
    spi_devs = design.get("spi_devices", [])
    spi_cs_map: Dict[str, List[str]] = {}
    for sd in spi_devs:
        d_name = str(sd.get("name", "spi_dev"))
        cs_pin = str(sd.get("cs_pin", "")).upper().strip()
        if not cs_pin:
            errors.append(f"SPI 从机 '{d_name}' 缺少独立 CS 引脚定义！")
        else:
            spi_cs_map.setdefault(cs_pin, []).append(d_name)
    for cs_p, owners in spi_cs_map.items():
        if len(owners) > 1:
            errors.append(f"SPI CS 片选冲突: {cs_p} 被多个从机共用 -> {', '.join(owners)}！每个 SPI 从机必须独占一根 CS。")
    if spi_devs and all(len(v) == 1 for v in spi_cs_map.values()):
        passes.append(f"SPI 多从机片选校验通过（{len(spi_devs)} 台设备各自独立 CS）")

    # v5.0/v8.0: Pin utilization & exhaustion guard (F103C8=35, F103R64=51, F407VE/VG=80, F407ZE/ZG=112)
    if is_f103:
        used_n = len(used_pin_map)
        avail = 51 if is_f103r64 else 35
        rem = avail - used_n
        if used_n > avail:
            errors.append(f"引脚物理超限: 已用 {used_n} 个 GPIO > {mcu} 保留 SWD 后上限 {avail} 个！请加 74HC595/PCF8574 或升级更大封装。")
        elif rem <= 3:
            warnings.append(f"引脚余量紧张: 已用 {used_n}/{avail} GPIO（仅剩 {rem} 脚），建议用 74HC595/矩阵键盘或预留扩展。")
        else:
            passes.append(f"引脚余量健康: 已用 {used_n}/{avail} GPIO（剩余 {rem} 脚，已保留 SWD PA13/PA14）")
    elif is_f407:
        used_n = len(used_pin_map)
        avail = 112 if ("Z" in mcu[9:] if len(mcu) > 9 else False) else 80
        rem = avail - used_n
        if used_n > avail:
            errors.append(f"引脚物理超限: 已用 {used_n} 个 GPIO > {mcu} 保留 SWD 后上限 {avail} 个！")
        else:
            passes.append(f"引脚余量健康 (F407): 已用 {used_n}/{avail} GPIO（剩余 {rem} 脚，已保留 SWD）")

    if not errors:
        passes.append("引脚、电平、AF重映射、定时器、I2C、SPI多CS、电源轨、EXTI、DMA 与时钟校验全部通过（0 Errors）！")

    return errors, warnings, passes, meta


# =============================================================================
# C Code & Project Mechanical Auditor (v2.0)
# =============================================================================
def strip_c_comments_and_strings(src: str) -> str:
    """Replace comments and string/char literals with spaces, preserving newlines."""
    out = []
    i = 0
    n = len(src)
    while i < n:
        c = src[i]
        nxt = src[i + 1] if i + 1 < n else ""
        if c == "/" and nxt == "/":
            i += 2
            while i < n and src[i] != "\n":
                i += 1
        elif c == "/" and nxt == "*":
            i += 2
            while i < n - 1 and not (src[i] == "*" and src[i + 1] == "/"):
                if src[i] == "\n":
                    out.append("\n")
                i += 1
            if i >= n - 1:
                # Unclosed block comment marker
                out.append("\x00UNCLOSED_COMMENT\x00")
            i += 2
        elif c == '"' or c == "'":
            quote = c
            out.append(" ")
            i += 1
            while i < n:
                if src[i] == "\\":
                    i += 2
                    continue
                if src[i] == quote:
                    i += 1
                    break
                if src[i] == "\n":
                    out.append("\n")
                i += 1
        else:
            out.append(c)
            i += 1
    return "".join(out)


def check_c_balance(clean_src: str, filename: str) -> List[str]:
    errs = []
    if "\x00UNCLOSED_COMMENT\x00" in clean_src:
        errs.append(f"C 注释未闭合: {filename} 存在未关闭的 /* 多行注释")
    brace = 0
    paren = 0
    for ch in clean_src:
        if ch == "{":
            brace += 1
        elif ch == "}":
            brace -= 1
            if brace < 0:
                errs.append(f"C 语法括号失衡: {filename} 出现多余的 '}}'")
                break
        elif ch == "(":
            paren += 1
        elif ch == ")":
            paren -= 1
            if paren < 0:
                errs.append(f"C 语法括号失衡: {filename} 出现多余的 ')'")
                break
    if brace > 0:
        errs.append(f"C 语法括号失衡: {filename} 缺少 {brace} 个 '}}'")
    if paren > 0:
        errs.append(f"C 语法括号失衡: {filename} 缺少 {paren} 个 ')'")
    return errs


def audit_project(project_dir: Path, do_compile: bool = False, strict_compile: bool = False) -> Tuple[List[str], List[str], List[str]]:
    errors: List[str] = []
    warnings: List[str] = []
    passes: List[str] = []

    if not project_dir.is_dir():
        return [f"项目目录不存在: {project_dir}"], [], []

    design_path = project_dir / "design.json"
    if not design_path.is_file():
        return [f"缺少 design.json: {design_path}"], [], []

    design = json.loads(design_path.read_text(encoding="utf-8-sig"))
    d_errs, d_warns, d_passes, meta = check_design(design)
    errors.extend(d_errs)
    warnings.extend(d_warns)
    passes.extend(d_passes)

    # 1. Check build config exists
    build_files = ["platformio.ini", "Makefile", "CMakeLists.txt"]
    has_build = any((project_dir / bf).is_file() for bf in build_files) or bool(list(project_dir.glob("*.ioc")))
    if has_build:
        passes.append("构建配置文件检查通过")
    else:
        errors.append("缺少构建配置文件（需包含 platformio.ini / Makefile / CMakeLists.txt / *.ioc 之一）")

    # 2. Check WIRING_AND_FLASH_GUIDE.md
    guide_path = project_dir / "WIRING_AND_FLASH_GUIDE.md"
    if not guide_path.is_file():
        errors.append("缺少用户交付手册: WIRING_AND_FLASH_GUIDE.md")
    else:
        guide_text = guide_path.read_text(encoding="utf-8-sig")
        for kw, label in [("共地", "供电与共地说明"), ("BOM", "BOM 物料清单"), ("万用表", "上电前安全自检"), ("烧录", "烧录步骤")]:
            if kw not in guide_text:
                errors.append(f"接线手册缺少关键章节: '{label}'（未检出关键词 '{kw}'）")
        missing_in_guide = []
        for item in design.get("pins", []):
            pin = str(item.get("pin", "")).upper().strip()
            if pin and not re.search(rf"\b{re.escape(pin)}\b", guide_text.upper()):
                missing_in_guide.append(pin)
        if missing_in_guide:
            errors.append(f"接线手册遗漏引脚: {', '.join(missing_in_guide)} 未在 WIRING_AND_FLASH_GUIDE.md 中出现！")
        else:
            passes.append(f"接线手册已完整覆盖 design.json 全部 {len(design.get('pins', []))} 个引脚")

        # v7.0: Power rail coverage in WIRING_AND_FLASH_GUIDE.md
        missing_rails = [
            str(r.get("name", "")).strip()
            for r in design.get("power_rails", [])
            if str(r.get("name", "")).strip() and str(r.get("name", "")).strip().upper() not in guide_text.upper()
        ]
        if missing_rails:
            errors.append(f"接线手册遗漏电源轨说明: {', '.join(missing_rails)} 未在 WIRING_AND_FLASH_GUIDE.md 中出现！")
        elif design.get("power_rails"):
            passes.append(f"接线手册已完整覆盖全部 {len(design.get('power_rails', []))} 条电源轨")

        # v7.0: 5V / level-shifter safety note coverage
        has_5v_or_ls = any(
            float(p.get("signal_voltage", 3.3) or 3.3) > 3.6 or bool(p.get("level_shifted", False))
            for p in design.get("pins", [])
        )
        if has_5v_or_ls:
            if not any(kw in guide_text.upper() for kw in ("FT", "5V", "电平转换", "分压")):
                errors.append("接线手册缺少 5V/电平转换安全提示: design.json 含 >3.6V 或 level_shifted 引脚，但手册未提及 FT/5V/电平转换/分压！")
            else:
                passes.append("接线手册已包含 5V FT / 电平转换安全提醒")

    # v7.0: Keil project.uvprojx XML validity & .c file sync check
    uvprojx_path = project_dir / "project.uvprojx"
    if uvprojx_path.is_file():
        try:
            tree = ET.parse(str(uvprojx_path))
            uv_paths = [el.text.replace("\\", "/") for el in tree.getroot().iter("FilePath") if el.text]
            uv_basenames = {Path(p).name for p in uv_paths}
            src_c_names = {p.name for p in (project_dir / "src").rglob("*.c")} if (project_dir / "src").is_dir() else set()
            missing_in_uv = sorted(src_c_names - uv_basenames)
            if missing_in_uv:
                errors.append(f"Keil 工程不同步: 以下 .c 文件未列入 project.uvprojx -> {', '.join(missing_in_uv)}")
            else:
                passes.append(f"Keil project.uvprojx XML 合法且已同步全部 {len(src_c_names)} 个 .c 源文件")
        except ET.ParseError as exc:
            errors.append(f"Keil project.uvprojx XML 解析失败: {exc}")

    # 3. Check board_pins.h consistency
    pin_header = None
    for cand in [project_dir / "src" / "Core" / "board_pins.h", project_dir / "include" / "board_pins.h"]:
        if cand.is_file():
            pin_header = cand
            break
    if pin_header is None:
        errors.append("缺少统一硬件真源文件: src/Core/board_pins.h（或 include/board_pins.h）")
    else:
        bp_text = pin_header.read_text(encoding="utf-8-sig")
        bp_pairs: Set[Tuple[str, str]] = set()
        port_defs: Dict[str, str] = {}
        pin_defs: Dict[str, str] = {}
        for mm in re.finditer(r"#define\s+(\w+)_PORT\s+GPIO([A-G])\b", bp_text):
            port_defs[mm.group(1)] = f"P{mm.group(2)}"
        for mm in re.finditer(r"#define\s+(\w+)_PIN\s+(?:GPIO_PIN_|GPIO_Pin_)(\d+)\b", bp_text):
            pin_defs[mm.group(1)] = mm.group(2)
        for k, pv in port_defs.items():
            if k in pin_defs:
                bp_pairs.add((pv, pin_defs[k]))
        # Fallback: only pair same-line GPIOx + GPIO_Pin_y (never cross unrelated macro lines!)
        for line in bp_text.splitlines():
            for mp in re.finditer(r"\bGPIO([A-G])\b", line):
                pv = f"P{mp.group(1)}"
                for mn in re.finditer(r"\b(?:GPIO_PIN_|GPIO_Pin_)(\d+)\b", line):
                    bp_pairs.add((pv, mn.group(1)))
        missing_in_hdr = []
        for item in design.get("pins", []):
            pin = str(item.get("pin", "")).upper().strip()
            m = re.match(r"^(P[A-G])(\d+)$", pin)
            if not m:
                continue
            port, num = m.group(1), m.group(2)
            if (port, num) not in bp_pairs:
                missing_in_hdr.append(pin)
        if missing_in_hdr:
            errors.append(f"board_pins.h 与 design.json 不一致，缺少成对引脚定义: {', '.join(missing_in_hdr)}")
        else:
            passes.append("board_pins.h 成对引脚定义与 design.json 100% 一致")

    # 4. Scan all C/H source files
    src_files = sorted(list(project_dir.rglob("*.c")) + list(project_dir.rglob("*.h")))
    if not src_files:
        errors.append("项目内未发现任何 .c/.h 源码文件")
        return errors, warnings, passes

    all_code_concat = []
    all_c_concat = []
    forbidden_re = re.compile(r"TODO|FIXME|TBD|待补充|请自行实现")
    delay_re = re.compile(r"(?:HAL_Delay|BSP_DelayMs|Delay_ms|delay_ms)\s*\(\s*(\d+)U?\s*\)")
    for sf in src_files:
        raw = sf.read_text(encoding="utf-8-sig")
        rel = sf.relative_to(project_dir)
        all_code_concat.append(raw)
        if sf.suffix == ".c":
            all_c_concat.append(raw)

        # Forbidden placeholders
        for m in forbidden_re.finditer(raw):
            errors.append(f"发现占位符/未完成标记 '{m.group(0)}' in {rel}")

        # Header guard check
        if sf.suffix == ".h":
            if not (re.search(r"^\s*#ifndef\s+\w+", raw, re.M) and re.search(r"^\s*#define\s+\w+", raw, re.M) and re.search(r"^\s*#endif", raw, re.M)):
                errors.append(f"头文件缺少 #ifndef/#define/#endif 保护: {rel}")

        # Syntax balance check
        clean = strip_c_comments_and_strings(raw)
        errors.extend(check_c_balance(clean, str(rel)))

        # Blocking delay in main.c while(1) and app_main.c App_Task()
        if sf.name == "main.c":
            wm = re.search(r"while\s*\(\s*1\s*\)\s*\{", clean)
            if wm:
                loop_body = clean[wm.start():]
                for dm in delay_re.finditer(loop_body):
                    ms = int(dm.group(1))
                    if ms >= 500:
                        errors.append(f"主循环阻塞风险: {rel} 的 while(1) 中发现长阻塞延时 {ms}ms（>=500ms）")
        if sf.name == "app_main.c":
            am = re.search(r"\bApp_Task\s*\([^)]*\)\s*\{", clean)
            if am:
                task_body = clean[am.start():]
                for dm in delay_re.finditer(task_body):
                    ms = int(dm.group(1))
                    if ms >= 500:
                        errors.append(f"主循环阻塞风险: {rel} 的 App_Task() 中发现长阻塞延时 {ms}ms（>=500ms）")

    joined = "\n".join(all_code_concat)
    joined_c = "\n".join(all_c_concat)

    # 5. Semantic safety checks derived from design.json
    if meta["jtag_gpio_pins"]:
        if not ("NOJTAG" in joined or "SWJ_CFG" in joined or "DisableJTAG" in joined or "SWJ_JTAGDisable" in joined):
            errors.append(
                f"缺少关闭 JTAG 代码: 项目将 {', '.join(sorted(meta['jtag_gpio_pins']))} 用作 GPIO/外设，"
                "但源码中未发现 __HAL_AFIO_REMAP_SWJ_NOJTAG / GPIO_Remap_SWJ_JTAGDisable 配置！"
            )
        else:
            passes.append("已检测到关闭 JTAG（保留 SWD）保护代码")

    for r_periph in sorted(meta["remapped_periphs"]):
        hints = REMAP_MACRO_HINTS.get(r_periph, [])
        if hints and not any(h in joined for h in hints):
            errors.append(f"缺少 AFIO 重映射代码: {r_periph} 使用了重映射引脚，但源码未调用 {hints}")
        else:
            passes.append(f"已检测到 {r_periph} 重映射配置代码")

    if meta["has_pwm_or_actuator"]:
        # Verify real runtime safe-off inside .c source files (not just #define ACTUATOR_SAFE_OFF in header)
        if not re.search(
            r"CCR[1-4]\s*=\s*0|Pulse\s*=\s*0|TIM_Pulse\s*=\s*0|SET_COMPARE\([^,]+,\s*[^,]+,\s*0\)|"
            r"BSP_PWM_SetCompare\([^,]+,\s*[^,]+,\s*0|BSP_Stepper4_CoilOff\s*\(|"
            r"App_SafeOff\s*\(|GPIO_ResetBits\s*\(|HAL_GPIO_WritePin\s*\(",
            joined_c,
        ):
            errors.append("缺少执行机构上电安全态: 检测到 PWM/电机/继电器，但 .c 源码未显式初始化安全关闭态 (CCR=0/Pulse=0/CoilOff/ResetBits)")
        else:
            passes.append("已检测到执行机构上电安全初值保护")

    if meta["has_uart_rx"]:
        if "ORE" not in joined:
            errors.append("缺少串口 ORE 溢出错误处理: 存在 UART RX，但源码未检出 ORE 标志清理逻辑")
        else:
            passes.append("已检测到串口 ORE 溢出保护逻辑")

    if meta["has_rs485"]:
        if not re.search(r"UART_FLAG_TC|USART_SR_TC|USART_FLAG_TC|FLAG_TC", joined):
            errors.append("缺少 RS-485 方向切换保护: 存在 RS-485，但源码未等待 TC (发送完成) 再切换 DE/RE！")
        else:
            passes.append("已检测到 RS-485 TC 发送完成保护")

    # v2.1: Advanced timer TIM1 PWM requires BDTR.MOE enable
    uses_tim1_pwm = any(
        str(p.get("af", "")).upper().startswith("TIM1_CH") and p.get("pwm_freq_hz") is not None
        for p in design.get("pins", [])
    )
    if uses_tim1_pwm:
        if not re.search(r"TIM_BDTR_MOE|__HAL_TIM_MOE_ENABLE|TIM_CtrlPWMOutputs", joined):
            errors.append("缺少 TIM1 主输出使能 (MOE): 高级定时器 TIM1 输出 PWM 必须置位 BDTR.MOE=1，否则引脚无波形！")
        else:
            passes.append("已检测到高级定时器 TIM1 BDTR.MOE / TIM_CtrlPWMOutputs 主输出使能代码")

    # v3.0: Anti-skeleton (anti-shell) real driver audit
    if re.search(r"\(void\)\s*oc\s*;|void\s+BSP_UartPollError\s*\(\s*void\s*\)\s*\{\s*\}", joined):
        errors.append("检测到空壳伪代码: 源码存在 '(void)oc;' 或空函数体，严禁输出假驱动！")
    if not re.search(r"\b(?:GPIO_Init|HAL_GPIO_Init)\s*\(", joined):
        errors.append("反空壳失败: 源码未调用真实的 GPIO_Init() / HAL_GPIO_Init()！")
    else:
        passes.append("反空壳检查: 存在真实 GPIO 硬件初始化")

    is_f407_proj = "STM32F407" in str(design.get("mcu", "")).upper()
    periph_set = {str(p).upper().strip() for p in design.get("peripherals", [])}
    req_calls = [
        (lambda ps: any(x.startswith("USART") or x.startswith("UART") for x in ps), r"\b(?:USART_Init|HAL_UART_Init|BSP_UART1_Init|BSP_UART2_Init|BSP_UART3_Init)\s*\(", "USART/UART"),
        (lambda ps: any(x.startswith("TIM") for x in ps), r"\b(?:TIM_TimeBaseInit|HAL_TIM_Base_Init|HAL_TIM_PWM_Init|BSP_PWM_InitChannel|BSP_TIM1_CompDeadTime_Init|BSP_Encoder_Init)\s*\(", "TIM"),
        (lambda ps: any(x.startswith("ADC") for x in ps), r"\b(?:ADC_Init|HAL_ADC_Init|BSP_ADC1_DMA_Init)\s*\(", "ADC"),
        (lambda ps: any(x.startswith("SPI") for x in ps), r"\b(?:SPI_Init|HAL_SPI_Init|BSP_SPI1_Init)\s*\(", "SPI"),
        (lambda ps: any(x.startswith("I2C") for x in ps), r"\b(?:I2C_Init|HAL_I2C_Init|BSP_I2C_Soft_Init|BSP_I2C_Bus_Init)\s*\(", "I2C"),
        (lambda ps: any(x.startswith("CAN") for x in ps), r"\b(?:CAN_Init|HAL_CAN_Init|BSP_CAN1_Init500k)\s*\(", "CAN"),
    ]
    for pred, pat, label in req_calls:
        if pred(periph_set):
            if not re.search(pat, joined):
                errors.append(f"反空壳失败: design.json 启用了 {label}，但源码未包含对应的真实外设初始化调用！")
            else:
                passes.append(f"反空壳检查: 已确认真实 {label} 初始化调用")
    if design.get("dma_requests"):
        if not re.search(r"\b(?:DMA_Init|HAL_DMA_Init|DMA2_Stream0)\b", joined):
            errors.append("反空壳失败: design.json 启用了 DMA 请求，但源码未包含真实 DMA 初始化调用！")
        else:
            passes.append("反空壳检查: 已确认真实 DMA 初始化调用")
    if any(x.startswith("ADC") for x in periph_set) and not is_f407_proj:
        if not re.search(r"\b(?:ADC_StartCalibration|HAL_ADCEx_Calibration_Start)\s*\(", joined):
            errors.append("缺少 ADC 硬件自校准: STM32F1 必须在 ADC_Cmd 后执行 ADC_StartCalibration()！")
        else:
            passes.append("已检测到 ADC 硬件自校准调用")
    elif any(x.startswith("ADC") for x in periph_set) and is_f407_proj:
        passes.append("F407 ADC 出厂已硬件校准（RM0090 无 ADCAL 位，跳过 F1 校准检查）")

    # v4.0: Runtime safety-net checks (IWDG watchdog, HardFault safe-off, POST self-test)
    if re.search(r"\b(?:BSP_IWDG_Init|IWDG_Enable|HAL_IWDG_Init)\s*\(", joined):
        passes.append("运行时兜底: 已启用 IWDG 独立看门狗守护")
    else:
        warnings.append("运行时兜底建议: 未检测到 IWDG 独立看门狗，建议接入 bsp_watchdog 防止电磁干扰死机")

    if re.search(r"\bHardFault_Handler\s*\(", joined):
        passes.append("运行时兜底: 已自定义 HardFault_Handler 安全关断陷阱")
    else:
        warnings.append("运行时兜底建议: 未检测到自定义 HardFault_Handler 安全关断，建议接入 bsp_fault 防飞车")

    if re.search(r"\bBSP_SelfTest_RunPOST\s*\(", joined):
        passes.append("运行时兜底: 已接入开机 POST 自检与串口诊断 CLI")
    else:
        warnings.append("运行时兜底建议: 未检测到开机 POST 自检，建议接入 bsp_selftest 方便实物排错")

    # v5.0/v6.0: Requirement Traceability Matrix Audit (ensures none of 15-30 complex requirements are dropped!)
    reqs = design.get("requirements", [])
    if reqs:
        guide_raw = guide_path.read_text(encoding="utf-8-sig") if guide_path.is_file() else ""
        rail_names = {str(r.get("name", "")).upper().strip() for r in design.get("power_rails", [])}
        seen_ids: Set[str] = set()
        dup_ids: List[str] = []
        missing_in_doc = []
        missing_in_code = []
        missing_in_rails = []
        for rq in reqs:
            rid = str(rq.get("id", "")).strip()
            sym = str(rq.get("code_symbol", "")).strip()
            rname = str(rq.get("rail_name", "")).upper().strip()
            if rid:
                if rid in seen_ids:
                    dup_ids.append(rid)
                seen_ids.add(rid)
                if rid not in guide_raw:
                    missing_in_doc.append(rid)
            if not sym and not rname:
                warnings.append(f"需求 {rid or '?'} 未指定 code_symbol 或 rail_name，无法自动追踪落地情况")
            if rname:
                if rname not in rail_names:
                    missing_in_rails.append(f"{rid}({rname})")
            elif sym and sym not in joined:
                missing_in_code.append(f"{rid}({sym})")
        if dup_ids:
            errors.append(f"需求 ID 重复: {', '.join(dup_ids)}")
        if missing_in_doc:
            errors.append(f"需求追踪漏文档: 以下需求 ID 未在 WIRING_AND_FLASH_GUIDE.md 列出 -> {', '.join(missing_in_doc)}")
        if missing_in_code:
            errors.append(f"需求追踪漏代码: 以下需求符号未在源码中实现 -> {', '.join(missing_in_code)}")
        if missing_in_rails:
            errors.append(f"需求追踪漏电源轨: 以下硬件供电需求未在 design.json power_rails 定义 -> {', '.join(missing_in_rails)}")
        if not dup_ids and not missing_in_doc and not missing_in_code and not missing_in_rails:
            passes.append(f"需求逐条追踪审计通过: 全部 {len(reqs)}/{len(reqs)} 项需求均已落地到文档、电源轨与源码！")

    # v2.1/v6.0: WS2812B buffer sizing check (run BEFORE compile to fail fast)
    ws_count = int(design.get("ws2812_count", 0) or 0)
    if ws_count > 0:
        min_slots = ws_count * 24 + 50
        bm = re.search(r"WS2812_LED_COUNT\s+(\d+)|s_ws2812_buf\[\s*(\d+)\s*(?:\*\s*(\d+))?\s*\+\s*(\d+)\s*\]", joined)
        if bm:
            if bm.group(1):
                got_leds = int(bm.group(1))
                if got_leds < ws_count:
                    errors.append(f"WS2812B 灯珠数不匹配: 代码定义 {got_leds} < design.json 要求 {ws_count}！")
                else:
                    passes.append(f"WS2812B 灯珠数量检查通过 ({got_leds} 颗)")
            else:
                a = int(bm.group(2))
                b = int(bm.group(3)) if bm.group(3) else 1
                c = int(bm.group(4))
                got_slots = a * b + c
                if got_slots < min_slots:
                    errors.append(f"WS2812B DMA 缓冲区过小: 代码 {got_slots} 槽位 < 所需 {min_slots} ({ws_count}×24+50)！")
                else:
                    passes.append(f"WS2812B DMA 缓冲区容量通过 ({got_slots} >= {min_slots})")
        else:
            warnings.append(f"design.json 声明 ws2812_count={ws_count}，但未识别到标准 WS2812 缓冲区宏/定义，请人工核对容量 >= {min_slots}")

    # v4.0: Real Keil ARMCC compilation gate (--compile) with graceful fallback
    if do_compile and not errors:
        build_script = Path(__file__).resolve().parent / "stm32_keil_build.py"
        if not build_script.is_file():
            errors.append(f"找不到编译引擎脚本: {build_script}")
        else:
            import importlib.util
            spec = importlib.util.spec_from_file_location("stm32_keil_build", str(build_script))
            mod = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(mod)
            probe = mod.probe_toolchains()
            if not probe["keil_found"]:
                msg = f"未检测到本地 Keil ARMCC（当前等级: {probe['tier']}），已降级为静态反空壳审计"
                if strict_compile:
                    errors.append(f"strict-compile 失败: {msg}")
                else:
                    warnings.append(msg)
            else:
                b_ok, rep = mod.build_project(project_dir)
                if not b_ok:
                    for be in rep["errors"]:
                        errors.append(f"ARMCC 真编译/链接失败: {be}")
                else:
                    f_lim = rep.get("flash_limit", 65536)
                    s_lim = rep.get("sram_limit", 20480)
                    passes.append(
                        f"ARMCC 5.06 真编译通过: {rep['compiled_files']} 个 .c 文件, "
                        f"Flash={rep['flash_bytes']}/{f_lim} B ({rep['flash_bytes']*100.0/f_lim:.1f}%), "
                        f"SRAM={rep['sram_bytes']}/{s_lim} B ({rep['sram_bytes']*100.0/s_lim:.1f}%)"
                    )
                    passes.append(
                        f"已真实产出可烧录固件: firmware.hex ({rep['hex_bytes']} B), firmware.bin ({rep['bin_bytes']} B)"
                    )
                    bv = rep.get("binary_verify", {})
                    if bv:
                        passes.append(
                            f"二进制向量表/HEX 校验通过: MSP={bv['msp_hex']}, Reset={bv['reset_hex']}, "
                            f"HardFault={bv['hardfault_hex']}, {bv['hex_records']} 条 HEX 校验和全通过"
                        )
                    for bw in rep["warnings"]:
                        warnings.append(f"ARMCC Warning: {bw}")

    if not errors:
        passes.append(f"全项目交叉审计通过（共扫描 {len(src_files)} 个 .c/.h 文件，0 Errors）！")

    return errors, warnings, passes


# =============================================================================
# Hardware Calculators
# =============================================================================
def calc_pwm(tim: str, sysclk_hz: float, apb1_div: int, target_freq: float, center_aligned: bool = False, apb2_div: int = 1) -> int:
    tim_u = tim.upper()
    is_apb1_tim = tim_u in ("TIM2", "TIM3", "TIM4", "TIM5", "TIM6", "TIM7")
    if is_apb1_tim:
        pclk1 = sysclk_hz / apb1_div
        tim_clk = pclk1 if apb1_div == 1 else pclk1 * 2
        clk_note = f"APB1(÷{apb1_div}) → 自动×2 = {tim_clk/1e6:.3f} MHz" if apb1_div != 1 else f"APB1(÷1) = {tim_clk/1e6:.3f} MHz"
    else:
        pclk2 = sysclk_hz / apb2_div
        tim_clk = pclk2 if apb2_div == 1 else pclk2 * 2
        clk_note = f"APB2(÷{apb2_div}) → 自动×2 = {tim_clk/1e6:.3f} MHz" if apb2_div != 1 else f"APB2 = {tim_clk/1e6:.3f} MHz"

    if center_aligned:
        # Center-aligned: f_pwm = tim_clk / (2 * (PSC+1) * ARR)
        total_div = tim_clk / (2.0 * target_freq)
        psc = max(0, math.ceil(total_div / 65535.0) - 1)
        arr = max(1, min(65535, round(total_div / (psc + 1))))
        actual_freq = tim_clk / (2.0 * (psc + 1) * arr)
        mode_label = "Center-Aligned (中心对齐)"
        res_max = arr
    else:
        total_div = tim_clk / target_freq
        psc = max(0, math.ceil(total_div / 65536.0) - 1)
        arr = round(total_div / (psc + 1)) - 1
        arr = max(1, min(65535, arr))
        actual_freq = tim_clk / ((psc + 1) * (arr + 1))
        mode_label = "Edge-Aligned (边沿对齐)"
        res_max = arr + 1

    err_pct = (actual_freq - target_freq) / target_freq * 100.0
    res_bits = math.log2(res_max)

    print(f"=== PWM 参数精确计算 ({tim_u}, {mode_label}) ===")
    print(f"定时器实际输入时钟: {clk_note}")
    print(f"目标频率: {target_freq:.2f} Hz")
    print(f"推荐寄存器值: PSC = {psc} (分频 {psc+1}), ARR = {arr}")
    print(f"实际输出频率: {actual_freq:.2f} Hz (误差: {err_pct:+.4f}%)")
    print(f"占空比分辨率: 0 ~ {res_max} (等效 {res_bits:.2f} bit)")
    print("提醒: 务必开启 ARPE 与 OCxPE 阴影预装载，上电默认 CCR = 0（安全关断）。")
    return 0


def calc_deadtime(target_ns: float, sysclk_hz: float = 72e6) -> int:
    """Compute RM0008 TIM1->BDTR.DTG[7:0] exact 4-range dead-time byte (CKD=00)."""
    t_dts_ns = 1e9 / sysclk_hz
    candidates: List[Tuple[int, float]] = []
    # Range 0: DTG[7]=0 -> DT = DTG * t_DTS (0..127)
    for dtg in range(0x00, 0x80):
        candidates.append((dtg, dtg * t_dts_ns))
    # Range 1: DTG[7:6]=10 -> DT = (64 + DTG[5:0]) * 2 * t_DTS (0x80..0xBF)
    for dtg in range(0x80, 0xC0):
        candidates.append((dtg, (64 + (dtg & 0x3F)) * 2.0 * t_dts_ns))
    # Range 2: DTG[7:5]=110 -> DT = (32 + DTG[4:0]) * 8 * t_DTS (0xC0..0xDF)
    for dtg in range(0xC0, 0xE0):
        candidates.append((dtg, (32 + (dtg & 0x1F)) * 8.0 * t_dts_ns))
    # Range 3: DTG[7:5]=111 -> DT = (32 + DTG[4:0]) * 16 * t_DTS (0xE0..0xFF)
    for dtg in range(0xE0, 0x100):
        candidates.append((dtg, (32 + (dtg & 0x1F)) * 16.0 * t_dts_ns))

    # Pick smallest error (tie-break to >= target for safety)
    best_dtg, best_ns = min(candidates, key=lambda x: (abs(x[1] - target_ns), 0 if x[1] >= target_ns else 1))
    err_pct = ((best_ns - target_ns) / target_ns * 100.0) if target_ns > 0 else 0.0
    print("=== TIM1 硬件死区寄存器 BDTR.DTG 计算 (RM0008, CKD=DIV1) ===")
    print(f"SYSCLK = {sysclk_hz/1e6:.2f} MHz | t_DTS = {t_dts_ns:.3f} ns | 目标死区 = {target_ns:.1f} ns")
    print(f"推荐 DTG = 0x{best_dtg:02X} ({best_dtg}) -> 实际死区 = {best_ns:.1f} ns (误差: {err_pct:+.2f}%)")
    return 0


def calc_can_timing(apb1_hz: float, baud: float) -> int:
    """Search bxCAN (prescaler, BS1, BS2) targeting 75%~87.5% sample point."""
    best = None
    for presc in range(1, 1025):
        total_tq_f = apb1_hz / (presc * baud)
        total_tq = round(total_tq_f)
        if total_tq < 4 or total_tq > 25:
            continue
        actual_baud = apb1_hz / (presc * total_tq)
        baud_err = abs(actual_baud - baud) / baud * 100.0
        if baud_err > 0.5:
            continue
        for bs2 in range(1, 9):
            bs1 = total_tq - 1 - bs2
            if bs1 < 1 or bs1 > 16:
                continue
            sp = (1.0 + bs1) / total_tq * 100.0
            # Prefer CiA 301 / ISO 11898 sample point ~80% (75%..87.5%)
            score = (baud_err * 50.0) + abs(sp - 80.0)
            if best is None or score < best[0]:
                best = (score, presc, bs1, bs2, total_tq, actual_baud, baud_err, sp)
    print("=== bxCAN 位时序参数计算 (ISO 11898 / CiA 301) ===")
    print(f"APB1 = {apb1_hz/1e6:.2f} MHz | 目标波特率 = {baud:.0f} bps")
    if best is None:
        print("[ERROR] 未找到误差 <=0.5% 的合法 (Prescaler, BS1, BS2) 组合！")
        return 1
    _, presc, bs1, bs2, tq, act, err_p, sp = best
    print(f"推荐配置: CAN_Prescaler = {presc}, CAN_BS1 = CAN_BS1_{bs1}tq, CAN_BS2 = CAN_BS2_{bs2}tq, CAN_SJW = CAN_SJW_1tq (总 {tq} tq)")
    print(f"实际波特率: {act:.1f} bps (误差: {err_p:.4f}%) | 采样点: {sp:.1f}%")
    return 0


def calc_uart(pclk_hz: float, baud: float) -> int:
    usartdiv = pclk_hz / (16.0 * baud)
    mantissa = int(usartdiv)
    fraction = round((usartdiv - mantissa) * 16.0)
    if fraction == 16:
        mantissa += 1
        fraction = 0
    brr = (mantissa << 4) | fraction
    actual_baud = pclk_hz / (16.0 * (mantissa + fraction / 16.0))
    err_pct = (actual_baud - baud) / baud * 100.0
    print("=== UART / USART_BRR 计算 (16 倍过采样) ===")
    print(f"PCLK: {pclk_hz/1e6:.3f} MHz | 目标波特率: {baud:.0f} bps")
    print(f"USARTDIV = {usartdiv:.6f} -> Mantissa = {mantissa} (0x{mantissa:X}), Fraction = {fraction} (0x{fraction:X})")
    print(f"USART->BRR = 0x{brr:04X}")
    print(f"实际波特率 = {actual_baud:.2f} bps (误差: {err_pct:+.4f}%)")
    if abs(err_pct) > 2.0:
        print("[WARN] 波特率误差 > 2%，通信极易出现帧错误或乱码！")
    return 0


def calc_adc_settling(r_ain: float, adc_clk_hz: float, r_adc: float = 1000.0, c_adc_pf: float = 8.0) -> int:
    tau = (r_ain + r_adc) * (c_adc_pf * 1e-12)
    t_min = math.log(2 ** 13) * tau
    cycles_min = t_min * adc_clk_hz
    f1_smp_options = [1.5, 7.5, 13.5, 28.5, 41.5, 55.5, 71.5, 239.5]
    rec = next((c for c in f1_smp_options if c >= cycles_min), None)
    print("=== SAR ADC 0.5 LSB 采样时间推导 (12-bit) ===")
    print(f"外部源阻抗 R_AIN = {r_ain:.1f} Ω | R_ADC = {r_adc:.1f} Ω | C_ADC = {c_adc_pf:.1f} pF")
    print(f"RC 时间常数 τ = {tau*1e9:.2f} ns | 9.01τ = {t_min*1e6:.3f} μs")
    print(f"ADCCLK = {adc_clk_hz/1e6:.2f} MHz -> 最少需要 {cycles_min:.2f} 个周期")
    if rec is not None:
        total_us = (rec + 12.5) / adc_clk_hz * 1e6
        print(f"推荐 STM32F1 最小安全档位: SMP = {rec} 周期 (总转换时间 ≈ {total_us:.2f} μs)")
    else:
        print("[ERROR] 外部源阻抗过高，连最大 239.5 周期都充不满！请降低阻值或加运放电压跟随器！")
    return 0


def calc_i2c_pullup(vdd: float, cb_pf: float, fast_mode: bool) -> int:
    r_min = (vdd - 0.4) / 0.003
    tr_max = 300e-9 if fast_mode else 1000e-9
    r_max = tr_max / (0.8473 * (cb_pf * 1e-12))
    std_vals = [1000, 1500, 2200, 3300, 4700, 6800, 10000]
    candidates = [r for r in std_vals if r_min <= r <= r_max]
    mode_str = "Fast Mode 400kHz (tr<=300ns)" if fast_mode else "Standard Mode 100kHz (tr<=1000ns)"
    print(f"=== I2C 上拉电阻边界计算 ({mode_str}) ===")
    print(f"VDD = {vdd:.2f} V | Cb = {cb_pf:.1f} pF | Rp ∈ [{r_min:.0f}, {r_max:.0f}] Ω")
    if candidates:
        preferred = 4700 if 4700 in candidates else candidates[len(candidates) // 2]
        print(f"推荐标准阻值范围: {candidates} Ω (首选 {preferred} Ω)")
    else:
        print("[ERROR] 无满足条件的标准阻值！总线电容过大，请减设备或加缓冲器！")
    return 0


def calc_ldo_thermal(vin: float, vout: float, current_ma: float, theta_ja: float, ta: float) -> int:
    p_loss = (vin - vout) * (current_ma / 1000.0)
    tj = ta + p_loss * theta_ja
    print("=== LDO 功耗与结温安全核算 ===")
    print(f"Vin = {vin:.2f} V -> Vout = {vout:.2f} V | 负载 = {current_ma:.1f} mA | P = {p_loss:.3f} W | TJ = {tj:.1f} °C")
    if tj >= 125.0:
        print("[ERROR] 结温严重超标 (>=125°C)，必过热保护或烧毁！必须改用 DC-DC Buck！")
    elif tj >= 100.0:
        print("[WARN] 结温偏高 (100~125°C)，需加大散热或优先改用 Buck。")
    else:
        print("[PASS] LDO 散热安全裕度充足。")
    return 0


def calc_pll(mcu: str, hse_mhz: float, target_sysclk_mhz: float) -> int:
    m = mcu.upper()
    if "F4" in m:
        print(f"=== STM32F407 PLL 精确计算 (HSE={hse_mhz} MHz → 目标 {target_sysclk_mhz} MHz) ===")
        best = None
        for pllm in range(2, 64):
            vco_in = hse_mhz / pllm
            if not (1.0 <= vco_in <= 2.0):
                continue
            for pllp in (2, 4, 6, 8):
                plln_f = target_sysclk_mhz * pllp / vco_in
                plln = round(plln_f)
                if not (50 <= plln <= 432):
                    continue
                vco_out = vco_in * plln
                if not (100.0 <= vco_out <= 432.0):
                    continue
                sys_act = vco_out / pllp
                if abs(sys_act - target_sysclk_mhz) > 0.05:
                    continue
                pllq = max(2, min(15, round(vco_out / 48.0)))
                usb_act = vco_out / pllq
                score = abs(sys_act - target_sysclk_mhz) * 100.0 + abs(usb_act - 48.0) * 10.0 + abs(vco_in - 1.0)
                if best is None or score < best[0]:
                    best = (score, pllm, plln, pllp, pllq, sys_act, usb_act, vco_out)
        if best is None:
            print("[ERROR] 未找到合法 F407 PLL 组合！")
            return 1
        _, pllm, plln, pllp, pllq, sys_a, usb_a, vco_o = best
        print(f"推荐配置: PLLM = {pllm}, PLLN = {plln}, PLLP = {pllp}, PLLQ = {pllq} (VCO = {vco_o:.2f} MHz)")
        print(f"实际频率: SYSCLK = {sys_a:.2f} MHz | USB/SDIO = {usb_a:.2f} MHz")
        return 0
    print(f"=== STM32F103 PLL 精确计算 (HSE={hse_mhz} MHz → 目标 {target_sysclk_mhz} MHz) ===")
    for mul in range(2, 17):
        if abs(hse_mhz * mul - target_sysclk_mhz) < 0.01:
            usb_ok = "48.00 MHz (÷1.5 合法)" if abs(target_sysclk_mhz / 1.5 - 48.0) < 0.05 else f"{target_sysclk_mhz/1.5:.2f} MHz (非48MHz!)"
            print(f"推荐配置: PLLMUL = {mul} (×{mul}) -> SYSCLK = {hse_mhz*mul:.2f} MHz | USB = {usb_ok}")
            return 0
    print("[ERROR] 未找到整数倍频组合！")
    return 1


def calc_divider(vin: float, vout_max: float = 3.0) -> int:
    e24 = [1.0, 1.1, 1.2, 1.3, 1.5, 1.6, 1.8, 2.0, 2.2, 2.4, 2.7, 3.0,
           3.3, 3.6, 3.9, 4.3, 4.7, 5.1, 5.6, 6.2, 6.8, 7.5, 8.2, 9.1]
    resistors = [v * m for m in (100, 1000, 10000, 100000) for v in e24]
    best = None
    for r1 in resistors:
        for r2 in resistors:
            vout = vin * r2 / (r1 + r2)
            req = (r1 * r2) / (r1 + r2)
            if vout > vout_max or req > 10000.0:
                continue
            i_ma = vin / (r1 + r2) * 1000.0
            if i_ma > 5.0:
                continue
            score = (vout_max - vout) * 100.0 + i_ma * 2.0
            if best is None or score < best[0]:
                best = (score, r1, r2, vout, req, i_ma)
    print(f"=== ADC 电阻分压计算 (Vin={vin:.2f}V, Vout<={vout_max:.2f}V, Req<=10kΩ) ===")
    if best is None:
        print("[ERROR] 未找到满足条件的 E24 分压组合！")
        return 1
    _, r1, r2, vout, req, i_ma = best
    print(f"推荐 E24 组合: R1(上臂) = {r1:.0f} Ω, R2(下臂) = {r2:.0f} Ω")
    print(f"满量程输出 Vout = {vout:.3f} V | 等效源阻抗 Req = {req:.0f} Ω | 静态电流 = {i_ma:.2f} mA")
    print("提醒: R2 两端并 10nF 滤波电容 + BAT54S 钳位二极管至 3.3V/GND。")
    return 0


def print_report(title: str, errors: List[str], warnings: List[str], passes: List[str]) -> int:
    print(f"=== {title} ===")
    for p in passes:
        print(f"[PASS]  {p}")
    for w in warnings:
        print(f"[WARN]  {w}")
    for e in errors:
        print(f"[ERROR] {e}")
    print(f"--- 统计: {len(errors)} Error(s), {len(warnings)} Warning(s), {len(passes)} Pass(es) ---")
    return 1 if errors else 0


def main() -> int:
    parser = argparse.ArgumentParser(description="STM32 Turnkey Design Checker, Calculator & Auditor v9.0")
    sub = parser.add_subparsers(dest="cmd", required=True)

    p_chk = sub.add_parser("check", help="Validate design JSON")
    g_src = p_chk.add_mutually_exclusive_group(required=True)
    g_src.add_argument("--file", help="Path to design JSON file")
    g_src.add_argument("--stdin", action="store_true", help="Read design JSON from stdin")

    p_aud = sub.add_parser("audit", help="Full mechanical cross-audit of a generated turnkey project")
    p_aud.add_argument("--project", required=True, help="Path to project directory")
    p_aud.add_argument("--compile", action="store_true", help="Also run real Keil ARMCC 5.06 compile & link to firmware.hex/.bin")
    p_aud.add_argument("--strict-compile", action="store_true", help="Fail (ERROR) if no local Keil ARMCC toolchain is found")

    p_calc = sub.add_parser("calc", help="Run exact hardware calculations")
    p_calc.add_argument("--pwm", action="store_true")
    p_calc.add_argument("--center-aligned", action="store_true")
    p_calc.add_argument("--tim", default="TIM2")
    p_calc.add_argument("--sysclk", type=float, default=72e6)
    p_calc.add_argument("--apb1-div", type=int, default=2)
    p_calc.add_argument("--apb2-div", type=int, default=1)
    p_calc.add_argument("--freq", type=float, default=1000.0)
    p_calc.add_argument("--deadtime", action="store_true")
    p_calc.add_argument("--ns", type=float, default=500.0)
    p_calc.add_argument("--can", action="store_true")
    p_calc.add_argument("--apb1", type=float, default=36e6)
    p_calc.add_argument("--uart", action="store_true")
    p_calc.add_argument("--pclk", type=float, default=72e6)
    p_calc.add_argument("--baud", type=float, default=115200.0)
    p_calc.add_argument("--adc-settling", action="store_true")
    p_calc.add_argument("--r-ain", type=float, default=10000.0)
    p_calc.add_argument("--adc-clk", type=float, default=12e6)
    p_calc.add_argument("--i2c-pullup", action="store_true")
    p_calc.add_argument("--vdd", type=float, default=3.3)
    p_calc.add_argument("--cb-pf", type=float, default=100.0)
    p_calc.add_argument("--fast-mode", action="store_true")
    p_calc.add_argument("--ldo-thermal", action="store_true")
    p_calc.add_argument("--vin", type=float, default=5.0)
    p_calc.add_argument("--vout", type=float, default=3.3)
    p_calc.add_argument("--current-ma", type=float, default=200.0)
    p_calc.add_argument("--theta-ja", type=float, default=60.0)
    p_calc.add_argument("--ta", type=float, default=25.0)
    p_calc.add_argument("--pll", action="store_true")
    p_calc.add_argument("--mcu", default="F407")
    p_calc.add_argument("--hse", type=float, default=8.0)
    p_calc.add_argument("--divider", action="store_true")
    p_calc.add_argument("--vout-max", type=float, default=3.0)

    args = parser.parse_args()

    if args.cmd == "check":
        raw = sys.stdin.read() if args.stdin else Path(args.file).read_text(encoding="utf-8-sig")
        errors, warnings, passes, _ = check_design(json.loads(raw))
        return print_report("STM32 交钥匙设计自动化防呆校验报告 v9.0", errors, warnings, passes)

    if args.cmd == "audit":
        errors, warnings, passes = audit_project(Path(args.project), do_compile=args.compile, strict_compile=args.strict_compile)
        return print_report(f"STM32 交钥匙工程机械交叉审计报告 v9.0 ({args.project})", errors, warnings, passes)

    if args.cmd == "calc":
        ran = False
        rc = 0
        if args.pwm:
            rc |= calc_pwm(args.tim, args.sysclk, args.apb1_div, args.freq, args.center_aligned, args.apb2_div); ran = True
        if args.deadtime:
            rc |= calc_deadtime(args.ns, args.sysclk); ran = True
        if args.can:
            can_baud = args.baud if args.baud != 115200.0 else 500000.0
            rc |= calc_can_timing(args.apb1, can_baud); ran = True
        if args.uart:
            rc |= calc_uart(args.pclk, args.baud); ran = True
        if args.adc_settling:
            rc |= calc_adc_settling(args.r_ain, args.adc_clk); ran = True
        if args.i2c_pullup:
            rc |= calc_i2c_pullup(args.vdd, args.cb_pf, args.fast_mode); ran = True
        if args.ldo_thermal:
            rc |= calc_ldo_thermal(args.vin, args.vout, args.current_ma, args.theta_ja, args.ta); ran = True
        if args.pll:
            target_s = args.sysclk / 1e6 if args.sysclk > 1000.0 else args.sysclk
            if "F4" in args.mcu.upper() and target_s == 72.0:
                target_s = 168.0
            rc |= calc_pll(args.mcu, args.hse, target_s); ran = True
        if args.divider:
            rc |= calc_divider(args.vin, args.vout_max); ran = True
        if not ran:
            parser.error("calc 需要指定选项")
        return rc
    return 0


if __name__ == "__main__":
    sys.exit(main())
