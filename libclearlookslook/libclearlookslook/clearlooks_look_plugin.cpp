// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

// The look Clearlooks as a look plugin, for
// ngui::look::LookRegistry::load_plugin(): the same look as
// create_clearlooks_look().

#include <libclearlookslook/private/clearlooks_control_look.hpp>
#include <libclearlookslook/private/plugin_export.hpp>

#include <libngui/look/control_look.hpp>
#include <libngui/look/extension/look_plugin.hpp>

// LIBNGUI_LOOK_PLUGIN() marks the plugin's functions with
// LIBNGUI_LOOK_PLUGIN_EXPORT, expanded where it is used: here with the export
// macro CMake generates for this plugin. The C linkage stays NewGUI's.
#undef LIBNGUI_LOOK_PLUGIN_EXPORT
#define LIBNGUI_LOOK_PLUGIN_EXPORT extern "C" LIBCLEARLOOKSLOOK_PLUGIN_EXPORT

namespace {

// NewGUI takes the look as a raw pointer across the C boundary and destroys it
// through the plugin's own function, in the module that allocated it.
ngui::look::ControlLook* create_plugin_look() {
  // NOLINTNEXTLINE(cppcoreguidelines-owning-memory)
  return new clearlookslook::details::ClearlooksControlLook();
}

}  // namespace

LIBNGUI_LOOK_PLUGIN(create_plugin_look)
