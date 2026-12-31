// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgreybirdlook/private/greybird_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace greybirdlook::details {

namespace gfx = ngui::gfx;

gfx::Color text_on(const gfx::Color& accent) {
  // white has 3.4 on the theme's own blue
  constexpr float needed = 2.4F;
  constexpr gfx::Color white = hex(0xFFFFFF);
  return contrast(accent, white) >= needed ? white : hex(0x212121);
}

}  // namespace greybirdlook::details
