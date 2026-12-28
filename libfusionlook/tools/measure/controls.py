#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Draws the controls of Qt's style Fusion, one picture for each state.

Usage: controls.py <light|dark> <directory for the pictures>

A control begins 4 pixels from the left and upper edge of its picture. names.txt
gets the colors and sizes Qt gives by name.
"""

import pathlib
import sys

from PyQt6.QtCore import QEventLoop, QRect, Qt, QTimer
from PyQt6.QtGui import QColor, QFont, QFontMetrics, QImage, QPainter, QPalette
from PyQt6.QtWidgets import (
    QAbstractSpinBox, QApplication, QGroupBox, QMdiArea, QSlider, QStyle,
    QStyleOption, QStyleOptionButton, QStyleOptionComboBox, QStyleOptionFrame,
    QStyleOptionHeader, QStyleOptionMenuItem, QStyleOptionProgressBar,
    QStyleOptionSlider, QStyleOptionSpinBox, QStyleOptionTitleBar,
    QStyleOptionToolBar, QStyleOptionToolButton, QTabWidget, QTreeWidget,
    QTreeWidgetItem, QWidget)

MARGIN = 4
State = QStyle.StateFlag
Control = QStyle.ControlElement
Complex = QStyle.ComplexControl
Primitive = QStyle.PrimitiveElement
Part = QStyle.SubControl
Item = QStyleOptionMenuItem

ENABLED = State.State_Enabled | State.State_Active
RAISED = ENABLED | State.State_Raised
FOCUS = State.State_HasFocus | State.State_KeyboardFocusChange
STATES = {
    "rest": RAISED,
    "hover": RAISED | State.State_MouseOver,
    "pressed": ENABLED | State.State_Sunken,
    "on": ENABLED | State.State_On,
    "focus": RAISED | FOCUS,
    "disabled": State.State_None,
    "disabled-on": State.State_On,
}


class Sheet:
    """Draws with the style and saves pictures."""

    def __init__(self, app, out):
        self.app = app
        self.out = out
        self.style = app.style()
        self.palette = app.palette()
        self.font = app.font()

    def option(self, kind, rect, state, **values):
        option = kind()
        option.rect = QRect(rect)
        option.state = state
        option.fontMetrics = QFontMetrics(self.font)
        palette = QPalette(self.palette)
        if not state & State.State_Enabled:
            palette.setCurrentColorGroup(QPalette.ColorGroup.Disabled)
        option.palette = palette
        for name, value in values.items():
            setattr(option, name, value)
        return option

    def draw(self, name, size, how, element, kind, state, **values):
        """Saves what the style's method \a how draws of \a element."""
        width, height = size
        image = QImage(width + 2 * MARGIN, height + 2 * MARGIN,
                       QImage.Format.Format_RGB32)
        image.fill(self.palette.color(QPalette.ColorRole.Window))
        painter = QPainter(image)
        painter.setFont(self.font)
        painter.translate(MARGIN, MARGIN)
        rect = QRect(0, 0, width, height)
        how(element, self.option(kind, rect, state, **values), painter)
        painter.end()
        image.save(str(self.out / f"{name}.png"))

    def control(self, name, size, element, kind, state, **values):
        self.draw(name, size, self.style.drawControl, element, kind, state,
                  **values)

    def complex(self, name, size, element, kind, state, **values):
        self.draw(name, size, self.style.drawComplexControl, element, kind,
                  state, subControls=Part.SC_All, **values)

    def primitive(self, name, size, element, kind, state, **values):
        self.draw(name, size, self.style.drawPrimitive, element, kind, state,
                  **values)

    def widget(self, name, widget, width, height, focus=None):
        """Saves a whole widget, without a margin."""
        widget.resize(width, height)
        widget.show()
        if focus:
            focus.setFocus(Qt.FocusReason.TabFocusReason)
        loop = QEventLoop()
        QTimer.singleShot(40, loop.quit)
        loop.exec()
        widget.grab().save(str(self.out / f"{name}.png"))


def write_names(sheet):
    lines = []
    for group in ("Active", "Disabled"):
        for role in QPalette.ColorRole:
            if role.name not in ("NColorRoles", "NoRole"):
                color = sheet.palette.color(
                    getattr(QPalette.ColorGroup, group), role)
                name = color.name(QColor.NameFormat.HexArgb)
                lines.append(f"{group} {role.name} {name}")
    lines += [f"{metric.name} {sheet.style.pixelMetric(metric)}"
              for metric in QStyle.PixelMetric]
    (sheet.out / "names.txt").write_text("\n".join(lines) + "\n")


