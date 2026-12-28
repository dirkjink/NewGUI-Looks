#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Measures on the screen what GTK 3 shows only there: the window frame of the
window manager Marco, and the parts of controls under the mouse.

Usage: screen.py <theme>[:dark] <directory for the pictures> <icon theme>

Prints lines as measure.py does, in pixels of the screen. Each picture is taken
after the mouse has moved to the place named.
"""

import ctypes
import pathlib
import subprocess
import sys
import time

import gi

gi.require_version("Gdk", "3.0")
gi.require_version("Gtk", "3.0")
from gi.repository import Gdk, GLib, Gtk  # noqa: E402
from PIL import Image, ImageChops  # noqa: E402

BACKGROUND = "#FF00FF"
SIZE = (420, 260)


class Mouse:
    """The mouse of the X server, moved and pressed as by a user."""

    def __init__(self):
        self.x11 = ctypes.CDLL("libX11.so.6")
        self.test = ctypes.CDLL("libXtst.so.6")
        self.x11.XOpenDisplay.restype = ctypes.c_void_p
        self.display = ctypes.c_void_p(self.x11.XOpenDisplay(None))

    def move(self, x, y, wait=0.25):
        self.test.XTestFakeMotionEvent(self.display, -1, int(x), int(y), 0)
        self.x11.XFlush(self.display)
        settle(wait)

    def press(self, down):
        self.test.XTestFakeButtonEvent(self.display, 1, int(down), 0)
        self.x11.XFlush(self.display)
        settle()


def settle(seconds=0.25):
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        while Gtk.events_pending():
            Gtk.main_iteration_do(False)
        time.sleep(0.01)


def shot(path, box):
    """The part `box` (x, y, width, height) of the screen."""
    subprocess.run(["import", "-window", "root", "-crop",
                    "{2}x{3}+{0}+{1}".format(*map(int, box)), "+repage", path],
                   check=True)
    return Image.open(path).convert("RGB")


def runs(image, points):
    result, last = [], None
    for at, point in enumerate(points):
        if not (0 <= point[0] < image.width and 0 <= point[1] < image.height):
            continue
        color = image.getpixel(point)
        if color != last:
            result.append(f"{at}:#{color[0]:02X}{color[1]:02X}{color[2]:02X}")
            last = color
    return " ".join(result)


def lines(name, image, x, y):
    print(f"{name} {image.width}x{image.height} through {x},{y}")
    print("   H", runs(image, [(at, y) for at in range(image.width)]))
    print("   V", runs(image, [(x, at) for at in range(image.height)]))


def content():
    box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=8, margin=12)
    tabs = Gtk.Notebook()
    for _ in range(3):
        tabs.append_page(Gtk.Label(label=" "), Gtk.Label(label="HI"))
    scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0, 10, 1)
    scale.set_draw_value(False)
    scale.set_value(4)
    model = Gtk.ListStore(str)
    for _ in range(12):
        model.append(["HI"])
    view = Gtk.TreeView(model=model)
    for _ in range(3):
        column = Gtk.TreeViewColumn("HI", Gtk.CellRendererText(), text=0)
        column.set_min_width(70)
        column.set_resizable(True)
        view.append_column(column)
    scrolled = Gtk.ScrolledWindow(shadow_type=Gtk.ShadowType.IN, child=view)
    scrolled.set_policy(Gtk.PolicyType.NEVER, Gtk.PolicyType.ALWAYS)
    scrolled.set_size_request(-1, 110)
    for part in (tabs, scale, scrolled):
        box.add(part)
    return box, tabs, scale, view, scrolled


def place(window, widget):
    """The widget's box on the screen."""
    _, x, y = window.get_window().get_origin()
    dx, dy = widget.translate_coordinates(window, 0, 0)
    size = widget.get_allocation()
    return x + dx, y + dy, size.width, size.height


