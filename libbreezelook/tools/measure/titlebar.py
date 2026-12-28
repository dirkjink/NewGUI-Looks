#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Shows the frames KWin draws around windows and measures them.

Usage: titlebar.py breeze|oxygen light|dark <directory for the pictures>

KWin itself takes no pictures without a graphics card. The module with which
KDE's settings preview a window decoration draws the same: an active window
above an inactive one, on gray. It prints the colors along lines through each
frame, as measure.py does: H through the middle of the title bar, V from top
to bottom through the middle, "corner" from left to right for the topmost
pixels, whose starts are the shape of the corner. Then the same line H for each
button under the mouse and pressed.

Oxygen's shadow has a color of its own: it is also shown on black and on
white, from which its color and opacity follow. The preview draws it SCALE
times too large; report_shadow() prints it at the distances of KWin.
"""

import os
import sys
import traceback
from typing import NamedTuple

from PIL import Image
from PySide6.QtCore import QEvent, QPointF, Qt, QTimer, QUrl
from PySide6.QtGui import QColor, QMouseEvent
from PySide6.QtQuick import QQuickView, QQuickWindow, QSGRendererInterface
from PySide6.QtWidgets import QApplication

from measure import SCALE, runs, use_settings


class Frame(NamedTuple):
    """Where the preview draws a theme's frames, in pixels."""

    width: int  # of the part of the picture each window has
    height: int
    top: int  # the frame's edges in that part
    right: int
    middle: int  # the buttons' distance from the top edge
    buttons: dict[str, int]  # their distances from the right edge
    shadow: int  # how far a shadow with a color of its own reaches, or 0


FRAMES = {
    "breeze": Frame(600, 400, 53, 535, 14,
                    {"minimize": 62, "maximize": 38, "close": 14}, 0),
    "oxygen": Frame(1000, 800, 172, 828, 16,
                    {"minimize": 72, "maximize": 44, "close": 16}, 40),
}
QML = """
import QtQuick
import org.kde.kwin.private.kdecoration as KDecoration

Rectangle {
    width: %(width)d
    height: 2 * %(height)d
    color: "#808080"
    KDecoration.Bridge {
        id: frames
        plugin: "org.kde.%(theme)s"
    }
    KDecoration.Settings {
        id: usual
        bridge: frames.bridge
        borderSizesIndex: 0
    }
    Repeater {
        model: 2
        KDecoration.Decoration {
            required property int index
            y: index * %(height)d
            width: %(width)d
            height: %(height)d
            bridge: frames.bridge
            settings: usual
            Component.onCompleted: {
                client.caption = "HI"
                client.active = index == 0
            }
        }
    }
}
"""


