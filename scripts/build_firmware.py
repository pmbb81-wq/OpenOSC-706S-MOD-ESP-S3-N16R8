#!/usr/bin/env python3
"""Build OpenOSC and collect the versioned release assets."""

import argparse
import csv
import gzip
from hashlib import sha256
import json
from pathlib import Path
import re
from shutil import copyfile
import struct
import subprocess
import sys
from shutil import which
import zlib

import bin_to_ztk
import board_config
import package_image

ROOT = Path(__file__).resolve().parents[1]
ESP = ROOT / "src/esp32c3"
ESP_BUILD = ESP / ".pio/build"
OUTPUT = ROOT / "build/esp32c3"
RECOVERY = "esp32c3-recovery"
APP = "esp32c3-supermini"
PANEL_APP = "esp32c3-supermini-panel"
STM32_BUILDS = (
    ("zt703s", "recovery", "firmware"),
    ("zt706s", "zt706s_recovery", "zt706s_firmware"),
)


def partitions(filename="partitions.csv"):
    with (ESP / filename).open(encoding="ascii") as stream:
        rows = csv.reader(line for line in stream if line.strip() and not line.lstrip().startswith("#"))
        return {row[0].strip(): (int(row[3], 0), int(row[4], 0)) for row in rows}


def ota_selection(size):
    # esp_ota_select_entry_t. Slot 0 starts at sequence 1 and state ESP_OTA_IMG_VALID.
    seq = struct.pack("<I", 1)
    crc = zlib.crc32(seq, 0xFFFFFFFF)
    entry = seq + b"\xff" * 20 + struct.pack("<II", 2, crc)
    return entry.ljust(size, b"\xff")


def esp_image(path, version, chip_id=5):
    image = path.read_bytes()
    # esp_app_desc_t follows the 24-byte image header and the 8-byte segment header.
    descriptor = image[32:80]
    if image[:1] != b"\xe9" or len(descriptor) != 48 or descriptor[:4] != struct.pack("<I", 0xABCD5432):
        raise ValueError(f"{path} has no ESP application descriptor")
    if struct.unpack_from("<H", image, 12)[0] != chip_id:
        raise ValueError(f"{path} has the wrong ESP chip ID (expected {chip_id})")
    embedded = descriptor[16:48].split(b"\0", 1)[0]
    if embedded != version.encode("ascii"):
        raise ValueError(f"{path} has version {embedded!r}, expected {version}")
    return image


def package(build, output, version, app_environment=APP, *, recovery_environment=RECOVERY,
            partition_file="partitions.csv", chip_id=5, label="ESP32-C3"):
    layout = partitions(partition_file)
    app = esp_image(build / app_environment / "firmware.bin", version, chip_id)
    recovery = esp_image(build / recovery_environment / "firmware.bin", version, chip_id)
    table = (build / recovery_environment / "partitions.bin").read_bytes()
    bootloader = (build / recovery_environment / "bootloader.bin").read_bytes()
    if len(bootloader) < 24 or bootloader[0] != 0xe9 or struct.unpack_from("<H", bootloader, 12)[0] != chip_id:
        raise ValueError("Wrong bootloader chip ID")
    if table != (build / app_environment / "partitions.bin").read_bytes():
        raise RuntimeError("The two ESP builds used different partition tables")
    regions = [
        (0x0000, 0x8000, bootloader),
        (0x8000, 0x1000, table),
        (*layout["otadata"], ota_selection(layout["otadata"][1])),
        (*layout["factory"], recovery),
        (*layout["companion"], app),
    ]
    merged = bytearray()
    for offset, capacity, data in regions:
        if len(merged) > offset or len(data) > capacity:
            raise RuntimeError(f"ESP image does not fit the region at 0x{offset:x}")
        merged.extend(b"\xff" * (offset - len(merged)))
        merged.extend(data)
    output.mkdir(parents=True, exist_ok=True)
    ota = output / f"OpenOSC-Companion-{label}.bin"
    web_recovery = output / f"OpenOSC-Companion-{label}-Recovery.bin"
    usb = output / f"OpenOSC-Companion-{label}-USB.bin"
    ota.write_bytes(app)
    web_recovery.write_bytes(recovery)
    usb.write_bytes(merged)
    for path in (ota, web_recovery, usb):
        print(f"{path} ({path.stat().st_size} bytes)")
    return usb, ota, web_recovery


