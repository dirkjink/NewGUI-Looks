# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Has Waimea show its window frames in every state.

Usage: controls.py <frames|states|menus|drags> <directory for the pictures>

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


# the middle of each button of a window at (0, 0) in its frame, from the left or
# the right end
BUTTONS = (("shade", 9), ("maximize", 277), ("close", 292))


def at(made, x, y):
    """Puts a window's frame at (x, y)."""
    made.move(x, y)
    spin(0.4)


def frames():
    move(200, 120)
    first = window("Window 1")
    at(first, 40, 40)
    move(200, 420)
    second = window("Window 2")
    at(second, 40, 340)
    # a window becomes active when the mouse gets into it
    move(200, 500)
    picture("frames", 1)
    for name, x in BUTTONS:
        both("window-" + name, 40 + x, 350)
        move(200, 420)
    second.set_title("W")
    picture("frames-short", 0.5)
    second.set_title("A window whose title does not fit into its bar at all, "
                     "however long it may be")
    picture("frames-long", 0.5)
    move(200, 120)
    picture("frames-other", 0.5)


def states():
    move(200, 120)
    owner = window("Window 1")
    at(owner, 40, 40)
    dialog = window("Dialog", 200, 100, owner)
    at(dialog, 400, 40)
    move(500, 100)
    picture("dialog", 0.5)
    windows.remove(dialog)
    dialog.destroy()
    move(200, 120)
    # the box maximizes
    move(317, 50)
    down()
    up()
    picture("maximized", 1)
    owner.set_size_request(300, 150)
    owner.set_resizable(False)
    picture("fixed-maximized", 0.5)
    windows.remove(owner)
    owner.destroy()
    fixed = gtk.Window()
    fixed.set_title("Window 1")
    fixed.set_size_request(300, 150)
    fixed.set_resizable(False)
    fixed.show_all()
    windows.append(fixed)
    spin(0.7)
    at(fixed, 40, 40)
    move(200, 120)
    picture("fixed", 0.5)
    # the line rolls a window up
    move(49, 50)
    down()
    up()
    picture("shaded", 0.7)


def menus():
    move(600, 100)
    down(3)
    up(3)
    picture("menu", 0.7)
    for name, y in (("first", 125), ("sub", 140), ("last", 245)):
        move(640, y)
        picture("menu-" + name, 0.5)
    down()
    picture("menu-pressed", 0.3)
    move(*AWAY)
    up()
    down()
    up()
    # the menu of a window
    move(200, 120)
    made = window("Window 1")
    at(made, 40, 40)
    move(150, 50)
    down(3)
    up(3)
    picture("menu-window", 0.7)
    for step in range(1, 12):
        move(170, 50 + 15 * step)
        picture("menu-window-%d" % step, 0.2)


def drag(x, y):
    """Drags the mouse from (x, y) by (20, 24), a step at a time."""
    move(x, y)
    down()
    for step in range(1, 5):
        move(x + 5 * step, y + 6 * step)
    up()
    spin(0.3)


def drags():
    """Which parts of the frame move the window, and which resize it."""
    out = open(OUT + "/drags.txt", "w")
    for name, x, y in (("title", 200, 50), ("top line", 200, 40),
                       ("left line", 40, 100), ("right line", 341, 100),
                       ("left grip", 50, 211), ("right grip", 330, 211),
                       ("handle", 200, 211), ("left end of the handle", 68, 211),
                       ("right end of the handle", 313, 211)):
        move(200, 120)
        made = window("Window 1")
        at(made, 40, 40)
        before = made.window.get_root_origin() + made.get_size()
        drag(x, y)
        after = made.window.get_root_origin() + made.get_size()
        out.write("%s: %s -> %s\n" % (name, before, after))
        windows.remove(made)
        made.destroy()
        spin(0.2)
    out.close()


{"frames": frames, "states": states, "menus": menus, "drags": drags}[SCENE]()