def controls(mouse, window, parts, picture):
    _, tabs, scale, view, scrolled = parts
    x, y, width, height = place(window, scale)
    knob = x + 12 + 0.4 * (width - 24)
    for name, down in (("rest", None), ("hover", False), ("pressed", True)):
        mouse.move(*((5, 5) if down is None else (knob, y + height / 2)))
        if down:
            mouse.press(True)
        image = shot(picture(f"scale-{name}"), (x, y, width, height))
        lines(f"scale-{name}", image, int(knob - x), height // 2)
        if down:
            mouse.press(False)
    x, y, width, height = place(window, scrolled.get_vscrollbar())
    for name, down in (("rest", None), ("hover", False), ("pressed", True)):
        mouse.move(*((5, 5) if down is None else (x + width / 2, y + 14)))
        if down:
            mouse.press(True)
        image = shot(picture(f"scroll-bar-{name}"), (x - 4, y, width + 8, height))
        lines(f"scroll-bar-{name}", image, 4 + width // 2, 14)
        if down:
            mouse.press(False)
    header = view.get_column(1).get_button()
    x, y, width, height = place(window, header)
    for name, down in (("rest", None), ("hover", False), ("pressed", True)):
        mouse.move(*((5, 5) if down is None else (x + width / 2, y + 8)))
        if down:
            mouse.press(True)
        image = shot(picture(f"column-{name}"), (x - 4, y - 4, width + 8, height + 8))
        lines(f"column-{name}", image, 4 + width // 2, 4 + height // 2)
        if down:
            mouse.press(False)
    x, y, width, height = place(window, tabs)
    second = place(window, tabs.get_tab_label(tabs.get_nth_page(1)))
    for name in ("rest", "hover"):
        mouse.move(*((5, 5) if name == "rest" else (second[0] + 4, second[1] + 4)))
        image = shot(picture(f"tab-{name}"), (x, y, width, height))
        lines(f"tab-{name}", image, second[0] - x - 3, 12)
    _, x, y = window.get_window().get_origin()
    row = place(window, view)
    mouse.move(row[0] + 200, row[1] + 80)
    image = shot(picture("row-hover"), row)
    lines("row-hover", image, 180, 80)


def marks_and_buttons():
    """Controls drawn from images, which are sharp only at this scale, and
    buttons with the focus or as a dialog's default."""
    grid = Gtk.Grid(row_spacing=10, column_spacing=10, margin=20)
    parts = {}
    for column, (name, on, sensitive) in enumerate((
            ("off", False, True), ("on", True, True),
            ("off-disabled", False, False), ("on-disabled", True, False))):
        radio = Gtk.RadioButton(group=Gtk.RadioButton())
        radio.set_active(on)
        made = {"check": Gtk.CheckButton(active=on), "radio": radio,
                "mixed": Gtk.CheckButton(inconsistent=True),
                "switch": Gtk.Switch(active=on, state=on),
                "toggle": Gtk.ToggleButton(label="    ", active=on)}
        for row, (kind, widget) in enumerate(made.items()):
            widget.set_sensitive(sensitive)
            widget.set_valign(Gtk.Align.CENTER)
            widget.set_halign(Gtk.Align.START)
            grid.attach(widget, column, row, 1, 1)
            parts[f"{kind}-{name}"] = widget
    standard = Gtk.Button(label="    ", can_default=True)
    grid.attach(standard, 0, 5, 1, 1)
    check = Gtk.CheckButton(label="HI")
    grid.attach(check, 1, 5, 1, 1)
    parts["default-button"] = standard
    parts["check-label"] = check
    return grid, parts, standard


def small_controls(mouse, picture):
    window = Gtk.Window(title="Marks")
    grid, parts, standard = marks_and_buttons()
    window.add(grid)
    window.show_all()
    window.move(850, 300)
    settle(0.5)
    mouse.move(*(at - 10 for at in place(window, grid)[:2]))
    mouse.press(True)
    mouse.press(False)
    standard.grab_default()
    for name, focus in (("", None), ("-focus", "toggle-off"),
                        ("-focus", "check-label"), ("-focus", "switch-off")):
        if focus:
            parts[focus].grab_focus()
        window.set_focus_visible(focus is not None)
        settle(0.2)
        for part in [focus] if focus else parts:
            x, y, width, height = place(window, parts[part])
            image = shot(picture(f"{part}{name}"),
                         (x - 4, y - 4, width + 8, height + 8))
            lines(f"{part}{name}", image, 4 + 7, 4 + height // 2)
    menu = Gtk.Menu()
    for _ in range(4):
        menu.append(Gtk.MenuItem(label="a longer title"))
    menu.show_all()
    menu.popup_at_widget(standard, Gdk.Gravity.SOUTH_WEST,
                         Gdk.Gravity.NORTH_WEST, None)
    settle(0.4)
    # beside the window, on the white behind it
    menu.get_toplevel().get_window().move(1200, 500)
    settle(0.3)
    size = menu.get_toplevel().get_allocation()
    image = shot(picture("menu"), (1170, 470, size.width + 60, size.height + 60))
    lines("menu", image, image.width // 2, image.height // 2)
    menu.popdown()
    window.destroy()
    settle(0.2)


def frame(mouse, window, picture, state):
    outer = window.get_window().get_frame_extents()
    if outer.height == window.get_window().get_height():
        raise SystemExit("The window has no frame: see marco-*.log")
    _, x, y = window.get_window().get_origin()
    bar = y - outer.y
    print(f"frame-{state} title bar {bar} left {x - outer.x}")
    box = (outer.x - 60, outer.y - 60, outer.width + 120, outer.height + 120)
    mouse.move(5, 5)
    image = shot(picture(f"frame-{state}"), box)
    lines(f"frame-{state}", image, 60 + 12, 60 + bar // 2)
    lines(f"frame-{state}-below", image, 60 + outer.width // 2, 60 + 200)
    if state == "inactive":
        return
    for button, at in title_buttons(mouse, outer, bar, picture):
        for name, down in (("hover", False), ("pressed", True)):
            mouse.move(*at)
            if down:
                mouse.press(True)
            box = (at[0] - 20, outer.y, 40, bar)
            image = shot(picture(f"{button}-{name}"), box)
            lines(f"{button}-{name}", image, 20, at[1] - outer.y)
            if down:
                mouse.move(5, 5)
                mouse.press(False)


def title_buttons(mouse, outer, bar, picture):
    """The buttons of the title bar from the right, where the mouse changes
    what is shown; prints their boxes."""
    found = []
    title = (outer.x, outer.y, outer.width, bar)
    mouse.move(5, 5)
    rest = shot(picture("title"), title)
    for x in range(outer.x + outer.width - 4, outer.x + outer.width - 150, -4):
        mouse.move(x, outer.y + bar // 2, 0.08)
        box = ImageChops.difference(rest, shot(picture("scan"), title)).getbbox()
        if box and box not in found:
            found.append(box)
    for number, box in enumerate(found):
        print(f"title-button {number} changes {box}")
    middles = [(outer.x + (box[0] + box[2]) // 2, outer.y + (box[1] + box[3]) // 2)
               for box in found]
    return list(zip(("close", "maximize", "minimize"), middles))


def main():
    theme, out, icons = sys.argv[1:]
    # what Marco reads from the desktop's settings
    for key, value in (("theme", theme.removesuffix(":dark")),
                       ("titlebar-font", "Noto Sans Bold 10"),
                       ("compositing-manager", "true"), ("num-workspaces", "1"),
                       ("button-layout", ":minimize,maximize,close")):
        subprocess.run(["gsettings", "set", "org.mate.Marco.general", key, value],
                       check=True)
    # and from GTK's, for the colors of the frame
    config = pathlib.Path(GLib.get_user_config_dir(), "gtk-3.0")
    config.mkdir(parents=True, exist_ok=True)
    (config / "settings.ini").write_text(
        f"[Settings]\ngtk-theme-name={theme.removesuffix(':dark')}\n"
        f"gtk-application-prefer-dark-theme={int(theme.endswith(':dark'))}\n",
        encoding="utf-8")
    settings = Gtk.Settings.get_default()
    settings.props.gtk_theme_name = theme.removesuffix(":dark")
    settings.props.gtk_application_prefer_dark_theme = theme.endswith(":dark")
    settings.props.gtk_icon_theme_name = icons
    settings.props.gtk_enable_animations = False
    settings.props.gtk_overlay_scrolling = False
    settings.props.gtk_font_name = "Noto Sans 10"
    manager = subprocess.Popen(["marco", "--no-force-fullscreen"],
                               stdout=subprocess.DEVNULL,
                               stderr=open(f"{out}/marco-{theme}.log", "w"))
    try:
        time.sleep(2)
        backdrop = Gtk.Window(type_hint=Gdk.WindowTypeHint.DESKTOP)
        style = Gtk.CssProvider()
        style.load_from_data(b".measure { background: #FFFFFF; }")
        backdrop.get_style_context().add_provider(
            style, Gtk.STYLE_PROVIDER_PRIORITY_USER)
        backdrop.get_style_context().add_class("measure")
        backdrop.set_default_size(1600, 1200)
        backdrop.show_all()
        settle(0.5)
        window = Gtk.Window(title="Title", default_width=SIZE[0],
                            default_height=SIZE[1])
        parts = content()
        window.add(parts[0])
        window.show_all()
        window.move(300, 300)
        window.present()
        settle(1)
        mouse = Mouse()

        def picture(name):
            return f"{out}/screen-{name}-{theme}.png"

        controls(mouse, window, parts, picture)
        frame(mouse, window, picture, "active")
        small_controls(mouse, picture)
        other = Gtk.Window(title="Other", default_width=200, default_height=100)
        other.show_all()
        other.move(1100, 900)
        settle(0.5)
        # a click, for a window does not take the focus by itself
        mouse.move(*place(other, other)[:2])
        mouse.press(True)
        mouse.press(False)
        settle(0.5)
        if window.is_active():
            raise SystemExit("The window still has the focus")
        frame(mouse, window, picture, "inactive")
    finally:
        manager.terminate()
        manager.wait(10)


if __name__ == "__main__":
    main()
