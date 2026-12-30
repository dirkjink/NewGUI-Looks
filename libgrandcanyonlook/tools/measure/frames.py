# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Has Metacity show its window frames in every state.

Usage: frames.py <frames|widths|states|drags> <directory for the pictures>

Runs in the container, with its Python 2.3.
"""

import sys
import time

import pygtk

pygtk.require("2.0")
import gtk

from mouse import Mouse

SCENE, OUT = sys.argv[1:]
# where the mouse is out of the way, on the desktop
AWAY = (1100, 850)

mouse = Mouse(7)
root = gtk.gdk.get_default_root_window()
root.set_background(root.get_colormap().alloc_color("#808080"))
root.clear()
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


def window(title, x, y, width=300, height=150, owner=None, fixed=False):
    """A window whose frame is at (x, y)."""
    if owner:
        made = gtk.Dialog(title, owner)
        made.set_has_separator(False)
    else:
        made = gtk.Window()
        made.set_title(title)
    made.set_default_size(width, height)
    if fixed:
        made.set_size_request(width, height)
        made.set_resizable(False)
    made.show_all()
    windows.append(made)
    spin(0.7)
    made.move(x, y)
    spin(0.3)
    return made


def close(made):
    windows.remove(made)
    made.destroy()
    spin(0.2)


def places(name, made):
    inside = made.window.get_origin()
    frame = made.window.get_frame_extents()
    print >> notes, "%s: frame %d %d %d %d, content %d %d %d %d" % (
        (name, frame.x, frame.y, frame.width, frame.height) + inside +
        made.window.get_size())
    return frame


def frames():
    other = window("Window 1", 40, 40)
    active = window("Window 2", 40, 340)
    active.present()
    move(*AWAY)
    picture("frames", 0.5)
    places("without the focus", other)
    frame = places("with the focus", active)
    # the buttons: the menu's from the left edge, the others from the right one
    y = frame.y + 10
    for name, x in (("menu", frame.x + 10),
                    ("minimize", frame.x + frame.width - 46),
                    ("maximize", frame.x + frame.width - 28),
                    ("close", frame.x + frame.width - 10)):
        move(x, y)
        picture("hover-" + name)
        if name == "menu":
            continue
        mouse.press()
        picture("press-" + name)
        # let go elsewhere, so that nothing happens
        move(*AWAY)
        mouse.release()
        spin(0.1)
    # the same over a window without the focus
    move(frame.x + frame.width - 10, 50)
    picture("hover-other-close")
    move(*AWAY)
    active.set_title("W")
    picture("frames-short", 0.4)
    active.set_title("A window whose title does not fit into its bar at all, "
                     "however long it may be")
    picture("frames-long", 0.4)


def widths():
    """How the pattern of the title bar follows the width of the window."""
    y = 20
    for width, title in ((120, "W"), (200, "W"), (300, "W"), (300, ""),
                         (300, "Window title"), (500, "W"),
                         (500, "Window title"), (900, "W")):
        made = window(title, 40, y, width, 60)
        made.present()
        places("%d '%s'" % (width, title), made)
        y += 100
    move(*AWAY)
    picture("widths", 0.5)


def states():
    owner = window("Window 1", 40, 40)
    dialog = window("Dialog", 400, 40, 200, 100, owner)
    move(*AWAY)
    picture("dialog", 0.4)
    places("dialog", dialog)
    close(dialog)
    fixed = window("Window 2", 40, 340, fixed=True)
    picture("fixed", 0.4)
    places("fixed", fixed)
    close(fixed)
    owner.present()
    owner.maximize()
    picture("maximized", 0.8)
    places("maximized", owner)
    owner.unmaximize()
    spin(0.6)
    # the menu of the window
    frame = places("window", owner)
    move(frame.x + 10, frame.y + 10)
    mouse.press()
    picture("menu", 0.7)


def drags():
    """Which parts of the frame move the window, and which resize it."""
    for name, x, y in (("title", 150, 12), ("upper edge", 150, 0),
                       ("upper edge, row 2", 150, 2),
                       ("upper edge, row 4", 150, 4),
                       ("left edge", 0, 80), ("right edge", -1, 80),
                       ("lower edge", 150, -1), ("lower left", 10, -1),
                       ("lower right", -10, -1), ("lower right, 25", -25, -1),
                       ("left edge, 25 from below", 0, -25),
                       ("left edge, 15 from below", 0, -15),
                       ("upper left", 1, 1), ("upper right", -2, 1)):
        made = window("Window 1", 40, 40)
        frame = made.window.get_frame_extents()
        before = made.window.get_root_origin() + made.get_size()
        if x < 0:
            x += frame.width
        if y < 0:
            y += frame.height
        move(frame.x + x, frame.y + y)
        mouse.press()
        spin(0.08)
        for step in range(1, 5):
            move(frame.x + x + 5 * step, frame.y + y + 6 * step)
        mouse.release()
        spin(0.3)
        after = made.window.get_root_origin() + made.get_size()
        print >> notes, "%s: %s -> %s" % (name, before, after)
        close(made)
    # that the pictures of the pressed buttons show them pressed
    made = window("Window 1", 40, 40)
    frame = made.window.get_frame_extents()
    before = made.window.get_root_origin() + made.get_size()
    move(frame.x + frame.width - 28, frame.y + 10)
    mouse.press()
    spin(0.08)
    mouse.release()
    spin(0.6)
    after = made.window.get_root_origin() + made.get_size()
    print >> notes, "click on maximize: %s -> %s" % (before, after)
    close(made)


notes = open("%s/%s.txt" % (OUT, SCENE), "w")
{"frames": frames, "states": states, "widths": widths, "drags": drags}[SCENE]()
notes.close()