def report(image, name, top, frame):
    """The frame in the part of the picture that begins at `top`."""
    middle = frame.width // 2 * SCALE
    first = frame.top
    print(f"{name}: top edge at {first}")
    down = [(y / SCALE, (middle, top * SCALE + y))
            for y in range(frame.height * SCALE)]
    print("   V", runs(image, down))
    for row in (first + 14, first + 20):
        across = [(x / SCALE, (x, (top + row) * SCALE))
                  for x in range(frame.width * SCALE)]
        print(f"   H at {row}", runs(image, across))
    for row in range(8 * SCALE):
        y = (top + first) * SCALE + row
        across = [(x / SCALE, (x, y)) for x in range(frame.width * SCALE // 2)]
        print(f"   corner {row / SCALE:g}", runs(image, across)[-60:])


def mouse(app, view, kind, point, pressed):
    """Moves or presses the mouse at `point` and lets the frame redraw."""
    left, none = Qt.MouseButton.LeftButton, Qt.MouseButton.NoButton
    button = none if kind == QEvent.Type.MouseMove else left
    app.sendEvent(view, QMouseEvent(
        kind, point, QPointF(view.mapToGlobal(point.toPoint())), button,
        left if pressed else none, Qt.KeyboardModifier.NoModifier))
    for _ in range(20):
        app.processEvents()


def report_buttons(app, view, path, frame):
    """The active window's buttons under the mouse and pressed."""
    top, right, middle = frame.top, frame.right, frame.middle
    for name, distance in frame.buttons.items():
        point = QPointF(right - distance, top + middle)
        for state, kind in (("hover", QEvent.Type.MouseMove),
                            ("pressed", QEvent.Type.MouseButtonPress)):
            mouse(app, view, kind, point, state == "pressed")
            view.grabWindow().save(f"{path}-{name}-{state}.png")
            image = Image.open(f"{path}-{name}-{state}.png").convert("RGBA")
            print(f"button-{name}-{state}")
            for row in (4, middle):
                across = [(x / SCALE - right,
                           (x, int((top + row) * SCALE)))
                          for x in range(int(point.x() - 14) * SCALE,
                                         int(point.x() + 14) * SCALE)]
                print(f"   H at {row}", runs(image, across))
        mouse(app, view, QEvent.Type.MouseButtonRelease,
              QPointF(right - 200, top + middle), False)
        mouse(app, view, QEvent.Type.MouseMove, QPointF(5, 5), False)


def report_shadow(app, view, path, frame):
    """The shadow above, beside and below both windows: from the distance on,
    its color and opacity."""
    images = []
    for name in ("black", "white"):
        view.rootObject().setProperty("color", QColor(name))
        for _ in range(20):
            app.processEvents()
        view.grabWindow().save(f"{path}-{name}.png")
        images.append(Image.open(f"{path}-{name}.png").convert("RGB"))
    # a pixel of KWin's shadow: SCALE pixels of the preview, which are SCALE
    # pixels of the picture each
    pixel = SCALE * SCALE
    for part, name in enumerate(("active", "inactive")):
        top = part * frame.height
        middle = top + frame.height // 2
        print(f"shadow-{name}")
        for side in ("above", "beside", "below"):
            line = []
            for distance in range(frame.shadow):
                at = (frame.shadow - distance) * pixel - pixel // 2
                point = {
                    "above": (frame.width // 2 * SCALE, top * SCALE + at),
                    "beside": (at, middle * SCALE),
                    "below": (frame.width // 2 * SCALE,
                              (top + frame.height) * SCALE - 1 - at),
                }[side]
                black, white = (image.getpixel(point) for image in images)
                opacity = 1 - sum(w - b for w, b in zip(white, black)) / 765
                color = [round(min(255, b / opacity)) if opacity > 0.004 else 0
                         for b in black]
                line.append(f"{distance}:#{bytes(color).hex().upper()}"
                            f"@{opacity:.3f}")
            print(f"   {side}", " ".join(line))


def main():
    theme, mode, out = sys.argv[1:]
    frame = FRAMES[theme]
    use_settings(theme, mode)
    QQuickWindow.setGraphicsApi(QSGRendererInterface.GraphicsApi.Software)
    app = QApplication(sys.argv[:1])
    source = f"{os.environ['XDG_RUNTIME_DIR']}/titlebar.qml"
    with open(source, "w", encoding="utf-8") as file:
        file.write(QML % {"theme": theme, "width": frame.width,
                          "height": frame.height})
    view = QQuickView()
    view.setSource(QUrl.fromLocalFile(source))
    if view.status() != QQuickView.Status.Ready:
        sys.exit("\n".join(error.toString() for error in view.errors()))
    view.show()

    def measure():
        path = f"{out}/title-bar-{mode}"
        view.grabWindow().save(f"{path}.png")
        image = Image.open(f"{path}.png").convert("RGBA")
        print("== title bar", image.size)
        report(image, "title-bar", 0, frame)
        report(image, "title-bar-inactive", frame.height, frame)
        report_buttons(app, view, path, frame)
        if frame.shadow > 0:
            report_shadow(app, view, path, frame)

    def measure_and_leave():
        # the event loop would go on after an exception
        status = 0
        try:
            measure()
        except Exception:
            traceback.print_exc()
            status = 1
        sys.stdout.flush()
        os._exit(status)

    QTimer.singleShot(800, measure_and_leave)
    app.exec()


if __name__ == "__main__":
    main()
