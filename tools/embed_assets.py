#!/usr/bin/env python3
"""Genera build/embedded_assets.hpp y build/embedded_assets.cpp con los assets embebidos."""

from pathlib import Path
import sys

ASSETS = [
    ("kAlarmaMp3",      "assets/alarma.mp3"),
    ("kFontRegularTtf", "assets/font_regular.ttf"),
    ("kFontBoldTtf",    "assets/font_bold.ttf"),
    ("kFontMonoTtf",    "assets/font_mono.ttf"),
]


def format_bytes(data: bytes) -> str:
    lines = []
    chunk = 20
    for i in range(0, len(data), chunk):
        part = data[i : i + chunk]
        lines.append("    " + ", ".join(f"0x{b:02x}" for b in part) + ",")
    return "\n".join(lines)


def main() -> int:
    root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    out_dir = root / "build"
    out_dir.mkdir(parents=True, exist_ok=True)

    hpp_lines = [
        "#pragma once",
        "",
        "namespace pomodoro::assets {",
    ]
    cpp_lines = [
        '#include "embedded_assets.hpp"',
        "",
        "namespace pomodoro::assets {",
        "",
    ]

    for sym, rel_path in ASSETS:
        file_path = root / rel_path
        if not file_path.is_file():
            print(f"Error: no se encontró {file_path}", file=sys.stderr)
            return 1
        data = file_path.read_bytes()
        hpp_lines.append(f"extern const unsigned char {sym}[];")
        hpp_lines.append(f"extern const int {sym}Size;")

        cpp_lines.append(f"const unsigned char {sym}[] = {{")
        cpp_lines.append(format_bytes(data))
        cpp_lines.append("};")
        cpp_lines.append(f"const int {sym}Size = {len(data)};")
        cpp_lines.append("")

    hpp_lines.append("} // namespace pomodoro::assets")
    hpp_lines.append("")
    cpp_lines.append("} // namespace pomodoro::assets")
    cpp_lines.append("")

    hpp_path = out_dir / "embedded_assets.hpp"
    cpp_path = out_dir / "embedded_assets.cpp"

    hpp_content = "\n".join(hpp_lines)
    if not hpp_path.exists() or hpp_path.read_text(encoding="utf-8") != hpp_content:
        hpp_path.write_text(hpp_content, encoding="utf-8")

    cpp_path.write_text("\n".join(cpp_lines), encoding="utf-8")
    print(f"✓ Assets embebidos generados en {cpp_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
