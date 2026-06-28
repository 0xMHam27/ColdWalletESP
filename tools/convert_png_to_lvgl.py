#!/usr/bin/env python3
"""
Convert PNG to LVGL v8 C image array (RGB565 + Alpha interleaved).
LVGL v8 TRUE_COLOR_ALPHA expects: [RGB565 data][Alpha data] in one buffer.
"""

import sys
from PIL import Image

def rgb_to_rgb565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)

def convert(input_path, output_path, var_name):
    img = Image.open(input_path).convert("RGBA")
    w, h = img.size
    pixels = list(img.getdata())

    rgb_bytes = []
    alpha_bytes = []

    for r, g, b, a in pixels:
        c = rgb_to_rgb565(r, g, b)
        rgb_bytes.append(c & 0xFF)
        rgb_bytes.append((c >> 8) & 0xFF)
        alpha_bytes.append(a)

    # Combine: [RGB data][Alpha data]
    combined = rgb_bytes + alpha_bytes

    with open(output_path, "w") as f:
        f.write(f"/* Auto-generated from {input_path} — {w}x{h} RGB565A8 */\n")
        f.write(f"#pragma once\n\n")
        f.write(f"#include \"lvgl.h\"\n\n")

        f.write(f"static const uint8_t {var_name}_map[] = {{\n")
        for i, b in enumerate(combined):
            if i % 16 == 0:
                f.write("    ")
            f.write(f"0x{b:02x},")
            if i % 16 == 15:
                f.write("\n")
        if len(combined) % 16 != 0:
            f.write("\n")
        f.write("};\n\n")

        f.write(f"static const lv_img_dsc_t {var_name} = {{\n")
        f.write(f"    .header.always_zero = 0,\n")
        f.write(f"    .header.w = {w},\n")
        f.write(f"    .header.h = {h},\n")
        f.write(f"    .data_size = {len(combined)},\n")
        f.write(f"    .header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA,\n")
        f.write(f"    .data = {var_name}_map,\n")
        f.write(f"}};\n")

    print(f"Done: {w}x{h}, {len(combined)} bytes total ({len(rgb_bytes)} RGB + {len(alpha_bytes)} alpha)")

if __name__ == "__main__":
    if len(sys.argv) != 4:
        print(f"Usage: {sys.argv[0]} input.png output.h variable_name")
        sys.exit(1)
    convert(sys.argv[1], sys.argv[2], sys.argv[3])
