# SPDX-FileCopyrightText: 2027 The NewGUI Authors
#
# SPDX-License-Identifier: MIT

"""Convert the path and transform subset used by the Jugendstil artwork."""

import math
import re


def transform(point, transforms):
    x, y = point
    for name, args in reversed(transforms):
        if name == "translate":
            x += args[0]
            y += args[1] if len(args) > 1 else 0
        elif name == "scale":
            x *= args[0]
            y *= args[-1]
        elif name == "rotate":
            angle, cx, cy = args if len(args) == 3 else (args[0], 0, 0)
            c, s = math.cos(math.radians(angle)), math.sin(math.radians(angle))
            x, y = cx + c * (x - cx) - s * (y - cy), cy + s * (x - cx) + c * (y - cy)
        elif name == "matrix":
            a, b, c, d, tx, ty = args
            x, y = a * x + c * y + tx, b * x + d * y + ty
        else:
            raise ValueError(f"Unknown transform {name}")
    return x, y


def path(data):
    # Turn every quadratic into its mathematically equivalent cubic.
    if re.search(r"[^MLQCZHVSl0-9.,\s-]", data):
        raise ValueError(f"Unsupported path syntax in {data}")
    reflected = None
    for verb, coords in re.findall(r"([MLQCZHVSl])([^MLQCZHVSl]*)", data):
        values = [float(v) for v in re.split(r"[\s,]+", coords.strip()) if v]
        if len(values) != {"M": 2, "L": 2, "C": 6, "Q": 4, "Z": 0, "H": 1, "V": 1, "S": 4, "l": 2}[verb]:
            raise ValueError(f"Unexpected {verb} coordinates {coords}")
        points = list(zip(values[::2], values[1::2]))
        if verb == "H":
            verb, points = "L", [(values[0], current[1])]
        elif verb == "V":
            verb, points = "L", [(current[0], values[0])]
        elif verb == "l":
            verb, points = "L", [(current[0] + values[0], current[1] + values[1])]
        elif verb == "S":
            verb, points = "C", [reflected or current, *points]
        reflected = None
        if verb == "C":
            reflected = tuple(2 * end - ctrl for end, ctrl in zip(points[2], points[1]))
        if verb == "Q":
            control, end = points
            points = [tuple((a + 2 * b) / 3 for a, b in zip(p, control))
                      for p in (current, end)] + [end]
            verb = "C"
        if verb == "M":
            start = points[0]
        current = points[-1] if points else start
        yield verb, points


def ellipse(attrs):
    # Four cubic arcs. The rotation comes from the SVG.
    if "r" in attrs:
        attrs = dict(attrs, rx=attrs["r"], ry=attrs["r"])
    cx, cy, rx, ry = (float(attrs[k]) for k in ("cx", "cy", "rx", "ry"))
    k = 4 * (math.sqrt(2) - 1) / 3
    yield "M", [(cx + rx, cy)]
    for i, j in ((1, 0), (0, 1), (-1, 0), (0, -1)):
        yield "C", [(cx + rx * (i - k * j), cy + ry * (j + k * i)),
                    (cx + rx * (k * i - j), cy + ry * (i + k * j)),
                    (cx - rx * j, cy + ry * i)]
    yield "Z", []


def color(value):
    return "0" if value == "none" else "0x" + value.removeprefix("#").upper()
