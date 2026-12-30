# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Has Sawfish show the window frames of its theme microGUI in every state.

Usage: controls.py <frames|dialogs> <directory for the pictures>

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
    # Sawfish places the windows itself: from the upper left corner on, each
    # a title bar further to the lower right. The last one is active
    window("Window 1")
    window("Window 2")
    move(*AWAY)
    picture("frames", 1)
    # not the one with the menu, which would stay open
    for name, x in (("minimize", 286), ("maximize", 303), ("close", 320)):
        both("window-" + name, x, 50)
    # side by side: all of the one without the focus can be seen
    windows[1].move(500, 300)
    picture("frames-apart", 1)
    windows[0].present()
    spin(1)
    # titles of other lengths, and one that is too long
    windows[0].set_title("W")
    picture("frames-short", 1)
    windows[0].set_title("A window whose title does not fit into its bar at all")
    picture("frames-long", 1)
    windows[0].set_title("Window 1")
    windows[0].set_size_request(300, 150)
    windows[0].set_resizable(False)
    picture("frames-fixed", 1)


def dialogs():
    owner = window("Window 1", 600, 400)
    window("Dialog", 200, 100, owner)
    move(*AWAY)
    picture("dialog", 1)


{"frames": frames, "dialogs": dialogs}[SCENE]()
