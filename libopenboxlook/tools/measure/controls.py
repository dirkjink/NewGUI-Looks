# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Has Openbox show its window frames and menus in every state.

Usage: controls.py <frames|states|menus> <directory for the pictures>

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


def window(title, width=300, height=150, owner=None):
    made = gtk.Window()
    made.set_title(title)
    made.set_default_size(width, height)
    if owner:
        made.set_transient_for(owner)
    made.show_all()
    windows.append(made)
    spin(0.7)
    return made


def frames():
    # Openbox puts the second window below the first; it is the active one
    window("Window 1")
    window("Window 2")
    move(*AWAY)
    picture("frames", 1)
    # not the one with the icon, which opens a menu
    for name, x in (("minimize", 267), ("maximize", 280), ("close", 293)):
        both("window-" + name, x, 181)
    # the same of the window without the focus; how it looks at a press depends
    # on whether that makes it active
    for name, x in (("minimize", 267), ("maximize", 280), ("close", 293)):
        both("inactive-" + name, x, 9)
        windows[1].present()
        spin(0.5)
    # titles of other lengths, and one that is too long
    windows[1].set_title("W")
    picture("frames-short", 1)
    windows[1].set_title("A window whose title does not fit into its bar at all")
    picture("frames-long", 1)


def states():
    owner = window("Window 1", 600, 400)
    dialog = window("Dialog", 200, 100, owner)
    move(*AWAY)
    picture("dialog", 1)
    dialog.destroy()
    spin(0.5)
    owner.maximize()
    picture("maximized", 1)
    owner.unmaximize()
    owner.set_size_request(300, 150)
    owner.set_resizable(False)
    picture("fixed", 1)


def over(x, y):
    """The mouse over an item; Openbox looks at the second step only."""
    for step in range(3):
        move(x + step, y)


def menus():
    window("Window 1")
    move(500, 300)
    down(3)
    up(3)
    picture("menu", 0.5)
    over(520, 341)
    picture("menu-item", 0.5)
    over(520, 365)
    picture("menu-submenu", 1)
    # the next click closes it
    move(*AWAY)
    down()
    up()
    spin(0.3)
    # the menu of the window, some of whose items are disabled
    move(150, 9)
    down(3)
    up(3)
    picture("menu-window", 0.5)


{"frames": frames, "states": states, "menus": menus}[SCENE]()