def draw_buttons(sheet, name, state):
    mark = state if state & State.State_On else state | State.State_Off
    sheet.control(f"button-{name}", (60, 24), Control.CE_PushButton,
                  QStyleOptionButton, state, text="OK")
    sheet.control(f"check-{name}", (60, 18), Control.CE_CheckBox,
                  QStyleOptionButton, mark, text="OK")
    sheet.control(f"radio-{name}", (60, 18), Control.CE_RadioButton,
                  QStyleOptionButton, mark, text="OK")
    sheet.complex(f"tool-{name}", (30, 24), Complex.CC_ToolButton,
                  QStyleOptionToolButton, state | State.State_AutoRaise,
                  text="A", activeSubControls=Part.SC_ToolButton)


def draw_fields(sheet, name, state):
    sheet.primitive(f"field-{name}", (60, 24), Primitive.PE_PanelLineEdit,
                    QStyleOptionFrame, state | State.State_Sunken, lineWidth=1)
    sheet.complex(f"drop-down-{name}", (80, 24), Complex.CC_ComboBox,
                  QStyleOptionComboBox, state, editable=False,
                  activeSubControls=Part.SC_ComboBoxArrow)
    step = QAbstractSpinBox.StepEnabledFlag
    sheet.complex(f"spinner-{name}", (60, 24), Complex.CC_SpinBox,
                  QStyleOptionSpinBox, state, frame=True,
                  activeSubControls=Part.SC_SpinBoxUp,
                  stepEnabled=step.StepUpEnabled | step.StepDownEnabled)


def draw_bars(sheet, name, state):
    for upright in (False, True):
        way = "upright" if upright else "level"
        values = {
            "minimum": 0,
            "maximum": 100,
            "sliderPosition": 40,
            "sliderValue": 40,
            "orientation": (Qt.Orientation.Vertical if upright else
                            Qt.Orientation.Horizontal),
        }
        turned = state if upright else state | State.State_Horizontal
        sheet.complex(f"slider-{way}-{name}",
                      (28, 120) if upright else (120, 28), Complex.CC_Slider,
                      QStyleOptionSlider, turned, upsideDown=upright,
                      tickPosition=QSlider.TickPosition.TicksBelow,
                      tickInterval=20, activeSubControls=Part.SC_SliderHandle,
                      **values)
        if name.startswith("disabled"):
            values.update(maximum=0, sliderPosition=0, sliderValue=0)
        for part, active in (("thumb", Part.SC_ScrollBarSlider),
                             ("arrow", Part.SC_ScrollBarSubLine)):
            sheet.complex(f"scroll-bar-{part}-{way}-{name}",
                          (14, 120) if upright else (120, 14),
                          Complex.CC_ScrollBar, QStyleOptionSlider, turned,
                          pageStep=40, activeSubControls=active, **values)


def draw_menus(sheet, name, state):
    kinds = Item.MenuItemType
    checks = Item.CheckType
    items = {
        "item": (kinds.Normal, checks.NotCheckable),
        "check": (kinds.Normal, checks.NonExclusive),
        "radio": (kinds.Normal, checks.Exclusive),
        "submenu": (kinds.SubMenu, checks.NotCheckable),
        "line": (kinds.Separator, checks.NotCheckable),
    }
    chosen = State.State_Selected if name == "hover" else State.State_None
    for item, (kind, check) in items.items():
        size = (100, 9 if item == "line" else 22)
        sheet.control(f"menu-{item}-{name}", size, Control.CE_MenuItem, Item,
                      (state & ~State.State_MouseOver) | chosen, text="Open",
                      menuItemType=kind, checkType=check, checked=True,
                      menuHasCheckableItems=True, font=sheet.font,
                      menuRect=QRect(0, 0, *size))
    if name in ("rest", "pressed"):
        chosen = State.State_Selected if name == "pressed" else chosen
        sheet.control(f"menu-bar-{name}", (50, 22), Control.CE_MenuBarItem,
                      Item, state | chosen, text="File", font=sheet.font,
                      menuItemType=kinds.Normal, menuRect=QRect(0, 0, 50, 22))


