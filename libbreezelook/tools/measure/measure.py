#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Shows Qt 6's controls in a style of KDE and measures them.

Usage: measure.py breeze|oxygen light|dark <directory for the pictures>

For every control and state it prints the name, x, y, width, height and text
color, and the colors along two lines: H from left to right through the middle,
V from top to bottom, 7 pixels from the left edge. An entry "2:#E6E6E7" means:
from 2 pixels after the control's edge on, this color. The lines begin 4 pixels
outside the control. Runs in the container of the Dockerfile beside it.
"""

import os
import shutil
import sys

from PIL import Image
from PySide6.QtCore import QPoint, QRect, Qt
from PySide6.QtGui import (
    QFont, QFontMetrics, QPalette, QStandardItem, QStandardItemModel)
from PySide6.QtWidgets import (
    QApplication, QCheckBox, QComboBox, QFrame, QGridLayout, QGroupBox, QLabel,
    QLineEdit, QListWidget, QMenu, QMenuBar, QProgressBar, QProxyStyle,
    QPushButton, QRadioButton, QScrollBar, QSlider, QSpinBox, QStyle,
    QTabWidget, QTextEdit, QToolButton, QTreeView, QWidget)

SCALE = 4
OUTSIDE = 4
FROM_LEFT = 7

State = QStyle.StateFlag
STATES = ("rest", "hover", "pressed", "focus", "disabled")


class StateStyle(QProxyStyle):
    """The style, told the state a control is measured in: without a screen there
    is no mouse and no active window."""

    def change(self, option, widget):
        while widget is not None and widget.property("measured") is None:
            widget = widget.parentWidget()
        state = option.state | State.State_Active
        state &= ~(State.State_HasFocus | State.State_MouseOver)
        name = widget.property("measured") if widget is not None else "rest"
        if name in ("hover", "pressed"):
            state |= State.State_MouseOver
        if name == "pressed":
            state |= State.State_Sunken
            state &= ~State.State_Raised
        if name == "focus":
            state |= State.State_HasFocus | State.State_KeyboardFocusChange
        option.state = state

    def drawPrimitive(self, element, option, painter, widget=None):
        self.change(option, widget)
        super().drawPrimitive(element, option, painter, widget)

    def drawControl(self, element, option, painter, widget=None):
        if element == QStyle.ControlElement.CE_MenuBarItem:
            titles = [widget.actionGeometry(action).x()
                      for action in widget.actions()]
            number = titles.index(option.rect.x())
            option.state |= State.State_Active
            if number > 0:
                option.state |= State.State_Selected
            if number > 1:
                option.state |= State.State_Sunken
        elif element != QStyle.ControlElement.CE_MenuItem:
            self.change(option, widget)
        super().drawControl(element, option, painter, widget)

    def drawComplexControl(self, control, option, painter, widget=None):
        self.change(option, widget)
        part = widget.property("part") if widget is not None else None
        if part is not None:
            option.activeSubControls = QStyle.SubControl(part)
        super().drawComplexControl(control, option, painter, widget)


def in_state(widget, name, part=None):
    widget.setProperty("measured", name)
    if part is not None and name in ("hover", "pressed"):
        widget.setProperty("part", part.value)
    widget.setEnabled(name != "disabled")
    return widget


def buttons():
    for kind in ("normal", "default", "flat", "tool"):
        for on in (False, True):
            for name in STATES:
                if kind == "tool":
                    button = QToolButton(text="    ", autoRaise=True)
                else:
                    button = QPushButton("    ")
                    button.setFlat(kind == "flat")
                    button.setDefault(kind == "default")
                button.setCheckable(True)
                button.setChecked(on)
                yield (f"button-{kind}-{'on' if on else 'off'}-{name}",
                       in_state(button, name))


def marks():
    for kind in ("check", "radio"):
        for value in ("off", "on", "mixed"):
            if value == "mixed" and kind == "radio":
                continue
            for name in STATES:
                mark = QCheckBox() if kind == "check" else QRadioButton()
                if value == "mixed":
                    mark.setTristate(True)
                    mark.setCheckState(Qt.CheckState.PartiallyChecked)
                else:
                    mark.setChecked(value == "on")
                mark.setText("    ")  # the focus is a line below the label
                yield f"{kind}-{value}-{name}", in_state(mark, name)


def fields():
    for name in STATES:
        entry = QLineEdit()
        entry.setFixedWidth(120)
        yield f"entry-{name}", in_state(entry, name)
        spin = QSpinBox(value=5)
        spin.setFixedWidth(120)
        yield (f"spin-{name}",
               in_state(spin, name, QStyle.SubControl.SC_SpinBoxUp))
        combo = QComboBox()
        combo.addItem("    ")
        combo.setFixedWidth(120)
        yield f"drop-down-{name}", in_state(combo, name)
        editable = QComboBox(editable=True)
        editable.setFixedWidth(120)
        yield f"combo-{name}", in_state(editable, name)


def ranges():
    for name in STATES:
        scale = QSlider(Qt.Orientation.Horizontal, minimum=0, maximum=10,
                        value=4)
        scale.setFixedWidth(200)
        yield (f"scale-{name}",
               in_state(scale, name, QStyle.SubControl.SC_SliderHandle))
    ticks = QSlider(Qt.Orientation.Horizontal, minimum=0, maximum=10, value=4)
    ticks.setTickPosition(QSlider.TickPosition.TicksBelow)
    ticks.setFixedWidth(200)
    yield "scale-ticks", in_state(ticks, "rest")
    progress = QProgressBar(minimum=0, maximum=10, value=4, textVisible=False)
    progress.setFixedWidth(200)
    yield "progress", in_state(progress, "rest")
    for name in ("rest", "hover", "pressed", "disabled"):
        bar = QScrollBar(Qt.Orientation.Vertical, minimum=0, maximum=70,
                         value=20, pageStep=30)
        bar.setFixedHeight(120)
        yield (f"scroll-bar-{name}",
               in_state(bar, name, QStyle.SubControl.SC_ScrollBarSlider))


def table(sort):
    model = QStandardItemModel(0, 2)
    model.setHorizontalHeaderLabels(["HI", "HI"])
    for _ in range(4):
        model.appendRow([QStandardItem(" "), QStandardItem(" ")])
    model.item(0).appendRow([QStandardItem(" ")])
    view = QTreeView()
    view.setModel(model)
    model.setParent(view)
    view.setFixedSize(240, 130)
    view.setSortingEnabled(sort)
    view.expandAll()
    view.setCurrentIndex(model.index(1, 0))
    return view


def containers():
    for name in ("rest", "hover"):
        tabs = QTabWidget()
        for _ in range(3):
            tabs.addTab(QWidget(), "     ")
        tabs.setFixedSize(300, 100)
        yield f"tabs-{name}", in_state(tabs, name)
    box = QGroupBox("Group")
    box.setFixedSize(200, 90)
    yield "group", in_state(box, "rest")
    for name, shape in (("line", QFrame.Shape.HLine),
                        ("panel", QFrame.Shape.StyledPanel)):
        frame = QFrame(frameShape=shape)
        frame.setFrameShadow(QFrame.Shadow.Sunken)
        frame.setFixedSize(200, 60 if name == "panel" else 5)
        yield name, in_state(frame, "rest")
    text = QTextEdit()
    text.setFixedSize(200, 60)
    yield "text", in_state(text, "rest")
    text = QTextEdit()
    text.setFixedSize(200, 60)
    yield "text-focus", in_state(text, "focus")
    for name in ("rest", "hover"):
        rows = QListWidget()
        rows.addItems([" "] * 4)
        rows.setCurrentRow(1)
        rows.setFixedSize(200, 110)
        yield f"list-{name}", in_state(rows, name)
    for name in ("rest", "hover", "pressed"):
        yield f"table-{name}", in_state(table(False), name)
    yield "table-sorted", in_state(table(True), "rest")
    bar = QMenuBar()
    for _ in range(3):  # at rest, under the mouse, open (StateStyle)
        bar.addMenu("HI")
    bar.setFixedWidth(200)
    yield "menu-bar", in_state(bar, "rest")
    yield "label", QLabel("HI")


def menu():
    items = QMenu()
    items.addAction("    ")
    chosen = items.addAction("    ")
    items.addSeparator()
    checked = items.addAction("    ")
    checked.setCheckable(True)
    checked.setChecked(True)
    items.addMenu("    ")
    items.addAction("    ").setEnabled(False)
    items.setActiveAction(chosen)
    items.resize(items.sizeHint())
    return items


def hexadecimal(pixel):
    red, green, blue, alpha = pixel
    opacity = "" if alpha == 255 else f"@{alpha / 255:.2f}"
    return f"#{red:02X}{green:02X}{blue:02X}{opacity}"


def runs(image, points):
    """Where along `points`, pairs of a position and a pixel, the color
    changes, and to what."""
    result = []
    last = None
    for position, (x, y) in points:
        if not (0 <= x < image.width and 0 <= y < image.height):
            continue
        color = image.getpixel((x, y))
        if color != last:
            result.append(f"{position:g}:{hexadecimal(color)}")
            last = color
    return " ".join(result)


def report_area(image, name, area, text=""):
    x, y, width, height = area.x(), area.y(), area.width(), area.height()
    print(f"{name} {x} {y} {width} {height} {text}")

    def along(length):
        return [step / SCALE - OUTSIDE
                for step in range(int((length + 2 * OUTSIDE) * SCALE))]

    middle = int((y + height / 2) * SCALE)
    column = int((x + FROM_LEFT) * SCALE)
    print("   H", runs(image, [(at, (int((x + at) * SCALE), middle))
                               for at in along(width)]))
    print("   V", runs(image, [(at, (column, int((y + at) * SCALE)))
                               for at in along(height)]))


def report(window, image, name, widget):
    area = QRect(widget.mapTo(window, QPoint(0, 0)), widget.size())
    text = widget.palette().color(widget.foregroundRole()).name().upper()
    report_area(image, name, area, f"text {text}")
    # the parts that have an area of their own
    parts = []
    if isinstance(widget, QTabWidget):
        bar = widget.tabBar()
        parts = [(f"tab{i}", bar, bar.tabRect(i)) for i in range(bar.count())]
    elif isinstance(widget, (QMenu, QMenuBar)):
        parts = [(f"item{i}", widget, widget.actionGeometry(action))
                 for i, action in enumerate(widget.actions())]
    elif isinstance(widget, QTreeView):
        header = widget.header()
        parts = [(f"title{i}", header.viewport(),
                  QRect(header.sectionViewportPosition(i), 0,
                        header.sectionSize(i), header.height()))
                 for i in range(2)]
        parts += [(f"row{i}", widget.viewport(),
                   widget.visualRect(widget.model().index(i, 0)))
                  for i in range(3)]
    elif isinstance(widget, QListWidget):
        parts = [(f"row{i}", widget.viewport(),
                  widget.visualItemRect(widget.item(i))) for i in range(2)]
    for part, parent, place in parts:
        report_area(image, f"{name}/{part}",
                    QRect(parent.mapTo(window, place.topLeft()), place.size()))


def picture(window, path, controls):
    window.grab().save(path)
    image = Image.open(path).convert("RGBA")
    print("==", os.path.basename(path), image.size, window.size().toTuple())
    for control, widget in controls:
        report(window, image, control, widget)


def palette_report(app):
    print("== palette")
    for group in (QPalette.ColorGroup.Active, QPalette.ColorGroup.Inactive,
                  QPalette.ColorGroup.Disabled):
        for role in QPalette.ColorRole:
            if role != QPalette.ColorRole.NColorRoles:
                color = app.palette().color(group, role)
                print(f"{group.name} {role.name} {color.name().upper()}")
    print("== metrics")
    style = app.style()
    for metric in QStyle.PixelMetric:
        if (metric != QStyle.PixelMetric.PM_CustomBase
                and "Dialog" not in metric.name):
            print(metric.name, style.pixelMetric(metric))


# The name of a style in Qt and its files of colors
THEMES = {"breeze": ("Breeze", "BreezeLight", "BreezeDark"),
          "oxygen": ("Oxygen", "Oxygen", "OxygenDark")}


def use_settings(theme, mode):
    """The settings of a new user of Plasma, without animations and without a
    screen; returns the file of the colors."""
    home = f"{os.environ['XDG_RUNTIME_DIR']}/{mode}"
    os.makedirs(home, exist_ok=True)
    os.environ["XDG_CONFIG_HOME"] = home
    widget_style, light, dark = THEMES[theme]
    name = dark if mode == "dark" else light
    scheme = f"/usr/share/color-schemes/{name}.colors"
    shutil.copyfile(scheme, f"{home}/kdeglobals")
    with open(f"{home}/kdeglobals", "a", encoding="utf-8") as settings:
        settings.write("\n[KDE]\nAnimationDurationFactor=0\n"
                       f"widgetStyle={widget_style}\n")
    # Oxygen has settings of its own: no fading, and the window in one color,
    # which would show through its controls otherwise
    with open(f"{home}/oxygenrc", "w", encoding="utf-8") as settings:
        settings.write("[Common]\nUseBackgroundGradient=false\n"
                       "[Style]\nAnimationsEnabled=false\n"
                       "UseBackgroundGradient=false\n"
                       "[Windeco]\nAnimationsEnabled=false\n"
                       "UseBackgroundGradient=false\n")
    os.environ["QT_QPA_PLATFORM"] = "offscreen"
    os.environ["QT_SCALE_FACTOR"] = str(SCALE)
    return scheme


def main():
    theme, mode, out = sys.argv[1:]
    scheme = use_settings(theme, mode)
    app = QApplication(sys.argv[:1])
    app.setProperty("KDE_COLOR_SCHEME_PATH", scheme)
    app.setFont(QFont("Noto Sans", 10))
    style = StateStyle(theme)
    app.setStyle(style)
    print("style", style.baseStyle().metaObject().className(), "font",
          app.font().family(), QFontMetrics(app.font()).height())
    palette_report(app)
    for make, columns in ((buttons, 5), (marks, 5), (fields, 4), (ranges, 5),
                          (containers, 3)):
        window = QWidget()
        grid = QGridLayout(window)
        grid.setContentsMargins(16, 16, 16, 16)
        grid.setSpacing(16)
        controls = list(make())
        for number, (_, widget) in enumerate(controls):
            grid.addWidget(widget, number // columns, number % columns,
                           Qt.AlignmentFlag.AlignLeft
                           | Qt.AlignmentFlag.AlignVCenter)
        window.show()
        window.activateWindow()
        for _ in range(10):
            app.processEvents()
        if not window.isActiveWindow():
            sys.exit("the window is not active: its colors would be others")
        picture(window, f"{out}/{make.__name__}-{mode}.png", controls)
        window.hide()
    items = menu()
    picture(items, f"{out}/menu-{mode}.png", [("menu", items)])
    sys.stdout.flush()
    # not through the destructors, whose order PySide does not keep
    os._exit(0)


if __name__ == "__main__":
    main()
