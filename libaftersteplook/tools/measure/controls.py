# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Has AfterStep show its window frames and menus in every state.

Usage: controls.py <frames|menus> <directory for the pictures>

Runs in the container, with its Python 2.3.
"""

import os
import sys
import time

import pygtk

pygtk.require("2.0")
import gtk

from mouse import Mouse

SCENE, OUT = sys.argv[1:]
# where the mouse is out of the way, on the desktop
AWAY = (860, 620)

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


def both(name, x, y):
    """A picture of the mouse over (x, y), and one with its button held."""
    move(x, y)
    picture("hover-" + name)
    down()
    picture("press-" + name)
    # let go elsewhere, so that nothing happens
    move(*AWAY)
    up()
    spin(0.1)


def window(title, x, y, width=300, height=150):
    made = gtk.Window()
    made.set_title(title)
    made.set_default_size(width, height)
    made.set_position(gtk.WIN_POS_NONE)
    made.move(x, y)
    made.show_all()
    windows.append(made)
    spin(0.5)
    return made


def frames():
    # AfterStep places the windows itself: at the left, above and below
    window("Window 1", 0, 0)
    window("Window 2", 0, 0)
    move(150, 620)
    click()
    picture("frames-below", 1)
    move(150, 130)
    click()
    picture("frames", 1)
    # not the one with the menu, which would stay open over the others
    for name, x in (("windows", 12), ("zoom", 250), ("minimize", 267),
                    ("close", 286)):
        both("window-" + name, x, 44)
        move(150, 130)
    fixed = window("Fixed", 0, 0)
    fixed.set_size_request(300, 150)
    fixed.set_resizable(False)
    move(860, 400)
    picture("frames-fixed", 1)


def menus():
    move(300, 100)
    click(1)
    picture("menu", 1)
    for i in range(8):
        move(330, 112 + 24 * i)
        picture("menu-%d" % i, 0.4)
    move(420, 160)
    click()
    move(420, 160)
    picture("menu-open", 1)


{"frames": frames, "menus": menus}[SCENE]()
