# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Has Qt 4 draw its controls, menus and windows in every state, with QtCurve.

Usage: controls.py <directory for the pictures>

Runs in the container of the Dockerfile, with the Python 2.7 there. Takes
pictures of the whole screen; names.txt says where each control lies on it.
"""

import os
import subprocess
import sys

from PyQt4.QtCore import QPoint, Qt, QTime
from PyQt4.QtGui import (QApplication, QCheckBox, QComboBox, QCursor, QDialog,
                         QFont, QFrame, QGroupBox, QLabel, QLineEdit,
                         QMainWindow, QPalette, QPixmap, QProgressBar,
                         QPushButton, QRadioButton, QScrollBar, QSlider,
                         QSpinBox, QSplitter, QTabWidget, QToolBar,
                         QToolButton, QToolTip, QTreeWidget, QTreeWidgetItem,
                         QWidget)

OUT = sys.argv[1]
STATES = ("rest", "hover", "pressed", "on", "disabled", "disabledon")
COLORS = ("Window", "WindowText", "Base", "AlternateBase", "Text", "Button",
          "ButtonText", "Light", "Midlight", "Dark", "Mid", "Shadow",
          "Highlight", "HighlightedText", "Link", "LinkVisited",
          "ToolTipBase", "ToolTipText")
FAR_AWAY = (1100, 700)

app = QApplication(["controls"])
app.setStyle("qtcurve")
font = QFont("DejaVu Sans")
font.setPixelSize(12)
font.setStyleStrategy(QFont.NoAntialias)
app.setFont(font)
names = open(os.path.join(OUT, "names.txt"), "w")


def say(*words):
    names.write(" ".join([str(word) for word in words]) + "\n")


def wait(milliseconds):
    clock = QTime()
    clock.start()
    while clock.elapsed() < milliseconds:
        app.processEvents()


def take(name):
    app.processEvents()
    screen = QPixmap.grabWindow(app.desktop().winId())
    screen.save(os.path.join(OUT, name + ".png"), "PNG")


def place(widget, name, x, y, width=None, height=None):
    wanted = widget.sizeHint()
    widget.setObjectName(name)
    widget.setGeometry(x, y, width or wanted.width(),
                       height or wanted.height())
    return widget


def say_places(window):
    for widget in window.findChildren(QWidget):
        if widget.objectName() and widget.isVisible():
            corner = widget.mapToGlobal(QPoint(0, 0))
            wanted = widget.sizeHint()
            say(widget.objectName(), "wants", wanted.width(), wanted.height(),
                "at", corner.x(), corner.y(), widget.width(), widget.height())


def say_colors():
    say("style", app.style().metaObject().className())
    for group, name in ((QPalette.Active, "active"),
                        (QPalette.Disabled, "disabled"),
                        (QPalette.Inactive, "inactive")):
        for role in COLORS:
            color = app.palette().color(group, getattr(QPalette, role))
            say(name, role, color.name())


def make_bars(window):
    menus = []
    for title in ("File", "Edit"):
        menu = window.menuBar().addMenu(title)
        menu.addAction("Open")
        checked = menu.addAction("Checked")
        checked.setCheckable(True)
        checked.setChecked(True)
        menu.addSeparator()
        menu.addMenu("More").addAction("One")
        menu.addAction("Disabled").setEnabled(False)
        menus.append(menu)
    bar = QToolBar(window)
    tools = []
    for title in "AB":
        tool = QToolButton()
        tool.setText(title)
        tool.setAutoRaise(True)
        tool.setObjectName("tool")
        bar.addWidget(tool)
        tools.append(tool)
    window.addToolBar(bar)
    window.statusBar().showMessage("Status")
    return menus, tools


def make_buttons(box):
    made = {}
    for y, kind, name, text in ((10, QPushButton, "button", "OK"),
                                (45, QCheckBox, "check", "Check"),
                                (70, QRadioButton, "radio", "Radio")):
        for column, state in enumerate(STATES):
            widget = kind(text, box)
            made[name + "-" + state] = widget
            widget.setAutoExclusive(False)
            place(widget, name + "-" + state, 10 + 100 * column, y, 80)
            if state in ("on", "disabledon"):
                widget.setCheckable(True)
                widget.setChecked(True)
            widget.setDown(state == "pressed")
            widget.setEnabled(not state.startswith("disabled"))
    default = place(QPushButton("OK", box), "default", 610, 10, 80)
    default.setAutoDefault(True)
    default.setDefault(True)
    made["default"] = default
    mixed = place(QCheckBox("Mix", box), "mixed", 610, 45, 80)
    mixed.setTristate(True)
    mixed.setCheckState(Qt.PartiallyChecked)
    return made


def make_fields(box):
    # The first of each kind is at rest, the second gets the focus or is
    # different, and the third is disabled
    made = {}
    for column in range(3):
        enabled = column < 2
        x = 10 + 100 * column
        number = str(column)
        edit = place(QLineEdit("Text", box), "edit" + number, x, 100, 80)
        edit.setEnabled(enabled)
        combo = QComboBox(box)
        combo.addItem("Name")
        place(combo, "combo" + number, 300 + x, 100, 80).setEnabled(enabled)
        spin = place(QSpinBox(box), "spin" + number, 600 + x, 100, 60)
        spin.setValue(5)
        spin.setEnabled(enabled)
        progress = QProgressBar(box)
        progress.setValue((40, 100, 0)[column])
        progress.setTextVisible(False)
        place(progress, "progress" + number, x, 135, 90)
        slider = QSlider(Qt.Horizontal, box)
        slider.setRange(0, 100)
        slider.setValue(40)
        if column == 1:
            slider.setTickPosition(QSlider.TicksBelow)
            slider.setTickInterval(20)
        place(slider, "slider" + number, 10 + 130 * column, 170, 120)
        slider.setEnabled(enabled)
        upright = QSlider(Qt.Vertical, box)
        upright.setValue(40)
        place(upright, "upright" + number, 620 + 40 * column, 140, None, 100)
        bar = QScrollBar(Qt.Vertical, box)
        bar.setRange(0, 100)
        bar.setPageStep(40)
        bar.setValue(40)
        place(bar, "bar" + number, 750 + 25 * column, 140, None, 150)
        if not enabled:
            bar.setRange(0, 0)
        level = QScrollBar(Qt.Horizontal, box)
        level.setRange(0, 100)
        level.setPageStep(40)
        level.setValue(40)
        place(level, "level" + number, 10 + 170 * column, 205, 150)
        level.setEnabled(enabled)
        for name, widget in (("edit", edit), ("combo", combo), ("spin", spin),
                             ("slider", slider), ("bar", bar)):
            made.setdefault(name, []).append(widget)
    return made


def make_views(box):
    made = {}
    for column, position in enumerate((QTabWidget.North, QTabWidget.South,
                                       QTabWidget.West)):
        tabs = QTabWidget(box)
        tabs.setTabPosition(position)
        for name in ("One", "Two", "Three"):
            tabs.addTab(QWidget(), name)
        tabs.setCurrentIndex(1)
        place(tabs, "tabs%d" % column, 10 + 200 * column, 240, 180, 90)
        made.setdefault("tabs", tabs)
    view = QTreeWidget(box)
    view.setHeaderLabels(["Name", "Size"])
    view.header().setSortIndicatorShown(True)
    view.header().setSortIndicator(0, Qt.AscendingOrder)
    view.header().setClickable(True)
    view.setColumnWidth(0, 110)
    first = QTreeWidgetItem(view, ["Alpha", "1"])
    QTreeWidgetItem(first, ["Child", "2"])
    second = QTreeWidgetItem(view, ["Beta", "3"])
    QTreeWidgetItem(second, ["Child", "4"])
    first.setExpanded(True)
    view.setCurrentItem(first)
    made["list"] = place(view, "list", 10, 340, 200, 110)
    place(QGroupBox("Group", box), "group", 230, 340, 120, 80)
    splitter = QSplitter(box)
    for _ in range(2):
        pane = QFrame(splitter)
        pane.setFrameShape(QFrame.StyledPanel)
    made["splitter"] = place(splitter, "splitter", 370, 340, 120, 80)
    line = QFrame(box)
    line.setFrameShape(QFrame.HLine)
    line.setFrameShadow(QFrame.Sunken)
    place(line, "line", 510, 340, 100, 4)
    place(QLabel("Label", box), "label", 510, 350)
    place(QLabel("Label", box), "label-off", 560, 350).setEnabled(False)
    return made


def move_to(x, y):
    QCursor.setPos(x, y)
    wait(500)


def center_of(widget, x, y):
    point = widget.mapToGlobal(QPoint(x, y))
    return point.x(), point.y()


def press(name, widget, x, y):
    mouse(name, *center_of(widget, x, y))


def mouse(name, x, y):
    # a real press, also for the window manager; moving away first undoes it
    move_to(x, y)
    subprocess.call(["xdotool", "mousedown", "1"])
    wait(300)
    take("press-" + name)
    move_to(*FAR_AWAY)
    subprocess.call(["xdotool", "mouseup", "1"])
    wait(150)


def main():
    say_colors()
    behind = QMainWindow()
    behind.setWindowTitle("Behind")
    behind.setGeometry(945, 60, 230, 100)
    behind.show()
    dialog = QDialog()
    dialog.setWindowTitle("Dialog")
    dialog.setGeometry(945, 220, 230, 100)
    dialog.show()
    wait(300)
    window = QMainWindow()
    window.setWindowTitle("Controls")
    box = QWidget(window)
    window.setCentralWidget(box)
    menus, tools = make_bars(window)
    buttons = make_buttons(box)
    fields = make_fields(box)
    views = make_views(box)
    window.setGeometry(40, 60, 860, 560)
    window.show()
    wait(1200)
    window.activateWindow()
    window.raise_()
    box.setFocusPolicy(Qt.StrongFocus)
    box.setFocus()
    move_to(*FAR_AWAY)
    wait(500)
    for one in (window, behind, dialog):
        frame = one.frameGeometry()
        inside = one.geometry()
        say("window", one.windowTitle(), frame.x(), frame.y(), frame.width(),
            frame.height(), "content", inside.x(), inside.y(), inside.width(),
            inside.height())
    say_places(window)
    take("plain")

    header = views["list"].header()
    tab_bar = views["tabs"].tabBar()
    for name, widget, x, y in (
            ("button", buttons["button-hover"], 40, 10),
            ("check", buttons["check-hover"], 6, 8),
            ("radio", buttons["radio-hover"], 6, 8),
            ("edit", fields["edit"][0], 40, 10),
            ("combo", fields["combo"][0], 40, 10),
            ("spin", fields["spin"][0], 52, 6),
            ("slider", fields["slider"][0], 50, 10),
            ("bar", fields["bar"][0], 8, 60),
            ("bar-button", fields["bar"][0], 8, 5),
            ("tab", tab_bar, 20, 14),
            ("tool", tools[0], 8, 8),
            ("title", header, 30, 10),
            ("row", views["list"].viewport(), 60, 50),
            ("splitter", views["splitter"].handle(1), 2, 40),
            ("menubar", window.menuBar(), 15, 8)):
        move_to(*center_of(widget, x, y))
        take("hover-" + name)
    move_to(*FAR_AWAY)

    for name, widget, x, y in (
            ("button", buttons["button-rest"], 40, 10),
            ("check", buttons["check-rest"], 6, 8),
            ("radio", buttons["radio-rest"], 6, 8),
            ("bar", fields["bar"][0], 8, 60),
            ("bar-button", fields["bar"][0], 8, 5),
            ("spin", fields["spin"][0], 52, 6),
            ("slider", fields["slider"][0], 50, 10),
            ("tool", tools[0], 8, 8),
            ("title", header, 30, 10)):
        press(name, widget, x, y)
    box.setFocus()

    for name, widget in (
            ("button", buttons["button-rest"]),
            ("check", buttons["check-rest"]),
            ("radio", buttons["radio-rest"]),
            ("edit", fields["edit"][1]),
            ("combo", fields["combo"][1]),
            ("spin", fields["spin"][1]),
            ("slider", fields["slider"][1]),
            ("list", views["list"]),
            ("tab", tab_bar)):
        widget.setFocus(Qt.TabFocusReason)
        wait(250)
        take("focus-" + name)
    box.setFocus()

    menus[0].popup(QPoint(300, 660))
    menus[0].setActiveAction(menus[0].actions()[1])
    wait(400)
    take("menu")
    menus[0].setActiveAction(menus[0].actions()[3])
    wait(500)
    take("menu-more")
    menus[0].hide()
    wait(200)
    QToolTip.showText(QPoint(940, 400), "Tool tip")
    wait(400)
    take("tip")
    QToolTip.hideText()

    # the buttons of the window: the place of each in the frame
    frame = window.frameGeometry()
    top = frame.y() + (window.geometry().y() - frame.y()) // 2 + 1
    for step in range(3):
        x = frame.x() + frame.width() - (10, 42, 60)[step]
        move_to(x, top)
        take("hover-window-%d" % step)
    for step in range(3):
        x = frame.x() + frame.width() - (10, 42, 60)[step]
        mouse("window-%d" % step, x, top)
    names.close()
    os._exit(0)


main()
