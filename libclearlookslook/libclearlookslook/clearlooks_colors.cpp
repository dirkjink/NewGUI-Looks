// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libclearlookslook/private/clearlooks_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace clearlookslook::details {

namespace gfx = ngui::gfx;

gfx::Color text_on(const gfx::Color& accent) {
  if (accent == blue) {
    // it has 2.4 on the blue, less than the dark text would
    return hex(0xFFFFFF);
  }
  constexpr gfx::Color dark = hex(0x1A1A1A);
  constexpr gfx::Color white = hex(0xFFFFFF);
  return contrast(accent, dark) >= contrast(accent, white) ? dark : white;
}

}  // namespace clearlookslook::details