def draw_single_parts(sheet):
    feature = QStyleOptionButton.ButtonFeature
    for name, features in (("default", feature.DefaultButton),
                           ("flat", feature.Flat), ("menu", feature.HasMenu)):
        sheet.control(f"button-{name}", (60, 24), Control.CE_PushButton,
                      QStyleOptionButton, RAISED, text="OK", features=features)
    sheet.control("check-mixed", (60, 18), Control.CE_CheckBox,
                  QStyleOptionButton, ENABLED | State.State_NoChange, text="OK")
    sheet.control("progress", (100, 20), Control.CE_ProgressBar,
                  QStyleOptionProgressBar, ENABLED | State.State_Horizontal,
                  minimum=0, maximum=100, progress=40)
    sheet.control("splitter", (6, 60), Control.CE_Splitter, QStyleOption,
                  ENABLED | State.State_Horizontal)
    sheet.control("tool-bar", (60, 30), Control.CE_ToolBar,
                  QStyleOptionToolBar, ENABLED | State.State_Horizontal,
                  lineWidth=1)
    sheet.control("menu-bar", (50, 22), Control.CE_MenuBarEmptyArea, Item,
                  ENABLED)
    sheet.primitive("menu", (60, 60), Primitive.PE_PanelMenu, QStyleOption,
                    ENABLED)
    sheet.primitive("frame", (60, 60), Primitive.PE_Frame, QStyleOptionFrame,
                    ENABLED | State.State_Sunken, lineWidth=1)
    sheet.primitive("tool-tip", (60, 20), Primitive.PE_PanelTipLabel,
                    QStyleOptionFrame, ENABLED, lineWidth=1)


def draw_title_buttons(sheet):
    window = Qt.WindowType
    flags = (window.Window | window.WindowTitleHint |
             window.WindowMinMaxButtonsHint | window.WindowCloseButtonHint)
    for button, part in (("close", Part.SC_TitleBarCloseButton),
                         ("maximize", Part.SC_TitleBarMaxButton),
                         ("minimize", Part.SC_TitleBarMinButton)):
        for name, state in (("hover", State.State_MouseOver),
                            ("pressed", State.State_Sunken)):
            sheet.complex(f"{button}-{name}", (240, 24), Complex.CC_TitleBar,
                          QStyleOptionTitleBar, ENABLED | state, text="Window",
                          titleBarState=int(State.State_Active.value),
                          titleBarFlags=flags, activeSubControls=part)


def draw_widgets(sheet):
    for side in ("North", "South", "West", "East"):
        tabs = QTabWidget()
        tabs.setTabPosition(getattr(QTabWidget.TabPosition, side))
        for name in ("One", "Two", "Three"):
            tabs.addTab(QWidget(), name)
        tabs.setCurrentIndex(1)
        sheet.widget(f"tabs-{side.lower()}", tabs, 180, 120)
    sheet.widget("group", QGroupBox("Group"), 120, 80)

    tree = QTreeWidget()
    tree.setHeaderLabels(["Name", "Size"])
    tree.setSortingEnabled(True)
    first = QTreeWidgetItem(tree, ["Alpha", "1"])
    QTreeWidgetItem(first, ["Child", "2"])
    first.setExpanded(True)
    QTreeWidgetItem(QTreeWidgetItem(tree, ["Beta", "3"]), ["Child"])
    tree.setCurrentItem(first)
    sheet.widget("tree", tree, 240, 120, focus=tree)

    windows = QMdiArea()
    for place, name in enumerate(("Behind", "Window")):
        window = windows.addSubWindow(QWidget())
        window.setWindowTitle(name)
        window.setGeometry(10 + 20 * place, 10 + 130 * place, 240, 110)
        window.show()
    sheet.widget("windows", windows, 300, 270)


def main():
    scheme, out = sys.argv[1:3]
    app = QApplication(["controls"])
    app.styleHints().setColorScheme(Qt.ColorScheme.Dark if scheme == "dark" else
                                    Qt.ColorScheme.Light)
    app.setStyle("Fusion")
    app.setPalette(app.style().standardPalette())
    font = QFont("DejaVu Sans")
    font.setPixelSize(12)
    font.setStyleStrategy(QFont.StyleStrategy.NoAntialias)
    app.setFont(font)
    app.processEvents()

    sheet = Sheet(app, pathlib.Path(out))
    write_names(sheet)
    header = QStyleOptionHeader
    for name, state in STATES.items():
        draw_buttons(sheet, name, state)
        draw_fields(sheet, name, state)
        draw_bars(sheet, name, state)
        draw_menus(sheet, name, state)
        sheet.control(f"title-{name}", (60, 22), Control.CE_Header, header,
                      state | State.State_Horizontal, text="Name",
                      position=header.SectionPosition.Beginning,
                      sortIndicator=header.SortIndicator.SortDown)
    draw_single_parts(sheet)
    draw_title_buttons(sheet)
    draw_widgets(sheet)


if __name__ == "__main__":
    main()
