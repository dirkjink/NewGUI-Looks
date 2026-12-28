#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Shows GTK 3's controls in one of its themes and measures them.

Usage: measure.py <theme>[:dark] <directory for the pictures> <icon theme>

For every control and state it prints the name, x, y, width, height and text
color, and the colors along two lines: H from left to right through the middle,
V from top to bottom, 7 pixels from the left edge. An entry "2:#E6E6E7" means:
from 2 pixels after the control's edge on, this color. The lines begin 4 pixels
outside the control. Runs in the container of the Dockerfile beside it.
"""

import sys

import gi

gi.require_version("Gdk", "3.0")
gi.require_version("Gtk", "3.0")
from gi.repository import Gdk, GLib, Gtk  # noqa: E402
import cairo  # noqa: E402
from PIL import Image  # noqa: E402

SCALE = 4
OUTSIDE = 4
FROM_LEFT = 7

Flags = Gtk.StateFlags
STATES = {"rest": None, "hover": Flags.PRELIGHT,
          "pressed": Flags.ACTIVE | Flags.PRELIGHT, "focus": Flags.FOCUSED,
          "disabled": Flags.INSENSITIVE}


class ToolTip(Gtk.Box):
    """The part of a tool tip that has the background."""

    __gtype_name__ = "MeasureToolTip"


ToolTip.set_css_name("tooltip")


def in_state(widget, state):
    """Puts a widget into a state beside those it has."""
    if state == Flags.INSENSITIVE:
        widget.set_sensitive(False)
    elif state is not None:
        widget.set_state_flags(state, False)
    return widget


def descendants(widget, path=""):
    """Yields every widget from `widget` on with its path of CSS names."""
    path = f"{path}/{widget.get_css_name()}"
    yield path, widget
    if isinstance(widget, Gtk.Container):
        found = []
        widget.forall(found.append)
        for number, child in enumerate(found):
            yield from descendants(child, path + (str(number) if number else ""))


def buttons():
    for style in ("", "suggested-action", "flat"):
        for on in (False, True):
            for name, state in STATES.items():
                button = Gtk.ToggleButton(label="    ", active=on)
                if style:
                    button.get_style_context().add_class(style)
                yield (f"button-{style or 'normal'}-{'on' if on else 'off'}"
                       f"-{name}", in_state(button, state))


def marks():
    for kind in ("check", "radio", "switch"):
        for value in ("off", "on", "mixed"):
            if value == "mixed" and kind != "check":
                continue
            for name, state in STATES.items():
                if kind == "switch":
                    mark = Gtk.Switch(active=value == "on", state=value == "on")
                elif kind == "radio":
                    first = Gtk.RadioButton()
                    mark = Gtk.RadioButton(group=first)
                    mark.set_active(value == "on")
                else:
                    mark = Gtk.CheckButton(inconsistent=value == "mixed",
                                           active=value == "on")
                yield f"{kind}-{value}-{name}", in_state(mark, state)


def fields():
    for name, state in STATES.items():
        yield f"entry-{name}", in_state(Gtk.Entry(width_chars=8), state)
        spin = Gtk.SpinButton.new_with_range(0, 99, 1)
        spin.set_value(5)
        yield f"spin-{name}", in_state(spin, state)
        combo = Gtk.ComboBoxText()
        combo.append_text("    ")
        combo.set_active(0)
        for _, part in descendants(combo):
            if isinstance(part, Gtk.ToggleButton):
                in_state(part, state)
        yield f"drop-down-{name}", combo
    wrong = Gtk.Entry(width_chars=8)
    wrong.get_style_context().add_class("error")
    yield "entry-error", wrong
    yield "link", Gtk.LinkButton(uri="x", label="IIII")
    visited = Gtk.LinkButton(uri="x", label="IIII", visited=True)
    yield "link-visited", visited


def ranges():
    for name, state in STATES.items():
        scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0, 10, 1)
        scale.set_draw_value(False)
        scale.set_value(4)
        scale.set_size_request(200, -1)
        yield f"scale-{name}", in_state(scale, state)
    progress = Gtk.ProgressBar(fraction=0.4)
    progress.set_size_request(200, -1)
    yield "progress", progress
    for name in ("rest", "hover", "pressed"):
        bar = Gtk.Scrollbar(
            orientation=Gtk.Orientation.VERTICAL,
            adjustment=Gtk.Adjustment(lower=0, upper=100, page_size=30,
                                      value=20))
        bar.set_size_request(-1, 90)
        yield f"scroll-bar-{name}", in_state(bar, STATES[name])


def tree(headers, sidebar=False):
    model = Gtk.ListStore(str)
    for _ in range(4):
        model.append(["HI"])
    view = Gtk.TreeView(model=model, headers_visible=headers)
    column = Gtk.TreeViewColumn("HI", Gtk.CellRendererText(), text=0)
    column.set_resizable(True)
    view.append_column(column)
    view.append_column(Gtk.TreeViewColumn("HI", Gtk.CellRendererText(), text=0))
    view.get_selection().select_path(1)
    if sidebar:
        view.get_style_context().add_class("sidebar")
    scrolled = Gtk.ScrolledWindow(shadow_type=Gtk.ShadowType.IN, child=view)
    if sidebar:
        scrolled.get_style_context().add_class("sidebar")
    scrolled.set_policy(Gtk.PolicyType.NEVER, Gtk.PolicyType.NEVER)
    scrolled.set_size_request(200, -1)
    return scrolled


def list_box():
    rows = Gtk.ListBox()
    for _ in range(4):
        rows.add(Gtk.Label(label="HI", xalign=0))
    rows.select_row(rows.get_row_at_index(1))
    in_state(rows.get_row_at_index(2), Flags.PRELIGHT)
    rows.set_size_request(200, -1)
    return rows


def menu_bar():
    bar = Gtk.MenuBar()
    for number in range(3):
        item = Gtk.MenuItem(label="HI")
        if number == 1:
            in_state(item, Flags.PRELIGHT)
        bar.append(item)
    return bar


def containers():
    tabs = Gtk.Notebook()
    for _ in range(3):
        tabs.append_page(Gtk.Label(label=" "), Gtk.Label(label="HI"))
    tabs.set_size_request(260, 90)
    yield "notebook", tabs
    frame = Gtk.Frame(label="Group", child=Gtk.Label(label=" "))
    frame.set_size_request(200, 90)
    yield "frame", frame
    line = Gtk.Separator()
    line.set_size_request(200, -1)
    yield "separator", line
    yield "tree", tree(headers=True)
    yield "tree-sidebar", tree(headers=False, sidebar=True)
    yield "list", list_box()
    yield "menu-bar", menu_bar()
    toolbar = Gtk.Toolbar()
    toolbar.get_style_context().add_class("primary-toolbar")
    toolbar.insert(Gtk.ToolButton(label="HI"), 0)
    toolbar.set_size_request(200, -1)
    yield "toolbar", toolbar
    tip = ToolTip()
    tip.get_style_context().add_class("background")
    tip.add(Gtk.Label(label="HI", margin=6))
    yield "tool-tip", tip
    status = Gtk.Statusbar()
    status.set_size_request(200, -1)
    yield "status-bar", status


def menus():
    """The content of a menu, in a window of its own as in GTK."""
    menu = Gtk.Menu()
    for number, item in enumerate((
            Gtk.MenuItem(label="HI"), Gtk.MenuItem(label="HI"),
            Gtk.SeparatorMenuItem(), Gtk.CheckMenuItem(label="HI", active=True),
            Gtk.CheckMenuItem(label="HI", active=True, draw_as_radio=True),
            Gtk.MenuItem(label="HI", sensitive=False),
            Gtk.MenuItem(label="HI", submenu=Gtk.Menu()))):
        if number == 1:
            in_state(item, Flags.PRELIGHT)
        menu.append(item)
    menu.show_all()
    return menu


def hexadecimal(pixel):
    red, green, blue, alpha = pixel
    opacity = "" if alpha == 255 else f"@{alpha / 255:.2f}"
    return f"#{red:02X}{green:02X}{blue:02X}{opacity}"


def runs(image, points):
    """Where along `points`, pairs of a position and a pixel, the color
    changes, and to what."""
    result = []
    last = None
    for position, (x, y) in points:
        if not (0 <= x < image.width and 0 <= y < image.height):
            continue
        color = image.getpixel((x, y))
        if color != last:
            result.append(f"{position:g}:{hexadecimal(color)}")
            last = color
    return " ".join(result)


def report(window, image, name, widget):
    for path, part in descendants(widget):
        box = part.get_allocation()
        place = part.translate_coordinates(window, 0, 0)
        if place is None or not part.get_mapped() or box.width <= 1:
            continue
        x, y = place
        width, height = box.width, box.height
        style = part.get_style_context()
        text = style.get_color(style.get_state())
        color = [round(value * 255) for value in
                 (text.red, text.green, text.blue, text.alpha)]
        print(f"{name}{path} {x:g} {y:g} {width:g} {height:g} "
              f"text {hexadecimal(color)}")

        def along(length):
            return [step / SCALE - OUTSIDE
                    for step in range(int((length + 2 * OUTSIDE) * SCALE))]

        middle = int((y + height / 2) * SCALE)
        column = int((x + FROM_LEFT) * SCALE)
        print("   H", runs(image, [(at, (int((x + at) * SCALE), middle))
                                   for at in along(width)]))
        print("   V", runs(image, [(at, (column, int((y + at) * SCALE)))
                                   for at in along(height)]))


def picture(window, path):
    """Draws the window at SCALE, the theme's images included."""
    width, height = window.get_allocated_width(), window.get_allocated_height()
    surface = cairo.ImageSurface(cairo.FORMAT_ARGB32, width * SCALE,
                                 height * SCALE)
    context = cairo.Context(surface)
    context.scale(SCALE, SCALE)
    window.draw(context)
    surface.write_to_png(path)
    return Image.open(path).convert("RGBA")


