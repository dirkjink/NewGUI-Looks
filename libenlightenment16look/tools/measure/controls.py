# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Has Enlightenment show its frames, dialogs and menus in every state.

Usage: controls.py <frames|controls|menus|icons> <directory for the pictures>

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


def tell(command):
    """Gives Enlightenment a command, without waiting for an answer."""
    os.system("eesh -e '%s' > /dev/null 2>&1 &" % command)
    spin(0.3)


def windows_do(words, what):
    """Has the windows with one of the words in their titles do something."""
    os.system("eesh -ewait window_list > /tmp/windows.txt 2>&1 &")
    spin(0.8)
    for line in open("/tmp/windows.txt").readlines():
        for word in words:
            if line.find(word) >= 0:
                tell("win_op %s %s" % (line.split()[0][2:], what))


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
    window("Window 1", 40, 120)
    window("Window 2", 420, 120)
    # the focus follows the mouse and stays when it leaves
    move(560, 200)
    move(*AWAY)
    picture("frames", 0.6)
    for name, x in (("minimize", 686), ("zoom", 699), ("close", 712)):
        both("window-" + name, x, 131)
    move(100, 200)
    move(*AWAY)
    picture("frames-other", 0.6)
    move(712, 131)
    picture("window-tip", 3)
    move(*AWAY)
    fixed = window("Fixed", 420, 400)
    fixed.set_size_request(300, 150)
    fixed.set_resizable(False)
    move(560, 480)
    move(*AWAY)
    picture("frames-fixed", 0.6)


def controls():
    tell("configpanel fx")
    move(*AWAY)
    picture("dialog", 1.2)
    for name, x, y in (("check-on", 328, 218), ("check", 328, 246),
                       ("radio-on", 615, 218), ("radio", 615, 232),
                       ("slider", 550, 398), ("button", 499, 502)):
        both(name, x, y)
    windows_do(["Settings"], "close")
    tell("configpanel area")
    # onto the dialog, or it does not notice the mouse on its slider
    move(500, 480)
    picture("dialog-area", 1.2)
    both("slider-upright", 414, 274)


def menus():
    move(700, 300)
    click(2)
    picture("menu", 1)
    for i in range(8):
        move(700, 300 + 14 * i)
        picture("menu-%d" % i, 0.6)
    move(*AWAY)
    click()
    move(700, 300)
    click(3)
    picture("menu-settings", 1)


def icons():
    for i in range(8):
        window("Icon %d" % i, 60 * i, 100, 100, 60)
    for each in windows:
        each.iconify()
        spin(0.6)
    # the box is partly outside the screen
    windows_do(["Iconbox"], "move 500 400")
    move(*AWAY)
    picture("icons", 1)
    both("bar", 540, 472)


windows_do(["DOX"], "close")
{"frames": frames, "controls": controls, "menus": menus, "icons": icons}[SCENE]()
