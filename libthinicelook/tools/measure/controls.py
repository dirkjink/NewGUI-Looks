# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Has GTK 2.6 draw its controls, menus and windows in every state.

Usage: controls.py <directory for the pictures>

Runs in the container, with its Python 2.3.
"""

import os
import sys
import time

import pygtk

pygtk.require("2.0")
import gobject
import gtk

from mouse import Mouse

OUT = sys.argv[1]
# a column of the window for each
STATES = ("rest", "hover", "pressed", "on", "disabled", "disabledon", "default")
# where the mouse is out of the way
AWAY = (1100, 700)

mouse = Mouse(7)
names = open(os.path.join(OUT, "names.txt"), "w")
placed = []
made = {}


def say(*words):
    names.write(" ".join([str(word) for word in words]) + "\n")


def wait(seconds):
    end = time.time() + seconds
    while time.time() < end:
        while gtk.events_pending():
            gtk.main_iteration()
        time.sleep(0.01)


def take(name):
    root = gtk.gdk.get_default_root_window()
    width, height = root.get_size()
    picture = gtk.gdk.Pixbuf(gtk.gdk.COLORSPACE_RGB, False, 8, width, height)
    picture.get_from_drawable(root, root.get_colormap(), 0, 0, 0, 0, width,
                              height)
    picture.save(os.path.join(OUT, name + ".png"), "png")


def place(name, widget, x, y, width=-1, height=-1):
    widget.set_size_request(width, height)
    box.put(widget, x, y)
    placed.append((name, widget))
    return widget


def menu():
    result = gtk.Menu()
    checked = gtk.CheckMenuItem("Checked")
    checked.set_active(True)
    radio = gtk.RadioMenuItem(None, "Radio")
    radio.set_active(True)
    more = gtk.MenuItem("More")
    below = gtk.Menu()
    below.append(gtk.MenuItem("One"))
    more.set_submenu(below)
    disabled = gtk.MenuItem("Disabled")
    disabled.set_sensitive(False)
    for item in (gtk.MenuItem("Open"), checked, radio, gtk.SeparatorMenuItem(),
                 more, disabled):
        result.append(item)
    result.show_all()
    below.show_all()
    return result


def button(kind, state):
    on = state in ("on", "disabledon")
    if kind == "check":
        result = gtk.CheckButton("Check")
    elif kind == "radio":
        result = gtk.RadioButton(None, "Radio")
        # one of the two is always on
        other = gtk.RadioButton(result, "Other")
        made["other-" + state] = other
        other.set_active(not on)
    elif on:
        result = gtk.ToggleButton("OK")
    else:
        result = gtk.Button("OK")
    if on:
        result.set_active(True)
    if state.startswith("disabled"):
        result.set_sensitive(False)
    if state == "default":
        if kind == "button":
            result.set_flags(gtk.CAN_DEFAULT)
        else:
            result.set_inconsistent(True)
    return result


def slider(kind):
    result = kind(gtk.Adjustment(40, 0, 100, 1, 10, 0))
    result.set_draw_value(False)
    return result


def add_buttons():
    for y, kind in ((10, "button"), (45, "check"), (70, "radio")):
        for column in range(len(STATES)):
            name = kind + "-" + STATES[column]
            made[name] = button(kind, STATES[column])
            place(name, made[name], 10 + 100 * column, y, 80)


def add_ranges():
    # the third of each is disabled or has nothing to scroll
    for i in range(3):
        usable = i < 2
        x = 10 + 100 * i
        edit = gtk.Entry()
        edit.set_text("Text")
        choices = gtk.Menu()
        for text in ("Name", "Size"):
            choices.append(gtk.MenuItem(text))
        choices.show_all()
        option = gtk.OptionMenu()
        option.set_menu(choices)
        option.set_history(0)
        spin = gtk.SpinButton(gtk.Adjustment(5, 0, 9, 1, 1, 0))
        level = slider(gtk.HScale)
        across = gtk.HScrollbar(gtk.Adjustment(40, 0, 140, 5, 40, 40))
        page = 40
        if not usable:
            page = 140
        bar = gtk.VScrollbar(gtk.Adjustment(40, 0, 140, 5, 40, page))
        progress = gtk.ProgressBar()
        progress.set_fraction((0.4, 1, 0)[i])
        place("edit", edit, x, 100, 80)
        place("option", option, 300 + x, 100, 80)
        place("spin", spin, 600 + x, 100, 60)
        place("progress", progress, x, 135, 90, 20)
        place("slider", level, 10 + 130 * i, 170, 120)
        if usable:
            place("upright", slider(gtk.VScale), 620 + 40 * i, 140, -1, 100)
        place("bar", bar, 750 + 25 * i, 140, -1, 150)
        place("across", across, 10 + 170 * i, 205, 150)
        for widget in (edit, option, spin, level, across):
            widget.set_sensitive(usable)
        for name, widget in (("edit", edit), ("option", option), ("spin", spin),
                             ("slider", level), ("bar", bar)):
            made[name + str(i)] = widget


def add_boxes():
    choice = gtk.combo_box_new_text()
    for text in ("Name", "Size"):
        choice.append_text(text)
    choice.set_active(0)
    made["combobox"] = place("combobox", choice, 410, 135, 80)
    combo = gtk.Combo()
    combo.set_popdown_strings(["Name", "Size"])
    place("combo", combo, 510, 135, 100)
    sides = (gtk.POS_TOP, gtk.POS_BOTTOM, gtk.POS_LEFT)
    for i in range(3):
        tabs = gtk.Notebook()
        tabs.set_tab_pos(sides[i])
        for text in ("One", "Two", "Three"):
            tabs.append_page(gtk.Label(""), gtk.Label(text))
        tabs.show_all()
        tabs.set_current_page(1)
        made["tabs" + str(i)] = place("tabs", tabs, 10 + 170 * i, 240, 160, 90)
    group = gtk.Frame("Group")
    group.add(gtk.Label(""))
    place("group", group, 230, 340, 120, 80)
    split = gtk.HPaned()
    for pack in (split.pack1, split.pack2):
        pane = gtk.Frame()
        pane.set_shadow_type(gtk.SHADOW_IN)
        pack(pane, True, True)
    place("split", split, 370, 340, 120, 80)
    split.set_position(56)
    place("rule", gtk.HSeparator(), 510, 340, 100)
    place("text", gtk.Label("Label"), 510, 350)
    place("textoff", gtk.Label("Label"), 570, 350).set_sensitive(False)


def add_list():
    model = gtk.TreeStore(gobject.TYPE_STRING, gobject.TYPE_STRING)
    first = model.append(None, ("Alpha", "1"))
    model.append(first, ("Child", "2"))
    second = model.append(None, ("Beta", "3"))
    model.append(second, ("Child", "4"))
    tree = gtk.TreeView(model)
    for i, title in ((0, "Name"), (1, "Size")):
        column = gtk.TreeViewColumn(title, gtk.CellRendererText(), text=i)
        column.set_clickable(True)
        column.set_min_width(80)
        column.set_resizable(True)
        column.set_sort_indicator(i == 0)
        tree.append_column(column)
    tree.expand_row((0,), False)
    tree.get_selection().select_path((0,))
    view = gtk.ScrolledWindow()
    view.set_policy(gtk.POLICY_AUTOMATIC, gtk.POLICY_AUTOMATIC)
    view.set_shadow_type(gtk.SHADOW_IN)
    view.add(tree)
    place("list", view, 10, 340, 200, 110)
    made["list"] = tree


window = gtk.Window()
window.set_title("Controls")
window.set_default_size(860, 560)
rows = gtk.VBox()
window.add(rows)
menu_bar = gtk.MenuBar()
rows.pack_start(menu_bar, False)
titles = []
for title in ("File", "Edit"):
    item = gtk.MenuItem(title)
    item.set_submenu(menu())
    menu_bar.append(item)
    titles.append(item)
tool_bar = gtk.Toolbar()
rows.pack_start(tool_bar, False)
tools = [tool_bar.append_item(text, "", "", None, lambda *unused: None)
         for text in ("A", "B")]
box = gtk.Fixed()
rows.pack_start(box)
status = gtk.Statusbar()
status.push(status.get_context_id("status"), "Status")
rows.pack_start(status, False)
add_buttons()
add_ranges()
add_boxes()
add_list()
window.show_all()
window.move(40, 40)

behind = gtk.Window()
behind.set_title("Behind")
behind.set_default_size(230, 100)
behind.show()
behind.move(930, 40)
dialog = gtk.Dialog("Dialog", window)
dialog.set_default_size(230, 100)
dialog.show()
dialog.move(930, 240)
tip = gtk.Window(gtk.WINDOW_POPUP)
tip.set_name("gtk-tooltips")
tip.set_border_width(4)
tip.add(gtk.Label("Tool tip"))
tip.show_all()
tip.move(930, 420)

root_window = gtk.gdk.get_default_root_window()
root_window.set_background(
    root_window.get_colormap().alloc_color("#808080"))
root_window.clear()
made["button-default"].grab_default()
mouse.move(*AWAY)
wait(1.5)
window.present()
wait(0.5)
window.set_focus(None)
made["button-pressed"].pressed()
for name in ("button-pressed", "check-pressed", "radio-pressed"):
    made[name].set_state(gtk.STATE_ACTIVE)
wait(0.3)

left, top = window.window.get_origin()
frame = window.window.get_frame_extents()
say("window", left, top, window.window.get_size())
say("frame", frame.x, frame.y, frame.width, frame.height)
for name, widget in placed + [("tool", tools[0]), ("menubar", menu_bar),
                              ("status", status), ("menuitem", titles[0])]:
    area = widget.get_allocation()
    say(name, left + area.x, top + area.y, area.width, area.height, "wants",
        widget.size_request())
style = made["button-rest"].get_style()
for role in ("bg", "fg", "base", "text", "light", "dark", "mid"):
    say(role, ["#%02x%02x%02x" % (color.red >> 8, color.green >> 8,
                                  color.blue >> 8)
               for color in getattr(style, role)])
take("plain")


def point(widget, x, y):
    area = widget.get_allocation()
    return left + area.x + x, top + area.y + y


HOVERED = (("button", made["button-hover"], 40, 10),
           ("check", made["check-hover"], 8, 10),
           ("radio", made["radio-hover"], 8, 10),
           ("option", made["option0"], 40, 10),
           ("combobox", made["combobox"], 40, 10),
           ("slider", made["slider0"], 50, 8),
           ("bar", made["bar0"], 8, 65),
           ("bar-button", made["bar0"], 8, 6),
           ("tab", made["tabs0"], 20, 12),
           ("tool", tools[0], 8, 8),
           ("spin", made["spin0"], 53, 6),
           ("title", made["list"], 30, 10),
           ("row", made["list"], 60, 72),
           ("menubar", titles[0], 10, 8))
PRESSED = (("button", made["button-hover"], 40, 10),
           ("option", made["option0"], 40, 10),
           ("check", made["check-hover"], 8, 10),
           ("radio", made["radio-hover"], 8, 10),
           ("slider", made["slider0"], 50, 8),
           ("bar", made["bar0"], 8, 65),
           ("bar-button", made["bar1"], 8, 6),
           ("tool", tools[1], 8, 8),
           ("spin", made["spin0"], 53, 6),
           ("title", made["list"], 30, 10))
FOCUSED = (("button", made["button-rest"]), ("check", made["check-rest"]),
           ("radio", made["radio-rest"]), ("edit", made["edit1"]),
           ("option", made["option1"]), ("slider", made["slider1"]),
           ("tab", made["tabs0"]), ("list", made["list"]),
           ("spin", made["spin1"]))

for name, widget, x, y in HOVERED:
    mouse.move(*point(widget, x, y))
    wait(0.15)
    take("hover-" + name)
for name, widget, x, y in PRESSED:
    mouse.move(*point(widget, x, y))
    wait(0.15)
    mouse.press()
    wait(0.15)
    take("press-" + name)
    # released elsewhere it does nothing
    mouse.move(*AWAY)
    mouse.release()
    wait(0.1)
for name, widget in FOCUSED:
    window.set_focus(None)
    widget.grab_focus()
    wait(0.1)
    take("focus-" + name)
window.set_focus(None)

mouse.move(*point(titles[0], 10, 8))
wait(0.1)
mouse.press()
mouse.release()
wait(0.4)
take("menu")
x, y = point(titles[0], 20, titles[0].get_allocation().height)
for name, down in (("first", 14), ("check", 38), ("more", 100)):
    # an item is chosen when the mouse moves in it
    mouse.move(x + 3, y + down - 1)
    mouse.move(x + 4, y + down)
    wait(0.4)
    take("menu-" + name)
mouse.move(*AWAY)
mouse.press()
mouse.release()
wait(0.2)

# the buttons of the window, from its right edge
for name, inside in (("close", 14), ("zoom", 32), ("minimize", 50)):
    mouse.move(frame.x + frame.width - inside, frame.y + 12)
    wait(0.2)
    take("hover-window-" + name)
    mouse.press()
    wait(0.2)
    take("press-window-" + name)
    mouse.move(*AWAY)
    mouse.release()
    wait(0.2)
names.close()
