// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmaterialook/private/materia_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace materialook::details {

namespace gfx = ngui::gfx;

gfx::Color legible_on(const gfx::Color& wanted, const gfx::Color& ground) {
  constexpr float needed = 2.4F;
  if (contrast(wanted, ground) >= needed) {
    return wanted;
  }
  constexpr gfx::Color white = hex(0xFFFFFF);
  constexpr gfx::Color dark = hex(0x121212);
  return contrast(white, ground) > contrast(dark, ground) ? white : dark;
}

gfx::Color text_on(const gfx::Color& accent) {
  return legible_on(hex(0xFFFFFF), accent);
}

}  // namespace materialook::details
