"""Embed the bundled LCD themes and optimized previews into the ESP32 application."""
import argparse
from html import escape
import io
import json
import re
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
OUTPUT = HERE.parents[1] / "src/esp32c3/main/theme_pack.hpp"


def theme_json(path):
    try:
        return json.loads((path / "theme.json").read_text(encoding="utf-8-sig"))
    except FileNotFoundError:
        raise ValueError(f"Missing theme.json in {path.name}") from None
    except json.JSONDecodeError as error:
        raise ValueError(f"Invalid theme.json in {path.name}: {error}") from None


def generate():
    data = ["#pragma once", "#include <cstddef>", "#include <cstdint>",
            "namespace openosc::companion::themePack {",
            "struct Entry { unsigned id; const char *name; const char *json; const uint8_t *preview; std::size_t size; };"]
    entries = []
    ids = {0}
    pack = HERE.joinpath("OpenOSC-Theme-Pack")
    if not pack.is_dir():
        raise ValueError(f"Missing theme pack directory: {pack}")
    for path in sorted(pack.iterdir()):
        if not path.is_dir():
            continue
        match = re.fullmatch(r"([0-9]+)_(.+)", path.name)
        if not match:
            raise ValueError(f"Expected a numbered theme folder: {path.name}")
        identifier = int(match[1])
        if identifier in ids or identifier > 65535:
            raise ValueError(f"Duplicate or invalid ID: {identifier}")
        ids.add(identifier)
        name = json.dumps(escape(match[2].replace("_", " ")), ensure_ascii=False)
        theme = theme_json(path)
        if not isinstance(theme, dict) or theme.get("schema") != 1:
            raise ValueError(f"Unsupported theme schema: {path.name}")
        payload = json.dumps(theme, separators=(",", ":"), ensure_ascii=True)
        if len(payload) > 10240:
            raise ValueError(f"Theme exceeds STM32 JSON size: {path.name}")
        data.append(f"inline constexpr char json{identifier}[] = {json.dumps(payload)};")
        preview_name = next((file for file in ("preview.png", "preview.jpg", "preview.jpeg")
                             if (path / file).is_file()), None)
        if not preview_name:
            raise ValueError(f"Missing preview.png or preview.jpg in {path.name}")
        preview = io.BytesIO()
        with Image.open(path / preview_name) as original:
            image = original.convert("RGB")
            image.thumbnail((960, 360), Image.Resampling.LANCZOS)
            image.save(preview, format="JPEG", quality=85, optimize=True)
        blob = preview.getvalue()
        data.append(f"inline constexpr uint8_t preview{identifier}[] = {{")
        for offset in range(0, len(blob), 24):
            data.append("    " + ", ".join(f"0x{byte:02x}" for byte in blob[offset:offset+24]) + ",")
        data.append("};")
        entries.append(f"    {{{identifier}, {name}, json{identifier}, preview{identifier}, sizeof preview{identifier}}},")
    if not entries:
        raise ValueError("No themes found")
    data.extend(["inline constexpr Entry entries[] = {", *entries, "};", "}", ""])
    return "\n".join(data).encode("utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    content = generate()
    if args.check:
        if not OUTPUT.exists() or OUTPUT.read_bytes() != content:
            parser.error("theme_pack.hpp is stale")
    else:
        OUTPUT.write_bytes(content)
