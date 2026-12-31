// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboxygenlook/private/oxygen_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace oxygenlook::details {

namespace gfx = ngui::gfx;

gfx::Color text_on(const gfx::Color& accent, bool dark) {
  // white has 2.5 on the theme's own blue, its dark text 7.3 on the orange
  constexpr float needed = 2.4F;
  constexpr gfx::Color white = hex(0xFFFFFF);
  constexpr gfx::Color black = hex(0x262423);
  const gfx::Color& usual = dark ? black : white;
  const gfx::Color& other = dark ? white : black;
  return contrast(accent, usual) >= needed ? usual : other;
}

}  // namespace oxygenlook::details
