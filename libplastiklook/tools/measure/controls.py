# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Has KDE 3 draw its controls, menus and windows in every state.

Usage: controls.py <directory for the pictures>

Runs in the container of the Dockerfile, with the Python 2.5 there. Takes
pictures of the whole screen; names.txt says where each control lies in the
window's content, whose corner is at (44, 118).
"""

import os
import sys

from kdecore import KAboutData, KApplication, KCmdLineArgs, KGlobalSettings
from qt import (QCheckBox, QColorGroup, QComboBox, QCursor, QDialog, QEvent,
                QFont, QFrame, QGroupBox, QLineEdit, QListView, QListViewItem,
                QMainWindow, QMouseEvent, QPalette, QPixmap, QPoint,
                QPopupMenu, QProgressBar, QPushButton, QRadioButton,
                QScrollBar, QSlider, QSpinBox, QSplitter, Qt, QTabWidget,
                QTime, QToolBar, QToolButton, QWidget)

OUT = sys.argv[1]
STATES = ("rest", "hover", "pressed", "on", "disabled", "disabledon")
COLORS = ("Foreground", "Button", "Light", "Midlight", "Dark", "Mid", "Text",
          "BrightText", "ButtonText", "Base", "Background", "Shadow",
          "Highlight", "HighlightedText", "Link", "LinkVisited")
FAR_AWAY = (1100, 700)

# KDE keeps a pointer to it, so it has to stay
about = KAboutData("controls", "Controls", "1")
KCmdLineArgs.init(["controls"], about)
app = KApplication()
font = QFont("DejaVu Sans")
font.setPixelSize(12)
font.setStyleStrategy(QFont.NoAntialias)
app.setFont(font, True)
names = open(os.path.join(OUT, "names.txt"), "w")


def say(*words):
    names.write(" ".join([str(word) for word in words]) + "\n")


def wait(milliseconds):
    clock = QTime()
    clock.start()
    while clock.elapsed() < milliseconds:
        app.processEvents(10)


def take(name):
    app.processEvents()
    screen = QPixmap.grabWindow(app.desktop().winId())
    screen.save(os.path.join(OUT, name + ".png"), "PNG")


def place(widget, x, y, width=None, height=None):
    wanted = widget.sizeHint()
    widget.setGeometry(x, y, width or wanted.width(),
                       height or wanted.height())
    say(widget.name(), widget.className(), "wants", wanted.width(),
        wanted.height(), "at", x, y, widget.width(), widget.height())
    return widget


def say_colors():
    say("style", app.style().name())
    for group, name in ((QPalette.Active, "active"),
                        (QPalette.Disabled, "disabled"),
                        (QPalette.Inactive, "inactive")):
        for role in COLORS:
            color = app.palette().color(group, getattr(QColorGroup, role))
            say(name, role, color.name())
    for name in ("activeTitleColor", "activeTextColor", "inactiveTitleColor",
                 "inactiveTextColor"):
        say(name, getattr(KGlobalSettings, name)().name())


def make_bars(window):
    menus = []
    for title in ("File", "Edit"):
        menu = QPopupMenu(window)
        menu.setCheckable(True)
        menu.insertItem("Open")
        menu.setItemChecked(menu.insertItem("Checked"), True)
        menu.insertSeparator()
        more = QPopupMenu(menu)
        more.insertItem("One")
        menu.insertItem("More", more)
        menu.setItemEnabled(menu.insertItem("Disabled"), False)
        window.menuBar().insertItem(title, menu)
        menus.append(menu)
    bar = QToolBar(window)
    tools = []
    for title in "AB":
        tool = QToolButton(bar)
        tool.setText(title)
        tool.setAutoRaise(True)
        tools.append(tool)
    window.statusBar().message("Status")
    return menus, tools


def make_button(parent, name):
    button = QPushButton("OK", parent, name)
    button.setFocusPolicy(QWidget.TabFocus)
    return button


def make_check_box(parent, name):
    return QCheckBox("Check", parent, name)


def make_radio_button(parent, name):
    return QRadioButton("Radio", parent, name)


def make_buttons(box):
    made = {}
    for y, make, name in ((10, make_button, "button"),
                          (45, make_check_box, "check"),
                          (70, make_radio_button, "radio")):
        for column, state in enumerate(STATES):
            widget = make(box, name + "-" + state)
            made[name + "-" + state] = widget
            place(widget, 10 + 100 * column, y, 80)
            if state in ("on", "disabledon"):
                if name == "button":
                    widget.setToggleButton(True)
                    widget.setOn(True)
                else:
                    widget.setChecked(True)
            widget.setDown(state == "pressed")
            widget.setEnabled(not state.startswith("disabled"))
    default = make_button(box, "default")
    default.setAutoDefault(True)
    default.setDefault(True)
    made["default"] = place(default, 610, 10, 80)
    mixed = QCheckBox("Mix", box, "mixed")
    mixed.setTristate()
    mixed.setNoChange()
    place(mixed, 610, 45, 80)
    return made


def make_fields(box):
    # The first of each kind is at rest, the second gets the focus or is
    # different, and the third is disabled
    made = {}
    for column in range(3):
        enabled = column < 2
        x = 10 + 100 * column
        edit = place(QLineEdit("Text", box, "edit"), x, 100, 80)
        edit.setEnabled(enabled)
        combo = QComboBox(False, box, "combo")
        combo.insertItem("Name")
        place(combo, 300 + x, 100, 80).setEnabled(enabled)
        spin = place(QSpinBox(box, "spin"), 600 + x, 100, 80)
        spin.setValue(5)
        spin.setEnabled(enabled)
        progress = QProgressBar(100, box, "progress")
        progress.setProgress((40, 100, 0)[column])
        place(progress, x, 135, 90)
        slider = QSlider(0, 100, 10, 40, Qt.Horizontal, box, "slider")
        if column == 1:
            slider.setTickmarks(QSlider.Below)
            slider.setTickInterval(20)
        place(slider, 10 + 130 * column, 170, 120).setEnabled(enabled)
        place(QSlider(0, 100, 10, 40, Qt.Vertical, box, "upright-slider"),
              620 + 40 * column, 140, None, 100)
        bar = QScrollBar(0, 100, 5, 40, 40, Qt.Vertical, box, "bar")
        place(bar, 750 + 25 * column, 140, None, 150)
        if not enabled:
            bar.setRange(0, 0)
        level = QScrollBar(0, 100, 5, 40, 40, Qt.Horizontal, box, "level-bar")
        place(level, 10 + 170 * column, 205, 150).setEnabled(enabled)
        for name, widget in (("edit", edit), ("combo", combo), ("spin", spin),
                             ("slider", slider), ("bar", bar)):
            made.setdefault(name, []).append(widget)
    return made


def make_views(box):
    made = {}
    for column, position in enumerate((QTabWidget.Top, QTabWidget.Bottom)):
        tabs = QTabWidget(box, "tabs")
        tabs.setTabPosition(position)
        for name in ("One", "Two", "Three"):
            tabs.addTab(QWidget(tabs), name)
        tabs.setCurrentPage(1)
        tabs.setGeometry(10 + 220 * column, 240, 200, 90)
        made.setdefault("tabs", tabs)
    view = QListView(box, "list")
    view.addColumn("Name")
    view.addColumn("Size")
    view.setRootIsDecorated(True)
    view.setShowSortIndicator(True)
    view.setGeometry(10, 340, 200, 110)
    first = QListViewItem(view, "Alpha", "1")
    second = QListViewItem(view, "Beta", "3")
    # The view owns its rows, but Python would delete them
    made["rows"] = (first, second, QListViewItem(first, "Child", "2"),
                    QListViewItem(second, "Child", "4"))
    first.setOpen(True)
    view.setSelected(first, True)
    made["list"] = view
    group = QGroupBox("Group", box)
    group.setGeometry(230, 340, 120, 80)
    splitter = QSplitter(box)
    made["panes"] = (QFrame(splitter), QFrame(splitter))
    splitter.setGeometry(370, 340, 120, 80)
    made["others"] = (group, splitter)
    return made


def hover(name, widget, x, y):
    QCursor.setPos(widget.mapToGlobal(QPoint(x, y)))
    wait(350)
    take("hover-" + name)


def press(name, widget, x, y):
    app.sendEvent(widget, QMouseEvent(QEvent.MouseButtonPress, QPoint(x, y),
                                      Qt.LeftButton, 0))
    wait(120)
    take("press-" + name)
    app.sendEvent(widget, QMouseEvent(QEvent.MouseButtonRelease, QPoint(x, y),
                                      Qt.LeftButton, Qt.LeftButton))


def main():
    say_colors()
    window = QMainWindow(None, "main")
    window.setCaption("Controls")
    box = QWidget(window)
    window.setCentralWidget(box)
    menus, tools = make_bars(window)
    buttons = make_buttons(box)
    fields = make_fields(box)
    views = make_views(box)
    app.setMainWidget(window)
    window.setGeometry(40, 40, 860, 560)
    window.show()
    behind = QMainWindow(None, "behind")
    behind.setCaption("Behind")
    behind.setGeometry(930, 40, 230, 100)
    behind.show()
    dialog = QDialog(None, "dialog")
    dialog.setCaption("Dialog")
    dialog.setGeometry(930, 200, 230, 100)
    dialog.show()
    wait(1200)
    window.setActiveWindow()
    window.raiseW()
    QCursor.setPos(*FAR_AWAY)
    box.setFocusPolicy(QWidget.StrongFocus)
    box.setFocus()
    wait(700)
    take("plain")

    for name, widget, x, y in (
            ("button", buttons["button-hover"], 40, 10),
            ("check", buttons["check-hover"], 6, 8),
            ("radio", buttons["radio-hover"], 6, 8),
            ("combo", fields["combo"][0], 40, 10),
            ("slider", fields["slider"][0], 50, 10),
            ("bar", fields["bar"][0], 8, 85),
            ("tab", views["tabs"], 20, 10),
            ("tool", tools[0], 8, 8),
            ("title", views["list"], 30, 10)):
        hover(name, widget, x, y)
    QCursor.setPos(*FAR_AWAY)

    for name, widget, x, y in (
            ("bar", fields["bar"][0], 8, 85),
            ("bar-button", fields["bar"][0], 8, 5),
            ("spin", fields["spin"][0], 72, 6),
            ("title", views["list"].header(), 30, 10)):
        press(name, widget, x, y)

    for name, widget in (
            ("button", buttons["button-rest"]),
            ("check", buttons["check-rest"]),
            ("radio", buttons["radio-rest"]),
            ("edit", fields["edit"][1]),
            ("combo", fields["combo"][1]),
            ("slider", fields["slider"][1]),
            ("tab", views["tabs"].child(None, "QTabBar"))):
        widget.setFocusPolicy(QWidget.StrongFocus)
        widget.setFocus()
        wait(150)
        take("focus-" + name)
    box.setFocus()

    menus[0].popup(QPoint(300, 640))
    menus[0].setActiveItem(1)
    wait(300)
    take("menu")
    menus[0].hide()
    app.sendEvent(window.menuBar(),
                  QMouseEvent(QEvent.MouseButtonPress, QPoint(15, 8),
                              Qt.LeftButton, 0))
    wait(200)
    take("menu-open")
    names.close()
    # Qt 3 and Python do not agree on who deletes the widgets
    os._exit(0)


main()
