#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Shows the frames KWin draws around windows and measures them.

Usage: titlebar.py light|dark <directory for the pictures>

KWin itself takes no pictures without a graphics card. The module with which
KDE's settings preview a window decoration draws the same: an active window
above an inactive one, on gray. It prints the colors along lines through each
frame, as measure.py does: H through the middle of the title bar, V from top
to bottom through the middle, "corner" from left to right for the topmost
pixels, whose starts are the shape of the corner. Then the same line H for each
button under the mouse and pressed.
"""

import os
import sys

from PIL import Image
from PySide6.QtCore import QEvent, QPointF, Qt, QTimer, QUrl
from PySide6.QtGui import QMouseEvent
from PySide6.QtQuick import QQuickView, QQuickWindow, QSGRendererInterface
from PySide6.QtWidgets import QApplication

from measure import SCALE, runs, use_settings

WIDTH, HEIGHT = 600, 400
QML = """
import QtQuick
import org.kde.kwin.private.kdecoration as KDecoration

Rectangle {
    width: %(width)d
    height: 2 * %(height)d
    color: "#808080"
    KDecoration.Bridge {
        id: breeze
        plugin: "org.kde.breeze"
    }
    KDecoration.Settings {
        id: usual
        bridge: breeze.bridge
        borderSizesIndex: 0
    }
    Repeater {
        model: 2
        KDecoration.Decoration {
            required property int index
            y: index * %(height)d
            width: %(width)d
            height: %(height)d
            bridge: breeze.bridge
            settings: usual
            Component.onCompleted: {
                client.caption = "HI"
                client.active = index == 0
            }
        }
    }
}
""" % {"width": WIDTH, "height": HEIGHT}


def report(image, name, top):
    """The frame stands in the middle of its part; the shadow is a gray."""
    middle = WIDTH // 2 * SCALE
    column = [image.getpixel((middle, (top + y) * SCALE))
              for y in range(HEIGHT)]
    first = next(y for y, color in enumerate(column) if color[0] > 0x90
                 or color[2] > color[0] + 1)
    print(f"{name}: top edge at {first}")
    down = [(y / SCALE, (middle, top * SCALE + y))
            for y in range(HEIGHT * SCALE)]
    print("   V", runs(image, down))
    for row in (first + 14, first + 20):
        across = [(x / SCALE, (x, (top + row) * SCALE))
                  for x in range(WIDTH * SCALE)]
        print(f"   H at {row}", runs(image, across))
    for row in range(8 * SCALE):
        y = (top + first) * SCALE + row
        across = [(x / SCALE, (x, y)) for x in range(WIDTH * SCALE // 2)]
        print(f"   corner {row / SCALE:g}", runs(image, across)[-60:])


BUTTONS = {"minimize": 62, "maximize": 38, "close": 14}  # from the right edge


def mouse(app, view, kind, point, pressed):
    """Moves or presses the mouse at `point` and lets the frame redraw."""
    left, none = Qt.MouseButton.LeftButton, Qt.MouseButton.NoButton
    button = none if kind == QEvent.Type.MouseMove else left
    app.sendEvent(view, QMouseEvent(
        kind, point, QPointF(view.mapToGlobal(point.toPoint())), button,
        left if pressed else none, Qt.KeyboardModifier.NoModifier))
    for _ in range(20):
        app.processEvents()


def report_buttons(app, view, path, top, right):
    """The active window's buttons under the mouse and pressed."""
    for name, distance in BUTTONS.items():
        point = QPointF(right - distance, top + 14)
        for state, kind in (("hover", QEvent.Type.MouseMove),
                            ("pressed", QEvent.Type.MouseButtonPress)):
            mouse(app, view, kind, point, state == "pressed")
            view.grabWindow().save(f"{path}-{name}-{state}.png")
            image = Image.open(f"{path}-{name}-{state}.png").convert("RGBA")
            print(f"button-{name}-{state}")
            for row in (4, 14):
                across = [(x / SCALE - right,
                           (x, int((top + row) * SCALE)))
                          for x in range(int(point.x() - 14) * SCALE,
                                         int(point.x() + 14) * SCALE)]
                print(f"   H at {row}", runs(image, across))
        mouse(app, view, QEvent.Type.MouseButtonRelease,
              QPointF(right - 200, top + 14), False)
        mouse(app, view, QEvent.Type.MouseMove, QPointF(5, 5), False)


def main():
    mode, out = sys.argv[1:]
    use_settings(mode)
    QQuickWindow.setGraphicsApi(QSGRendererInterface.GraphicsApi.Software)
    app = QApplication(sys.argv[:1])
    source = f"{os.environ['XDG_RUNTIME_DIR']}/titlebar.qml"
    with open(source, "w", encoding="utf-8") as file:
        file.write(QML)
    view = QQuickView()
    view.setSource(QUrl.fromLocalFile(source))
    if view.status() != QQuickView.Status.Ready:
        sys.exit("\n".join(error.toString() for error in view.errors()))
    view.show()

    def measure():
        path = f"{out}/title-bar-{mode}.png"
        view.grabWindow().save(path)
        image = Image.open(path).convert("RGBA")
        print("== title bar", image.size)
        report(image, "title-bar", 0)
        report(image, "title-bar-inactive", HEIGHT)
        report_buttons(app, view, path.removesuffix(".png"), 53, 535)
        sys.stdout.flush()
        os._exit(0)

    QTimer.singleShot(800, measure)
    app.exec()


if __name__ == "__main__":
    main()
