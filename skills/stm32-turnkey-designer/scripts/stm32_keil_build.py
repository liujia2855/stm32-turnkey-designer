#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
STM32 Dual-Backend Keil ARMCC 5.06 Build Engine v9.0 (stm32_keil_build.py).
  - Backend 1: STM32F103C8/CB (Cortex-M3, StdPeriph, 64 KB Flash / 20 KB SRAM)
  - Backend 2: STM32F407xx    (Cortex-M4F + FPv4-SP, self-contained RM0090 HAL-Compat, 512/1024 KB Flash / 128 KB SRAM)
  - Binary Verification: validates ARM vector table (MSP/Reset/HardFault) + every Intel HEX record checksum & EOF.
Features:
  - Dynamic toolchain discovery (no hardcoded Keil path/version)
  - 4-tier toolchain probe (--probe): Keil ARMCC -> arm-none-eabi-gcc -> PlatformIO -> Static-only
  - Shared StdPeriph object cache keyed by source list hash (includes stm32f10x_iwdg.c)
  - Safe ASCII staging dir for Windows CJK paths
  - Flash <= 64 KB & SRAM <= 20 KB hard check, outputs build/firmware.hex & firmware.bin
"""

import argparse
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path
from typing import Dict, List, Optional, Tuple

sys.dont_write_bytecode = True

try:
    sys.stdout.reconfigure(encoding="utf-8")
    sys.stderr.reconfigure(encoding="utf-8")
except Exception:
    pass

CORE_PERIPH_SOURCES = [
    "misc.c",
    "stm32f10x_adc.c",
    "stm32f10x_bkp.c",
    "stm32f10x_can.c",
    "stm32f10x_dma.c",
    "stm32f10x_exti.c",
    "stm32f10x_flash.c",
    "stm32f10x_gpio.c",
    "stm32f10x_i2c.c",
    "stm32f10x_iwdg.c",
    "stm32f10x_pwr.c",
    "stm32f10x_rcc.c",
    "stm32f10x_rtc.c",
    "stm32f10x_spi.c",
    "stm32f10x_tim.c",
    "stm32f10x_usart.c",
]

FLASH_LIMIT_BYTES = 65536   # 64 KB (STM32F103C8T6)
SRAM_LIMIT_BYTES = 20480    # 20 KB (STM32F103C8T6)


def _version_key(p: Path) -> Tuple[int, ...]:
    nums = [int(x) for x in re.findall(r"\d+", p.name)]
    return tuple(nums) if nums else (0,)


def discover_keil_toolchain() -> Optional[Dict[str, Path]]:
    """Dynamically locate Keil MDK ARMCC, STM32F1xx_DFP, and CMSIS."""
    candidates: List[Path] = []
    env_root = os.environ.get("KEIL_ROOT")
    if env_root:
        candidates.append(Path(env_root))
    candidates.extend([Path(r"C:\Keil_v5"), Path(r"D:\Keil_v5"), Path(r"C:\Keil")])

    local_app = os.environ.get("LOCALAPPDATA")
    for root in candidates:
        armcc_bin = root / "ARM" / "ARMCC" / "bin"
        if not (armcc_bin / "armcc.exe").is_file():
            continue

        # Search packs in both Keil install dir and %LOCALAPPDATA%\Arm\Packs
        pack_roots = [root / "ARM" / "PACK"]
        if local_app:
            pack_roots.append(Path(local_app) / "Arm" / "Packs")

        dfp_dirs: List[Path] = []
        cmsis_dirs: List[Path] = []
        for pr in pack_roots:
            dfp_parent = pr / "Keil" / "STM32F1xx_DFP"
            if dfp_parent.is_dir():
                dfp_dirs.extend([d for d in dfp_parent.iterdir() if d.is_dir()])
            cmsis_parent = pr / "ARM" / "CMSIS"
            if cmsis_parent.is_dir():
                cmsis_dirs.extend([d for d in cmsis_parent.iterdir() if d.is_dir()])

        if not dfp_dirs or not cmsis_dirs:
            continue

        dfp = sorted(dfp_dirs, key=_version_key)[-1]
        cmsis = sorted(cmsis_dirs, key=_version_key)[-1]
        return {
            "keil_root": root,
            "armcc_bin": armcc_bin,
            "dfp_root": dfp,
            "dfp_version": dfp.name,
            "cmsis_root": cmsis,
            "cmsis_version": cmsis.name,
            "cmsis_inc": cmsis / "CMSIS" / "Include",
            "stdperiph_inc": dfp / "Device" / "StdPeriph_Driver" / "inc",
            "stdperiph_src": dfp / "Device" / "StdPeriph_Driver" / "src",
            "device_inc": dfp / "Device" / "Include",
            "device_src": dfp / "Device" / "Source",
            "startup_asm": dfp / "Device" / "Source" / "ARM" / "startup_stm32f10x_md.s",
            "system_c": dfp / "Device" / "Source" / "system_stm32f10x.c",
        }
    return None


def probe_toolchains() -> Dict[str, object]:
    """Detect available build toolchain tier for graceful fallback."""
    keil = discover_keil_toolchain()
    gcc_path = shutil.which("arm-none-eabi-gcc")
    pio_path = shutil.which("pio") or shutil.which("platformio")

    if keil:
        tier = "Tier 1: Keil ARMCC 5.06 Dual-Backend (F103C8 Cortex-M3 + F407 Cortex-M4F/FPv4-SP)"
    elif gcc_path:
        tier = "Tier 2: arm-none-eabi-gcc (External GCC available)"
    elif pio_path:
        tier = "Tier 3: PlatformIO CLI (Available)"
    else:
        tier = "Tier 4: Static-Only Fallback (No local compiler found)"

    return {
        "tier": tier,
        "keil_found": keil is not None,
        "keil": {k: str(v) for k, v in keil.items()} if keil else None,
        "arm_none_eabi_gcc": gcc_path,
        "platformio": pio_path,
    }


def is_ascii_path(p: Path) -> bool:
    try:
        str(p).encode("ascii")
        return True
    except UnicodeEncodeError:
        return False


def choose_ascii_workdir(project_dir: Path) -> Path:
    root = Path(r"C:\ProgramData\stm32_turnkey_build")
    h = hashlib.md5(str(project_dir.resolve()).encode("utf-8")).hexdigest()[:10]
    if is_ascii_path(project_dir):
        return project_dir / "build" / "_stage"
    return root / f"proj_{h}"


def run_tool(cmd: List[str], cwd: Optional[Path] = None) -> Tuple[int, str]:
    proc = subprocess.run(
        cmd,
        cwd=str(cwd) if cwd else None,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
    )
    return proc.returncode, ((proc.stdout or "") + (proc.stderr or "")).strip()


def ensure_shared_stdperiph_cache(tc: Dict[str, Path], conf_h_path: Path) -> Tuple[bool, List[Path], Path, str]:
    """Compile startup + system + StdPeriph_Driver into a version/list-hashed cache."""
    conf_bytes = conf_h_path.read_bytes()
    conf_hash = hashlib.md5(conf_bytes).hexdigest()[:8]
    cache_key = hashlib.md5(
        f"{tc['dfp_version']}|{tc['cmsis_version']}|{conf_hash}|{','.join(CORE_PERIPH_SOURCES)}".encode("utf-8")
    ).hexdigest()[:8]
    cache_dir = Path(r"C:\ProgramData\stm32_turnkey_build") / f"_stdperiph_cache_{cache_key}"
    cache_dir.mkdir(parents=True, exist_ok=True)
    conf_dir = cache_dir / "conf_inc"
    conf_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy2(conf_h_path, conf_dir / "stm32f10x_conf.h")

    armasm = str(tc["armcc_bin"] / "armasm.exe")
    armcc = str(tc["armcc_bin"] / "armcc.exe")
    obj_files: List[Path] = []

    startup_obj = cache_dir / "startup_stm32f10x_md.o"
    if not startup_obj.is_file():
        rc, out = run_tool([armasm, "--cpu=Cortex-M3", "--pd", "__MICROLIB SETA 1", "-o", str(startup_obj), str(tc["startup_asm"])])
        if rc != 0:
            return False, [], conf_dir, f"armasm failed:\n{out}"
    obj_files.append(startup_obj)

    cflags = [
        "--c99", "--gnu", "--cpu=Cortex-M3", "--library_type=microlib",
        "-DSTM32F10X_MD", "-DUSE_STDPERIPH_DRIVER", "-O2", "--split_sections", "-c",
        f"-I{conf_dir}", f"-I{tc['device_inc']}", f"-I{tc['cmsis_inc']}", f"-I{tc['stdperiph_inc']}",
    ]

    sys_obj = cache_dir / "system_stm32f10x.o"
    if not sys_obj.is_file():
        rc, out = run_tool([armcc] + cflags + ["-o", str(sys_obj), str(tc["system_c"])])
        if rc != 0:
            return False, [], conf_dir, f"armcc failed on system_stm32f10x.c:\n{out}"
    obj_files.append(sys_obj)

    for name in CORE_PERIPH_SOURCES:
        src = tc["stdperiph_src"] / name
        if not src.is_file():
            continue
        obj = cache_dir / f"{src.stem}.o"
        if not obj.is_file():
            rc, out = run_tool([armcc] + cflags + ["-o", str(obj), str(src)])
            if rc != 0:
                return False, [], conf_dir, f"armcc failed on {name}:\n{out}"
        obj_files.append(obj)

    return True, obj_files, conf_dir, ""


def parse_armlink_totals(text: str) -> Dict[str, int]:
    stats = {"flash": 0, "sram": 0}
    m_rom = re.search(r"Total\s+ROM\s+Size\s+\(Code\s+\+\s+RO\s+Data\s+\+\s+RW\s+Data\)\s+(\d+)", text)
    if m_rom:
        stats["flash"] = int(m_rom.group(1))
    else:
        m = re.search(r"Total\s+RO\s+Size\s+\(Code\s+\+\s+RO\s+Data\)\s+(\d+)", text)
        if m:
            stats["flash"] = int(m.group(1))
    m_rw = re.search(r"Total\s+RW\s+Size\s+\(RW\s+Data\s+\+\s+ZI\s+Data\)\s+(\d+)", text)
    if m_rw:
        stats["sram"] = int(m_rw.group(1))
    return stats


def verify_firmware_binary(
    bin_path: Path, hex_path: Path, flash_limit: int, sram_limit: int, expect_custom_hardfault: bool = False
) -> Tuple[bool, List[str], dict]:
    """Validate linked ARM Cortex-M vector table in firmware.bin and every checksum in firmware.hex."""
    errs: List[str] = []
    info: dict = {}

    raw_bin = bin_path.read_bytes()
    if len(raw_bin) < 16:
        errs.append(f"firmware.bin too short ({len(raw_bin)} B < 16 B vector header)")
        return False, errs, info

    msp, reset_vec, nmi_vec, hf_vec = struct.unpack("<4I", raw_bin[:16])
    info["msp_hex"] = f"0x{msp:08X}"
    info["reset_hex"] = f"0x{reset_vec:08X}"
    info["hardfault_hex"] = f"0x{hf_vec:08X}"

    if not ((msp % 8 == 0) and (0x20000000 < msp <= 0x20000000 + sram_limit)):
        errs.append(f"Invalid MSP vector: 0x{msp:08X} (must be 8-byte aligned inside SRAM 0x20000000..0x{0x20000000+sram_limit:08X})")
    if not (((reset_vec & 1) == 1) and (0x08000000 < reset_vec < 0x08000000 + flash_limit)):
        errs.append(f"Invalid Reset_Handler vector: 0x{reset_vec:08X} (must have Thumb bit=1 inside Flash)")
    if not (((hf_vec & 1) == 1) and (0x08000000 < hf_vec < 0x08000000 + flash_limit)):
        errs.append(f"Invalid HardFault_Handler vector: 0x{hf_vec:08X} (must have Thumb bit=1 inside Flash)")
    elif expect_custom_hardfault and hf_vec == nmi_vec:
        errs.append(f"Custom HardFault_Handler not linked (still equals NMI_Handler 0x{nmi_vec:08X})!")

    hex_lines = [ln.strip() for ln in hex_path.read_text(encoding="utf-8", errors="replace").splitlines() if ln.strip()]
    info["hex_records"] = len(hex_lines)
    if not hex_lines:
        errs.append("firmware.hex is empty")
        return False, errs, info
    if not hex_lines[0].upper().startswith(":020000040800F2"):
        errs.append(f"firmware.hex does not start at Flash 0x08000000 (line 1: {hex_lines[0]})")
    if hex_lines[-1].upper() != ":00000001FF":
        errs.append(f"firmware.hex missing valid EOF record :00000001FF (last line: {hex_lines[-1]})")

    for idx, ln in enumerate(hex_lines, 1):
        if not ln.startswith(":"):
            errs.append(f"firmware.hex line {idx} missing ':' prefix")
            break
        try:
            rec_bytes = bytes.fromhex(ln[1:])
        except ValueError:
            errs.append(f"firmware.hex line {idx} contains non-hex characters")
            break
        if len(rec_bytes) < 5 or len(rec_bytes) != rec_bytes[0] + 5:
            errs.append(f"firmware.hex line {idx} length mismatch")
            break
        if (sum(rec_bytes) & 0xFF) != 0:
            errs.append(f"firmware.hex line {idx} checksum failed")
            break

    return (len(errs) == 0), errs, info


def _build_f407_project(project_dir: Path, tc: Dict[str, Path], mcu: str, report: dict, verbose: bool = False, hse_mhz: int = 8) -> Tuple[bool, dict]:
    """Compile & link self-contained RM0090 STM32F407 project with Cortex-M4F + FPv4-SP hardware FPU."""
    is_1m = any(tag in mcu for tag in ("VG", "ZG"))
    flash_limit = 1048576 if is_1m else 524288
    sram_limit = 131072
    report["flash_limit"] = flash_limit
    report["sram_limit"] = sram_limit

    src_root = project_dir / "src"
    stage = choose_ascii_workdir(project_dir)
    if stage.exists():
        shutil.rmtree(stage, ignore_errors=True)
    stage_src = stage / "src"
    stage_obj = stage / "obj"
    stage_src.mkdir(parents=True, exist_ok=True)
    stage_obj.mkdir(parents=True, exist_ok=True)
    shutil.copytree(src_root, stage_src, dirs_exist_ok=True)

    startup_s = stage_src / "Core" / "startup_stm32f407xx.s"
    if not startup_s.is_file():
        report["errors"].append("Missing src/Core/startup_stm32f407xx.s for STM32F407 build")
        return False, report

    armasm_exe = str(tc["armcc_bin"] / "armasm.exe")
    armcc_exe = str(tc["armcc_bin"] / "armcc.exe")
    armlink_exe = str(tc["armcc_bin"] / "armlink.exe")
    fromelf_exe = str(tc["armcc_bin"] / "fromelf.exe")

    startup_obj = stage_obj / "startup_stm32f407xx.o"
    rc, out = run_tool([armasm_exe, "--cpu=Cortex-M4.fp.sp", "--pd", "__MICROLIB SETA 1", "-o", str(startup_obj), str(startup_s)])
    if rc != 0:
        report["errors"].append(f"armasm F407 failed:\n{out}")
        return False, report

    inc_dirs = [tc["cmsis_inc"]]
    for sub in sorted([stage_src] + [p for p in stage_src.rglob("*") if p.is_dir()]):
        inc_dirs.append(sub)

    user_c_files = sorted(stage_src.rglob("*.c"))
    if not user_c_files:
        report["errors"].append("No .c source files found under src/")
        return False, report

    cflags = [
        "--c99", "--gnu", "--cpu=Cortex-M4.fp.sp", "--library_type=microlib",
        "-DSTM32F407xx", f"-DHSE_VALUE_MHZ={int(hse_mhz)}UL", "-O2", "--split_sections", "-c",
    ] + [f"-I{d}" for d in inc_dirs]

    objs: List[Path] = [startup_obj]
    for cfile in user_c_files:
        rel_stem = "_".join(cfile.relative_to(stage_src).with_suffix("").parts)
        obj = stage_obj / f"{rel_stem}.o"
        rc, out = run_tool([armcc_exe] + cflags + ["-o", str(obj), str(cfile)])
        if out:
            for line in out.splitlines():
                if "warning:" in line.lower():
                    report["warnings"].append(f"{cfile.name}: {line.strip()}")
        if rc != 0:
            report["errors"].append(f"Compile error in {cfile.relative_to(stage_src)}:\n{out}")
            return False, report
        objs.append(obj)

    report["compiled_files"] = len(user_c_files)
    axf_stage = stage / "firmware.axf"
    link_cmd = [
        armlink_exe, "--cpu=Cortex-M4.fp.sp", "--library_type=microlib",
        "--ro-base", "0x08000000", "--rw-base", "0x20000000",
        "--entry", "Reset_Handler", "--first", "__Vectors",
        "--strict", "--summary_stderr", "--info", "sizes,totals,unused",
        "-o", str(axf_stage),
    ] + [str(o) for o in objs]

    rc, link_out = run_tool(link_cmd)
    if verbose and link_out:
        print(link_out)
    if rc != 0:
        report["errors"].append(f"Link error (F407):\n{link_out}")
        return False, report

    totals = parse_armlink_totals(link_out)
    report["flash_bytes"] = totals["flash"]
    report["sram_bytes"] = totals["sram"]
    if totals["flash"] > flash_limit:
        report["errors"].append(f"Flash overflow: {totals['flash']} B > {flash_limit} B")
        return False, report
    if totals["sram"] > sram_limit:
        report["errors"].append(f"SRAM overflow: {totals['sram']} B > {sram_limit} B")
        return False, report

    hex_stage = stage / "firmware.hex"
    bin_stage = stage / "firmware.bin"
    rc_h, out_h = run_tool([fromelf_exe, "--i32", "--output", str(hex_stage), str(axf_stage)])
    if rc_h != 0 or not hex_stage.is_file() or hex_stage.stat().st_size == 0:
        report["errors"].append(f"fromelf --i32 failed:\n{out_h}")
        return False, report
    rc_b, out_b = run_tool([fromelf_exe, "--bin", "--output", str(bin_stage), str(axf_stage)])
    if rc_b != 0 or not bin_stage.is_file() or bin_stage.stat().st_size == 0:
        report["errors"].append(f"fromelf --bin failed:\n{out_b}")
        return False, report

    out_dir = project_dir / "build"
    out_dir.mkdir(parents=True, exist_ok=True)
    for src_f, name in [(axf_stage, "firmware.axf"), (hex_stage, "firmware.hex"), (bin_stage, "firmware.bin")]:
        shutil.copy2(src_f, out_dir / name)

    has_fault_mod = (src_root / "BSP" / "bsp_f4_fault.c").is_file()
    v_ok, v_errs, v_info = verify_firmware_binary(
        out_dir / "firmware.bin", out_dir / "firmware.hex", flash_limit, sram_limit, expect_custom_hardfault=has_fault_mod
    )
    report["binary_verify"] = v_info
    if not v_ok:
        report["errors"].extend([f"Binary verify failed: {e}" for e in v_errs])
        return False, report

    report["axf_path"] = str(out_dir / "firmware.axf")
    report["hex_path"] = str(out_dir / "firmware.hex")
    report["bin_path"] = str(out_dir / "firmware.bin")
    report["hex_bytes"] = (out_dir / "firmware.hex").stat().st_size
    report["bin_bytes"] = (out_dir / "firmware.bin").stat().st_size
    report["ok"] = True
    return True, report


def build_project(project_dir: Path, verbose: bool = False) -> Tuple[bool, dict]:
    report = {
        "project": str(project_dir), "ok": False, "errors": [], "warnings": [],
        "flash_bytes": 0, "sram_bytes": 0, "flash_limit": FLASH_LIMIT_BYTES, "sram_limit": SRAM_LIMIT_BYTES,
        "hex_path": "", "bin_path": "", "hex_bytes": 0, "bin_bytes": 0, "axf_path": "", "compiled_files": 0,
    }

    tc = discover_keil_toolchain()
    if tc is None:
        report["errors"].append("Keil MDK ARMCC toolchain not found (set KEIL_ROOT or install to C:\\Keil_v5).")
        return False, report

    src_root = project_dir / "src"
    if not src_root.is_dir():
        report["errors"].append(f"Missing src/ directory in {project_dir}")
        return False, report

    # Auto-dispatch by design.json MCU (F103C8/CB vs F407xx; refuse unsupported MCUs)
    hse_mhz = 8
    design_file = project_dir / "design.json"
    if design_file.is_file():
        try:
            d_obj = json.loads(design_file.read_text(encoding="utf-8-sig"))
            hse_mhz = int(d_obj.get("clocks", {}).get("hse_mhz", 8) or 8)
            mcu = str(d_obj.get("mcu", "STM32F103C8T6")).upper().strip()
            if "STM32F407" in mcu:
                return _build_f407_project(project_dir, tc, mcu, report, verbose=verbose, hse_mhz=hse_mhz)
            if not ("STM32F103C8" in mcu or "STM32F103CB" in mcu or mcu == "STM32F103"):
                report["errors"].append(
                    f"MCU mismatch: stm32_keil_build.py supports STM32F103C8/CB and STM32F407xx; "
                    f"target MCU is '{mcu}' — refusing to cross-compile!"
                )
                return False, report
        except Exception as exc:
            report["warnings"].append(f"Could not parse design.json for MCU guard: {exc}")

    conf_h = src_root / "Core" / "stm32f10x_conf.h"
    if not conf_h.is_file():
        skill_conf = Path(__file__).resolve().parent.parent / "assets" / "bsp_lib" / "stm32f10x_conf.h"
        if skill_conf.is_file():
            conf_h = skill_conf
        else:
            report["errors"].append("Missing stm32f10x_conf.h")
            return False, report

    stage = choose_ascii_workdir(project_dir)
    if stage.exists():
        shutil.rmtree(stage, ignore_errors=True)
    stage_src = stage / "src"
    stage_obj = stage / "obj"
    stage_src.mkdir(parents=True, exist_ok=True)
    stage_obj.mkdir(parents=True, exist_ok=True)
    shutil.copytree(src_root, stage_src, dirs_exist_ok=True)

    ok_cache, lib_objs, conf_dir, cache_err = ensure_shared_stdperiph_cache(tc, conf_h)
    if not ok_cache:
        report["errors"].append(cache_err)
        return False, report

    inc_dirs = [tc["device_inc"], tc["cmsis_inc"], tc["stdperiph_inc"], conf_dir]
    for sub in sorted([stage_src] + [p for p in stage_src.rglob("*") if p.is_dir()]):
        inc_dirs.append(sub)

    user_c_files = sorted(stage_src.rglob("*.c"))
    if not user_c_files:
        report["errors"].append("No .c source files found under src/")
        return False, report

    armcc_exe = str(tc["armcc_bin"] / "armcc.exe")
    armlink_exe = str(tc["armcc_bin"] / "armlink.exe")
    fromelf_exe = str(tc["armcc_bin"] / "fromelf.exe")

    cflags = [
        "--c99", "--gnu", "--cpu=Cortex-M3", "--library_type=microlib",
        "-DSTM32F10X_MD", "-DUSE_STDPERIPH_DRIVER", f"-DHSE_VALUE={int(hse_mhz) * 1000000}U",
        "-O2", "--split_sections", "-c",
    ] + [f"-I{d}" for d in inc_dirs]

    user_objs: List[Path] = []
    for cfile in user_c_files:
        rel_stem = "_".join(cfile.relative_to(stage_src).with_suffix("").parts)
        obj = stage_obj / f"{rel_stem}.o"
        rc, out = run_tool([armcc_exe] + cflags + ["-o", str(obj), str(cfile)])
        if out:
            for line in out.splitlines():
                if "warning:" in line.lower():
                    report["warnings"].append(f"{cfile.name}: {line.strip()}")
        if rc != 0:
            report["errors"].append(f"Compile error in {cfile.relative_to(stage_src)}:\n{out}")
            return False, report
        user_objs.append(obj)

    report["compiled_files"] = len(user_objs)

    axf_stage = stage / "firmware.axf"
    link_cmd = [
        armlink_exe, "--cpu=Cortex-M3", "--library_type=microlib",
        "--ro-base", "0x08000000", "--rw-base", "0x20000000",
        "--entry", "Reset_Handler", "--first", "__Vectors",
        "--strict", "--summary_stderr", "--info", "sizes,totals,unused",
        "-o", str(axf_stage),
    ] + [str(o) for o in (lib_objs + user_objs)]

    rc, link_out = run_tool(link_cmd)
    if verbose and link_out:
        print(link_out)
    if rc != 0:
        report["errors"].append(f"Link error:\n{link_out}")
        return False, report

    totals = parse_armlink_totals(link_out)
    report["flash_bytes"] = totals["flash"]
    report["sram_bytes"] = totals["sram"]
    if totals["flash"] > FLASH_LIMIT_BYTES:
        report["errors"].append(f"Flash overflow: {totals['flash']} B > {FLASH_LIMIT_BYTES} B")
        return False, report
    if totals["sram"] > SRAM_LIMIT_BYTES:
        report["errors"].append(f"SRAM overflow: {totals['sram']} B > {SRAM_LIMIT_BYTES} B")
        return False, report
    if totals["flash"] > int(FLASH_LIMIT_BYTES * 0.85):
        report["warnings"].append(f"Flash margin low: {totals['flash']}/{FLASH_LIMIT_BYTES} B (>85%)")
    if totals["sram"] > int(SRAM_LIMIT_BYTES * 0.80):
        report["warnings"].append(f"SRAM margin low: {totals['sram']}/{SRAM_LIMIT_BYTES} B (>80%)")

    hex_stage = stage / "firmware.hex"
    bin_stage = stage / "firmware.bin"
    rc_h, out_h = run_tool([fromelf_exe, "--i32", "--output", str(hex_stage), str(axf_stage)])
    if rc_h != 0 or not hex_stage.is_file() or hex_stage.stat().st_size == 0:
        report["errors"].append(f"fromelf --i32 failed:\n{out_h}")
        return False, report
    rc_b, out_b = run_tool([fromelf_exe, "--bin", "--output", str(bin_stage), str(axf_stage)])
    if rc_b != 0 or not bin_stage.is_file() or bin_stage.stat().st_size == 0:
        report["errors"].append(f"fromelf --bin failed:\n{out_b}")
        return False, report

    out_dir = project_dir / "build"
    out_dir.mkdir(parents=True, exist_ok=True)
    for src_f, name in [(axf_stage, "firmware.axf"), (hex_stage, "firmware.hex"), (bin_stage, "firmware.bin")]:
        shutil.copy2(src_f, out_dir / name)

    has_fault_mod = (src_root / "BSP" / "bsp_fault.c").is_file()
    v_ok, v_errs, v_info = verify_firmware_binary(
        out_dir / "firmware.bin", out_dir / "firmware.hex", FLASH_LIMIT_BYTES, SRAM_LIMIT_BYTES, expect_custom_hardfault=has_fault_mod
    )
    report["binary_verify"] = v_info
    if not v_ok:
        report["errors"].extend([f"Binary verify failed: {e}" for e in v_errs])
        return False, report

    report["axf_path"] = str(out_dir / "firmware.axf")
    report["hex_path"] = str(out_dir / "firmware.hex")
    report["bin_path"] = str(out_dir / "firmware.bin")
    report["hex_bytes"] = (out_dir / "firmware.hex").stat().st_size
    report["bin_bytes"] = (out_dir / "firmware.bin").stat().st_size
    report["ok"] = True
    return True, report


def main() -> int:
    parser = argparse.ArgumentParser(description="STM32 Dual-Backend Keil ARMCC Builder v9.0")
    parser.add_argument("--probe", action="store_true", help="Probe available local embedded toolchains")
    parser.add_argument("--project", help="Path to project directory")
    parser.add_argument("--verbose", action="store_true")
    args = parser.parse_args()

    if args.probe:
        info = probe_toolchains()
        print("=== STM32 Toolchain Probe ===")
        print(f"Active Tier: {info['tier']}")
        if info["keil_found"]:
            k = info["keil"]
            print(f"Keil Root:   {k['keil_root']}")
            print(f"DFP Pack:    STM32F1xx_DFP {k['dfp_version']}")
            print(f"CMSIS Pack:  CMSIS {k['cmsis_version']}")
        print(f"arm-none-eabi-gcc: {info['arm_none_eabi_gcc'] or 'not found'}")
        print(f"PlatformIO CLI:    {info['platformio'] or 'not found'}")
        return 0

    if not args.project:
        parser.error("Provide --project <dir> or --probe")

    ok, rep = build_project(Path(args.project), verbose=args.verbose)
    print(f"=== Keil ARMCC 5.06 Dual-Backend Build v9.0 ({rep['project']}) ===")
    if ok:
        fl = rep.get("flash_limit", FLASH_LIMIT_BYTES)
        sl = rep.get("sram_limit", SRAM_LIMIT_BYTES)
        bv = rep.get("binary_verify", {})
        print(f"[PASS]  Compiled {rep['compiled_files']} user .c file(s), 0 errors, {len(rep['warnings'])} warning(s)")
        print(f"[PASS]  Flash (ROM): {rep['flash_bytes']} / {fl} B ({rep['flash_bytes']*100.0/fl:.1f}%)")
        print(f"[PASS]  SRAM (RW+ZI): {rep['sram_bytes']} / {sl} B ({rep['sram_bytes']*100.0/sl:.1f}%)")
        if bv:
            print(f"[PASS]  Vector/HEX Verified: MSP={bv['msp_hex']}, Reset={bv['reset_hex']}, HardFault={bv['hardfault_hex']}, {bv['hex_records']} HEX records OK")
        print(f"[PASS]  firmware.hex: {rep['hex_bytes']} B -> {rep['hex_path']}")
        print(f"[PASS]  firmware.bin: {rep['bin_bytes']} B -> {rep['bin_path']}")
        return 0
    for e in rep["errors"]:
        print(f"[ERROR] {e}")
    return 1


if __name__ == "__main__":
    sys.exit(main())