def stage_release(version, esp_images, target="esp32c3"):
    release = ROOT / "build/releases" / f"v{version}"
    output = release / "assets"
    output.mkdir(parents=True, exist_ok=True)
    build = ROOT / ".pio/build"

    sources = []
    for board_id, recovery_env, firmware_env in STM32_BUILDS:
        board = board_config.load(board_id)
        sources += [
            build / recovery_env / bin_to_ztk.MODELS[str(board.model)].filename,
            build / firmware_env / package_image.image_name(board),
        ]
    assets = [(source, f"{source.stem}-v{version}{source.suffix}") for source in sources]
    usb, ota, recovery = esp_images
    assets += [
        (usb, f"{target}-addon-v{version}.bin"),
        (ota, f"{target}-addon-app-v{version}.bin"),
        (recovery, f"{target}-addon-recovery-v{version}.bin"),
    ]
    checksums = []
    for source, name in assets:
        destination = output / name
        copyfile(source, destination)
        checksums.append(f"{sha256(destination.read_bytes()).hexdigest()}  {name}\n")
        print(destination.relative_to(ROOT))
    (release / "SHA256SUMS").write_text("".join(checksums), encoding="ascii")


def pio_command():
    return [which("pio")] if which("pio") else [sys.executable, "-m", "platformio"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--esp32-only", action="store_true", help="Build and package only the selected ESP32 companion")
    parser.add_argument("--panel", action="store_true", help="Include the OpenOSC Panel bundle in the selected ESP32 companion")
    parser.add_argument("--existing-panel", action="store_true", help="Use the supplied prebuilt panel bundle; requires --panel")
    parser.add_argument("--esp-target", choices=("esp32c3", "esp32s3"), default="esp32c3", help="Select companion hardware; S3 means N16R8")
    options = parser.parse_args()
    if options.existing_panel and not options.panel:
        parser.error("--existing-panel requires --panel")
    version = (ROOT / "VERSION").read_text(encoding="ascii").strip()
    if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", version):
        parser.error("VERSION must have the form MAJOR.MINOR.PATCH")
    esp_only = options.esp32_only
    s3 = options.esp_target == "esp32s3"
    app_environment = ("esp32s3-n16r8-panel" if options.panel else "esp32s3-n16r8") if s3 else (PANEL_APP if options.panel else APP)
    recovery_environment = "esp32s3-recovery" if s3 else RECOVERY
    output = ROOT / "build" / options.esp_target
    if options.panel:
        output = output / "panel"
    if options.panel:
        panel = ROOT / "private/openosc-panel"
        if not (panel / "package.json").is_file():
            parser.error("place an OpenOSC Panel checkout with build:bundle in private/openosc-panel first")
        if options.existing_panel:
            bundle = panel / "dist/bundle/openosc-panel.html.gz"
            if not bundle.is_file() or b"<html" not in gzip.decompress(bundle.read_bytes()).lower():
                parser.error("Invalid prebuilt panel bundle")
        else:
            subprocess.run(["npm", "ci"], cwd=panel, check=True)
            subprocess.run(["npm", "run", "build:bundle"], cwd=panel, check=True)
    if not esp_only:
        subprocess.run([*pio_command(), "run"], cwd=ROOT, check=True)
    for environment in (app_environment, recovery_environment):
        build = ESP_BUILD / environment
        description = build / "project_description.json"
        # PlatformIO reuses its CMake results when only the shared VERSION file changes.
        if description.is_file() and json.loads(description.read_text(encoding="utf-8")).get("project_version") != version:
            (build / "CMakeCache.txt").unlink(missing_ok=True)
    subprocess.run([*pio_command(), "run", "-d", str(ESP), "-e", app_environment, "-e", recovery_environment], cwd=ROOT, check=True)
    esp_images = package(ESP_BUILD, output, version, app_environment,
                         recovery_environment=recovery_environment,
                         partition_file="partitions_s3.csv" if s3 else "partitions.csv", chip_id=9 if s3 else 5,
                         label=("ESP32-S3-N16R8" if s3 else "ESP32-C3") + ("-PANEL" if options.panel else ""))
    if not esp_only:
        stage_release(version, esp_images, options.esp_target)


if __name__ == "__main__":
    main()
