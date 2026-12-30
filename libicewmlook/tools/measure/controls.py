# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Has IceWM show its frames, menus, dialogs and lists in every state.

Usage: controls.py <directory for the pictures>

Runs in the container, with its Python 2.3.
"""

import sys
import time

import pygtk

pygtk.require("2.0")
import gtk

from mouse import Mouse

OUT = sys.argv[1]
# where the mouse is out of the way, on the desktop
AWAY = (960, 300)
LONG = " with a title that is far too long for the list of the windows"

mouse = Mouse(7)
root = gtk.gdk.get_default_root_window()
# a window closes when nothing refers to it
windows = []


def spin(seconds):
    end = time.time() + seconds
    while time.time() < end:
        while gtk.events_pending():
            gtk.main_iteration()
        time.sleep(0.01)


def picture(name, wait=0.25):
    spin(wait)
    width, height = root.get_size()
    pixels = gtk.gdk.Pixbuf(gtk.gdk.COLORSPACE_RGB, False, 8, width, height)
    pixels.get_from_drawable(root, root.get_colormap(), 0, 0, 0, 0, width,
                             height)
    pixels.save("%s/%s.png" % (OUT, name), "png")


def move(x, y):
    mouse.move(x, y)
    spin(0.12)


def down(button=1):
    mouse.fake(4, button, 0, 0)
    spin(0.08)


def up(button=1):
    mouse.fake(5, button, 0, 0)
    spin(0.08)


def click(button=1):
    down(button)
    up(button)


def window(title, x, y, width=300, height=150):
    made = gtk.Window()
    made.set_title(title)
    made.set_default_size(width, height)
    made.set_position(gtk.WIN_POS_NONE)
    made.move(x, y)
    made.show_all()
    windows.append(made)
    spin(0.25)


def frames():
    window("Window 1", 40, 40)
    window("Window 2", 420, 40)
    move(*AWAY)
    picture("plain")
    for name, x in (("close", 714), ("zoom", 694), ("minimize", 674)):
        move(x, 54)
        picture("hover-window-" + name)
        down()
        picture("press-window-" + name)
        # let go elsewhere, so that nothing happens
        move(*AWAY)
        up()
        spin(0.1)


def menus():
    move(434, 54)
    picture("hover-window-menu")
    click()
    spin(0.2)
    move(470, 96)
    picture("menu-item")
    move(470, 289)
    picture("menu-layer", 0.6)
    move(700, 300)
    picture("menu-layer2", 0.4)
    move(*AWAY)
    click()
    spin(0.2)
    move(960, 560)
    click(3)
    picture("rootmenu")
    # its last item asks before it ends the session
    move(850, 671)
    spin(0.6)
    click()


def dialog():
    picture("dialog", 0.6)
    move(446, 391)
    picture("hover-button")
    down()
    picture("press-button")
    move(*AWAY)
    up()
    move(554, 391)
    click()
    spin(0.3)


def task_bar():
    move(400, 661)
    click()
    picture("input")
    move(37, 687)
    picture("tooltip", 1.6)


def window_list():
    for i in range(18):
        window("Window %d%s" % (i + 3, ("", LONG)[i == 0]), 20 + 8 * i,
               220 + 4 * i, 200, 60)
    move(*AWAY)
    click(2)
    spin(0.6)
    move(700, 420)
    click()
    picture("list-row")
    move(985, 400)
    picture("hover-bar")
    move(987, 460)
    down()
    picture("press-bar-button", 0.15)
    move(300, 150)
    up()
    move(987, 300)
    down()
    picture("press-bar", 0.15)
    up()


root.set_background(root.get_colormap().alloc_color("#505078"))
root.clear()
frames()
menus()
dialog()
task_bar()
window_list()
