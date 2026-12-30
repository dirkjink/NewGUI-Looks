# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Has Fluxbox show its frames, menus and its tool bar in every state.

Usage: controls.py <directory for the pictures>

Runs in the container, with its Python 2.3.
"""

import os
import sys
import time

import pygtk

pygtk.require("2.0")
import gtk

from mouse import Mouse

OUT = sys.argv[1]
# where the mouse is out of the way, on the desktop
AWAY = (960, 300)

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
    move(560, 51)
    click()
    move(*AWAY)
    picture("plain")
    for name, x in (("stick", 431), ("minimize", 673), ("zoom", 692),
                    ("close", 711)):
        move(x, 51)
        picture("hover-window-" + name)
        down()
        picture("press-window-" + name)
        # let go elsewhere, so that nothing happens
        move(*AWAY)
        up()
        spin(0.1)


def menus():
    move(560, 51)
    click(3)
    picture("window-menu", 0.5)
    move(570, 75)
    picture("window-menu-item", 0.5)
    move(570, 156)
    picture("window-menu-send", 0.7)
    move(*AWAY)
    click()
    spin(0.3)
    move(700, 300)
    click(3)
    picture("menu", 0.5)
    # into the menu of settings, to an item with a mark
    move(700, 354)
    click()
    spin(0.6)
    move(600, 354)
    move(600, 463)
    picture("menu-marked", 0.5)
    move(700, 463)
    for i in range(6):
        move(700, 320 + 18 * i)
        picture("menu-item-%d" % i, 0.7)


def bar():
    for name, x in (("previous", 220), ("next", 237)):
        move(x, 689)
        down()
        picture("press-bar-" + name)
        move(*AWAY)
        up()


def moving():
    move(560, 51)
    down()
    move(570, 70)
    picture("moving")
    up()


root.set_background(root.get_colormap().alloc_color("#505078"))
root.clear()
frames()
bar()
menus()
move(*AWAY)
click()
moving()
os.system("fbrun -text command > /dev/null 2>&1 &")
picture("run", 1)
