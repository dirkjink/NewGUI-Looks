#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The NewGUI Authors
#
# SPDX-License-Identifier: MIT
"""Runs the window manager Muffin without Cinnamon, for screen.py.

Fedora has Muffin only as the library that Cinnamon links.
"""

import ctypes
import sys

import gi

gi.require_version("Meta", "0")
gi.disable_legacy_autoinit()  # Muffin opens the display itself
from gi.repository import GObject, Meta  # noqa: E402


class Plugin(Meta.Plugin):
    """Shows windows as they are, without effects."""

    __gtype_name__ = "MeasurePlugin"

    def do_start(self):
        display = self.get_display()
        Meta.get_window_group_for_display(display).show()
        Meta.get_stage_for_display(display).show()

    def do_map(self, actor):
        actor.show()
        self.map_completed(actor)

    def do_destroy(self, actor):
        self.destroy_completed(actor)


Meta.Plugin.manager_set_plugin_type(GObject.type_from_name("MeasurePlugin"))
# not in the bindings
muffin = ctypes.CDLL("libmuffin.so.0")
muffin.meta_init()
Meta.register_with_session()
sys.exit(muffin.meta_run())
