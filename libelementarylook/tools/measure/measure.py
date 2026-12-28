#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Shows GTK 4's controls in the style of elementary OS and measures them.

Usage: measure.py light|dark <directory for the pictures>

For every control and state it prints the name, x, y, width, height and text
color, and the colors along two lines: H from left to right through the middle,
V from top to bottom, 7 pixels from the left edge. An entry "2:#E6E6E7" means:
from 2 pixels after the control's edge on, this color. The lines begin 4 pixels
outside the control. Runs in the container of the Dockerfile beside it.
"""

import sys

import gi

gi.require_version("Gtk", "4.0")
gi.require_version("Gsk", "4.0")
gi.require_version("Granite", "7.0")
from gi.repository import Gio, GLib, Granite, Graphene, Gsk, Gtk  # noqa: E402
from PIL import Image  # noqa: E402

THEME = "io.elementary.stylesheet.blueberry"
SCALE = 4
MARGIN = 24  # around each window, for shadows
OUTSIDE = 4
FROM_LEFT = 7

Flags = Gtk.StateFlags
HOVER = Flags.PRELIGHT
PRESSED = Flags.ACTIVE | Flags.PRELIGHT
FOCUS = Flags.FOCUSED | Flags.FOCUS_VISIBLE | Flags.FOCUS_WITHIN
OFF = "off"
STATES = {"rest": None, "hover": HOVER, "pressed": PRESSED, "focus": FOCUS,
          "disabled": OFF}


class WindowBox(Gtk.Box):
    """A box drawn as a window with its shadow, which GTK leaves out on an X
    server without a compositor."""

    __gtype_name__ = "MeasureWindowBox"


WindowBox.set_css_name("window")


class PopoverBox(Gtk.Box):
    """The part of a menu that has the background and the shadow."""

    __gtype_name__ = "MeasurePopoverBox"


PopoverBox.set_css_name("contents")


class PopoverParent(Gtk.Box):
    """The popover around it, which the style asks for."""

    __gtype_name__ = "MeasurePopoverParent"


PopoverParent.set_css_name("popover")


def descendants(widget, path=""):
    """Yields every widget from `widget` on with its path of CSS names."""
    path = f"{path}/{widget.get_css_name()}"
    yield path, widget
    child = widget.get_first_child()
    number = 0
    while child:
        yield from descendants(child, path + (str(number) if number else ""))
        child = child.get_next_sibling()
        number += 1


def in_state(widget, state, deep=False):
    """Puts a widget, or all it consists of, into a state."""
    if state == OFF:
        widget.set_sensitive(False)
    elif state is not None:
        for _, part in descendants(widget) if deep else [("", widget)]:
            part.set_state_flags(state, False)
    return widget


def buttons():
    for style in ("", "suggested-action", "destructive-action", "flat"):
        for on in (False, True):
            for name, state in STATES.items():
                button = Gtk.ToggleButton(label="    ", active=on)
                if style:
                    button.add_css_class(style)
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
                else:
                    mark = Gtk.CheckButton(inconsistent=value == "mixed")
                    if kind == "radio":
                        mark.set_group(Gtk.CheckButton())
                    mark.set_active(value == "on")
                yield (f"{kind}-{value}-{name}",
                       in_state(mark, state, deep=kind != "switch"))


def fields():
    for name, state in STATES.items():
        yield f"entry-{name}", in_state(Gtk.Entry(width_chars=8), state)
        spin = Gtk.SpinButton.new_with_range(0, 99, 1)
        spin.set_value(5)
        inner = name in ("hover", "pressed")
        for _, part in descendants(spin):
            if inner and part.get_css_name() == "button":
                part.set_state_flags(state, False)
        yield f"spin-{name}", spin if inner else in_state(spin, state)
        yield (f"drop-down-{name}",
               in_state(Gtk.DropDown.new_from_strings(["    "]), state,
                        deep=state != OFF))
    wrong = Gtk.Entry(width_chars=8)
    wrong.add_css_class("error")
    yield "entry-error", wrong
    chosen = Gtk.Entry(width_chars=8, text="        ")
    chosen.set_state_flags(Flags.FOCUSED | Flags.FOCUS_WITHIN, False)
    chosen.get_first_child().select_region(0, -1)
    yield "entry-selected", chosen
    done = Gtk.Label(label="IIII")
    done.add_css_class("success")
    yield "label-success", done
    yield "link", Gtk.LinkButton(uri="x", label="IIII")


def ranges():
    for name, state in STATES.items():
        scale = Gtk.Scale.new_with_range(Gtk.Orientation.HORIZONTAL, 0, 10, 1)
        scale.set_value(4)
        scale.set_size_request(200, -1)
        yield f"scale-{name}", in_state(scale, state, deep=state != OFF)
    progress = Gtk.ProgressBar(fraction=0.4)
    progress.set_size_request(200, -1)
    yield "progress", progress
    for overlay in (False, True):
        for name in ("rest", "hover", "pressed"):
            bar = Gtk.Scrollbar(
                orientation=Gtk.Orientation.VERTICAL,
                adjustment=Gtk.Adjustment(lower=0, upper=100, page_size=30,
                                          value=20))
            bar.set_size_request(-1, 90)
            if overlay:
                bar.add_css_class("overlay-indicator")
                if name != "rest":
                    bar.add_css_class("hovering")
            yield (f"{'overlay' if overlay else 'scroll'}-bar-{name}",
                   in_state(bar, STATES[name], deep=True))


def list_box(sidebar):
    rows = Gtk.ListBox()
    if sidebar:
        rows.add_css_class("navigation-sidebar")
    for _ in range(4):
        rows.append(Gtk.Label(label="HI", xalign=0))
    rows.select_row(rows.get_row_at_index(1))
    rows.get_row_at_index(2).set_state_flags(HOVER, False)
    rows.set_size_request(200, -1)
    return rows


def containers():
    tabs = Gtk.Notebook()
    for _ in range(3):
        tabs.append_page(Gtk.Label(label=" "), Gtk.Label(label="HI"))
    tabs.set_size_request(260, 90)
    headers = [part for _, part in descendants(tabs)
               if part.get_css_name() == "tab"]
    headers[1].set_state_flags(HOVER, False)
    yield "notebook", tabs
    frame = Gtk.Frame(label="Group", child=Gtk.Label(label=" "))
    frame.set_size_request(200, 90)
    yield "frame", frame
    line = Gtk.Separator()
    line.set_size_request(200, -1)
    yield "separator", line
    yield "list", list_box(sidebar=False)
    yield "sidebar", list_box(sidebar=True)
    model = Gio.Menu()
    for title in ("    ", "     "):
        model.append_submenu(title, Gio.Menu())
    bar = Gtk.PopoverMenuBar.new_from_model(model)
    items = [part for _, part in descendants(bar)
             if part.get_css_name() == "item"]
    items[1].set_state_flags(HOVER | Flags.SELECTED, False)
    yield "menu-bar", bar
    # the stems of the letters show the title's color with its opacity
    table = Gtk.ColumnView(
        model=Gtk.NoSelection(model=Gio.ListStore(item_type=Gtk.Label)))
    table.append_column(Gtk.ColumnViewColumn(
        title="HI", factory=Gtk.SignalListItemFactory()))
    table.set_size_request(200, 60)
    yield "columns", table


class ToolTipBox(Gtk.Box):
    """The part of a tool tip that has the background."""

    __gtype_name__ = "MeasureToolTipBox"


ToolTipBox.set_css_name("tooltip")


def menu(parent):
    """An open menu, a window of its own."""
    actions = Gio.SimpleActionGroup()
    actions.add_action(Gio.SimpleAction.new("plain", None))
    actions.add_action(Gio.SimpleAction.new_stateful(
        "check", None, GLib.Variant("b", True)))
    actions.add_action(Gio.SimpleAction.new_stateful(
        "radio", GLib.VariantType("s"), GLib.Variant("s", "a")))
    parent.insert_action_group("m", actions)
    first, second = Gio.Menu(), Gio.Menu()
    first.append("HI", "m.plain")
    first.append("HI", "m.plain")
    second.append("HI", "m.check")
    second.append("HI", "m.radio::a")
    second.append("HI", "m.missing")
    more = Gio.Menu()
    more.append("HI", "m.plain")
    second.append_submenu("HI", more)
    model = Gio.Menu()
    model.append_section(None, first)
    model.append_section(None, second)
    popover = Gtk.PopoverMenu.new_from_model_full(
        model, Gtk.PopoverMenuFlags.NESTED)
    popover.set_parent(parent)
    popover.set_autohide(False)
    popover.set_has_arrow(False)
    return popover


def shadows():
    for name in ("window", "menu"):
        box = WindowBox() if name == "window" else PopoverBox()
        box.set_size_request(200, 160)
        outer = box
        if name == "window":
            box.add_css_class("csd")
            box.add_css_class("background")
        else:
            outer = PopoverParent()
            outer.add_css_class("background")
            outer.add_css_class("menu")
            outer.append(box)
        outer.set_margin_top(60)
        outer.set_margin_bottom(60)
        outer.set_margin_start(60)
        outer.set_margin_end(60)
        yield f"{name}-frame", outer
    tip = ToolTipBox()
    tip.add_css_class("background")
    tip.append(Gtk.Label(label="HI"))
    yield "tool-tip", tip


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
        ok, box = part.compute_bounds(window)
        if not ok or box.size.width < 1 or box.size.height < 1:
            continue
        x, y = box.origin.x, box.origin.y
        width, height = box.size.width, box.size.height
        text = part.get_color()
        # out of the range of sRGB where the style computes in OKLab
        color = [min(255, max(0, round(value * 255))) for value in
                 (text.red, text.green, text.blue, text.alpha)]
        print(f"{name}{path} {x:g} {y:g} {width:g} {height:g} "
              f"text {hexadecimal(color)}")

        def pixel(value):
            return int((value + MARGIN) * SCALE)

        def along(length):
            return [step / SCALE - OUTSIDE
                    for step in range(int((length + 2 * OUTSIDE) * SCALE))]

        middle = pixel(y + height / 2)
        column = pixel(x + FROM_LEFT)
        print("   H", runs(image, [(at, (pixel(x + at), middle))
                                   for at in along(width)]))
        print("   V", runs(image, [(at, (column, pixel(y + at)))
                                   for at in along(height)]))


def picture(window, path):
    """Saves the window at SCALE with MARGIN around it."""
    width, height = window.get_width(), window.get_height()
    snapshot = Gtk.Snapshot()
    snapshot.scale(SCALE, SCALE)
    Gtk.WidgetPaintable.new(window).snapshot(snapshot, width, height)
    renderer = Gsk.CairoRenderer()
    renderer.realize(None)
    area = Graphene.Rect().init(-MARGIN * SCALE, -MARGIN * SCALE,
                                (width + 2 * MARGIN) * SCALE,
                                (height + 2 * MARGIN) * SCALE)
    renderer.render_texture(snapshot.to_node(), area).save_to_png(path)
    renderer.unrealize()
    return Image.open(path).convert("RGBA")


def main():
    mode, out = sys.argv[1:]
    Gtk.init()
    settings = Gtk.Settings.get_default()
    settings.props.gtk_icon_theme_name = "elementary"
    Granite.init()
    # after Granite, which takes the theme away and follows the desktop's scheme
    settings.props.gtk_theme_name = THEME
    settings.props.gtk_application_prefer_dark_theme = mode == "dark"
    settings.props.gtk_enable_animations = False
    settings.props.gtk_font_name = "Inter 9"
    settings.props.gtk_decoration_layout = "close:maximize"

    pages = []
    for make, columns in ((buttons, 5), (marks, 5), (fields, 3), (ranges, 3),
                          (containers, 3), (shadows, 2)):
        window = Gtk.Window(decorated=False)
        grid = Gtk.Grid(row_spacing=14, column_spacing=16, margin_top=16,
                        margin_bottom=16, margin_start=16, margin_end=16)
        window.set_child(grid)
        controls = list(make())
        for number, (_, widget) in enumerate(controls):
            widget.set_halign(Gtk.Align.START)
            widget.set_valign(Gtk.Align.CENTER)
            grid.attach(widget, number % columns, number // columns, 1, 1)
        pages.append((make.__name__, window, controls))
    titled = Gtk.Window(default_width=420, default_height=140, title="Title")
    header = Gtk.HeaderBar()
    titled.set_titlebar(header)
    titled.set_child(Gtk.Box())
    pages.append(("title-bar", titled, [("title-bar", header)]))
    opener = pages[4][1].get_child()
    popover = menu(opener)
    pages.append(("menu", popover, [("menu", popover)]))
    for name, window, _ in pages:
        if name != "menu":
            window.present()
    popover.popup()

    loop = GLib.MainLoop()

    def measure():
        try:
            items = [part for _, part in descendants(popover)
                     if part.get_css_name() == "modelbutton"]
            items[1].set_state_flags(HOVER | Flags.SELECTED, False)
            for backdrop in (False, True):
                for name, window, controls in pages:
                    if backdrop and name not in ("title-bar", "shadows"):
                        continue
                    if name == "title-bar":
                        controls = [("window", window)]
                    if backdrop:
                        name += "-inactive"
                        window.set_state_flags(Flags.BACKDROP, False)
                    else:
                        window.unset_state_flags(Flags.BACKDROP)
                    while GLib.MainContext.default().iteration(False):
                        pass
                    image = picture(window, f"{out}/{name}-{mode}.png")
                    print("==", name)
                    for control, widget in controls:
                        report(window, image, control, widget)
        finally:
            loop.quit()

    GLib.timeout_add(700, measure)
    loop.run()


if __name__ == "__main__":
    main()
