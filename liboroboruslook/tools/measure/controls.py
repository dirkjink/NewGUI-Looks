# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Has Oroborus show its window frames in every state.

Usage: controls.py <frames|states|drags> <directory for the pictures>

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


BUTTONS = (("close", 50), ("hide", 64), ("maximize", 78))


def frames():
    # Oroborus puts a new window around the mouse and makes it active
    move(200, 120)
    window("Window 1")
    move(200, 420)
    window("Window 2")
    move(*AWAY)
    picture("frames", 1)
    for name, x in BUTTONS:
        both("window-" + name, x, 323)
    # a window becomes active when the mouse gets there
    move(200, 100)
    picture("frames-other")
    move(200, 420)
    move(*AWAY)
    # titles of other lengths, and one that is too long
    windows[1].set_title("W")
    picture("frames-short", 1)
    windows[1].set_title("A window whose title does not fit into its bar at all")
    picture("frames-long", 1)


def states():
    move(200, 120)
    owner = window("Window 1")
    move(200, 420)
    dialog = window("Dialog", 200, 100, owner)
    move(*AWAY)
    picture("dialog", 1)
    dialog.destroy()
    move(200, 100)
    owner.set_size_request(300, 150)
    owner.set_resizable(False)
    picture("fixed", 1)


def drag(x, y):
    """Drags the window from (x, y) by (20, 24), a step at a time."""
    move(x, y)
    down()
    for step in range(1, 5):
        move(x + 5 * step, y + 6 * step)
    up()
    spin(0.4)


def drags():
    """Which parts of the frame move the window, and which resize it."""
    out = open(OUT + "/drags.txt", "w")
    for name, x, y in (("title", 200, 23), ("top", 200, 15),
                       ("left", 42, 100), ("right", 347, 100),
                       ("bottom", 200, 185), ("left top", 42, 16),
                       ("right top", 347, 16), ("left bottom", 42, 185),
                       ("right bottom", 346, 184),
                       ("bottom, 14 from the right", 334, 185),
                       ("right, 16 from the bottom", 347, 170),
                       ("corner over the content", 343, 181)):
        move(200, 120)
        made = window("Window 1")
        before = made.window.get_root_origin() + made.get_size()
        drag(x, y)
        after = made.window.get_root_origin() + made.get_size()
        out.write("%s: %s -> %s\n" % (name, before, after))
        windows.remove(made)
        made.destroy()
        spin(0.3)
    out.close()


{"frames": frames, "states": states, "drags": drags}[SCENE]()