def settle():
    while Gtk.events_pending():
        Gtk.main_iteration_do(False)


def named_colors(widget):
    """Prints the theme's colors that no control above shows."""
    print("== named")
    for name in ("success_color", "warning_color", "error_color",
                 "theme_selected_bg_color"):
        found, color = widget.get_style_context().lookup_color(name)
        print(name, color.to_string() if found else "none")


def main():
    theme, out, icons = sys.argv[1:]
    settings = Gtk.Settings.get_default()
    settings.props.gtk_theme_name = theme.removesuffix(":dark")
    settings.props.gtk_application_prefer_dark_theme = theme.endswith(":dark")
    settings.props.gtk_icon_theme_name = icons
    settings.props.gtk_enable_animations = False
    settings.props.gtk_overlay_scrolling = False
    settings.props.gtk_font_name = "Noto Sans 10"

    pages = []
    for make, columns in ((buttons, 5), (marks, 5), (fields, 3), (ranges, 3),
                          (containers, 3)):
        window = Gtk.Window(type=Gtk.WindowType.POPUP)
        grid = Gtk.Grid(row_spacing=14, column_spacing=16, margin=16)
        window.add(grid)
        controls = list(make())
        for number, (_, widget) in enumerate(controls):
            widget.set_halign(Gtk.Align.START)
            widget.set_valign(Gtk.Align.CENTER)
            grid.attach(widget, number % columns, number // columns, 1, 1)
        window.show_all()
        pages.append((make.__name__, window, controls))
    menu = menus()
    menu.popup_at_widget(pages[0][1], Gdk.Gravity.NORTH_WEST,
                         Gdk.Gravity.NORTH_WEST, None)
    pages.append(("menu", menu.get_toplevel(), [("menu", menu)]))

    def measure():
        try:
            settle()
            named_colors(pages[0][1])
            for name, window, controls in pages:
                image = picture(window, f"{out}/{name}-{theme}.png")
                print("==", name)
                for control, widget in controls:
                    report(window, image, control, widget)
        finally:
            Gtk.main_quit()

    GLib.timeout_add(700, measure)
    Gtk.main()


if __name__ == "__main__":
    main()
