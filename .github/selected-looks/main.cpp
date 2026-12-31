// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

// Registers the looks Fluxbox and ctwm and finds them again, as an
// application does; ctwm needs the library of the look Athena too.

#include <libctwmlook/ctwm_look.hpp>
#include <libfluxboxlook/fluxbox_look.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/look/look_registry.hpp>

#include <iostream>

int main() {
  ngui::look::LookRegistry registry;
  if (!fluxboxlook::register_fluxbox_look(registry).has_value() ||
      !ctwmlook::register_ctwm_look(registry).has_value()) {
    std::cerr << "a look was not registered\n";
    return 1;
  }
  for (const auto id : {fluxboxlook::fluxbox_look_id, ctwmlook::ctwm_look_id}) {
    const auto look = registry.find(id, ngui::gfx::extension::Caps{});
    if (!look.has_value()) {
      std::cerr << id << ": not found\n";
      return 1;
    }
    std::cout << (*look)->info().display_name << "\n";
  }
  return 0;
}
