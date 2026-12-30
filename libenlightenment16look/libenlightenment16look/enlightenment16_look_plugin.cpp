// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

// The look Enlightenment 0.16 as a look plugin, for
// ngui::look::LookRegistry::load_plugin(): the same look as
// create_enlightenment16_look().

#include <libenlightenment16look/private/enlightenment16_control_look.hpp>
#include <libenlightenment16look/private/plugin_export.hpp>

#include <libngui/look/control_look.hpp>
#include <libngui/look/extension/look_plugin.hpp>

// LIBNGUI_LOOK_PLUGIN() marks the plugin's functions with
// LIBNGUI_LOOK_PLUGIN_EXPORT, expanded where it is used: here with the export
// macro CMake generates for this plugin. The C linkage stays NewGUI's.
#undef LIBNGUI_LOOK_PLUGIN_EXPORT
#define LIBNGUI_LOOK_PLUGIN_EXPORT \
  extern "C" LIBENLIGHTENMENT16LOOK_PLUGIN_EXPORT

namespace {

// NewGUI takes the look as a raw pointer across the C boundary and destroys it
// through the plugin's own function, in the module that allocated it.
ngui::look::ControlLook* create_plugin_look() {
  // NOLINTNEXTLINE(cppcoreguidelines-owning-memory)
  return new enlightenment16look::details::Enlightenment16ControlLook();
}

}  // namespace

LIBNGUI_LOOK_PLUGIN(create_plugin_look)
