#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2027 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

"""Import Klatschmohn.svg as native NewGUI curves. Only needed to update the art.

The drawing uses absolute M/L/Q/C/Z paths and rotated ellipses. Resolve its
transforms once, keep the drawing order, and label the three clickable heads
separately from the leaves. Ordinary builds need neither Python nor SVG support.
"""

from pathlib import Path
import re
import sys
import xml.etree.ElementTree as ET

from svg_curves import color, ellipse, path, transform


def shapes(node, transforms=(), part="stem"):
    attrs = node.attrib
    tag = node.tag.split("}")[-1]
    transforms += tuple((op, list(map(float, args.split())))
                        for op, args in re.findall(r"(\w+)\(([^)]+)\)", attrs.get("transform", "")))
    if tag in ("svg", "g"):
        part = {"profil": "profile", "knospe": "bud", "blumenkrone": "bloom",
                "bluetenmitte": "bloom"}.get(attrs.get("id"), part)
        for child in node:
            yield from shapes(child, transforms, part)
    elif tag in ("path", "ellipse"):
        commands = path(attrs["d"]) if tag == "path" else ellipse(attrs)
        verbs, coordinates = [], []
        for verb, points in commands:
            verbs.append(verb)
            for point in points:
                coordinates.extend(round(16 * v) for v in transform(point, transforms))
        if not all(0 <= v < 65536 for v in coordinates):
            raise ValueError("Coordinate out of range")
        yield part, attrs, "".join(verbs), coordinates
    elif tag not in ("title", "desc"):
        raise ValueError(f"Unsupported element {tag}")


def generate(source):
    svg = ET.parse(source).getroot()
    if svg.get("viewBox") != "0 0 1960 800":
        raise ValueError("Check flower hit targets for the new viewBox")
    records, coords = [], []
    for part, attrs, verbs, points in shapes(svg):
        fill, edge = color(attrs["fill"]), color(attrs.get("stroke", "none"))
        width, opacity = float(attrs.get("stroke-width", 0)), float(attrs.get("opacity", 1))
        records.append(f'    {{.part = Part::{part}, .verbs = "{verbs}", .fill = {fill},'
                       f' .stroke = {edge}, .width = {width}F, .opacity = {opacity}F}},')
        coords.extend(points)
    print("""// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

// Generated from Window/Klatschmohn.svg by tools/import-klatschmohn.py.
// Coordinates are sixteenths of a viewBox unit. Zero paint means none.
// clang-format off
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace jugendstillook::details::poppy_art {

enum class Part : std::uint8_t { stem, profile, bloom, bud };

struct Shape {
  Part part;
  std::string_view verbs;
  std::uint32_t fill;
  std::uint32_t stroke;
  float width;
  float opacity;
};
""")
    print(f"inline constexpr std::array<Shape, {len(records)}> shapes{{{{")
    print("\n".join(records))
    print("}};\n")
    print(f"inline constexpr std::array<std::uint16_t, {len(coords)}> coordinates{{")
    for start in range(0, len(coords), 10):
        print("    " + ", ".join(map(str, coords[start:start+10])) + ",")
    print("};\n\n}  // namespace jugendstillook::details::poppy_art\n// clang-format on")


if __name__ == "__main__":
    generate(Path(sys.argv[1]))
