// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libukuilook/private/ukui_colors.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <algorithm>
#include <cmath>

namespace ukuilook::details {

namespace gfx = ngui::gfx;
using ngui::look::Palette;

gfx::Color veiled(const gfx::Color& color, const Palette& palette, float by) {
  return over(hex(palette.is_dark() ? 0xFFFFFF : 0x000000, by), color);
}

namespace {

// Relative luminance (WCAG 2).
float luminance(const gfx::Color& color) {
  const auto linear = [](float channel) {
    return channel <= 0.04045F ? channel / 12.92F
                               : std::pow((channel + 0.055F) / 1.055F, 2.4F);
  };
  return (0.2126F * linear(color.r)) + (0.7152F * linear(color.g)) +
         (0.0722F * linear(color.b));
}

}  // namespace

float contrast(const gfx::Color& one, const gfx::Color& other) {
  constexpr float flare = 0.05F;
  const float first = luminance(one) + flare;
  const float second = luminance(other) + flare;
  return std::max(first, second) / std::min(first, second);
}

gfx::Color text_on(const gfx::Color& accent) {
  // white has 3.2 on the theme's own blue
  constexpr float needed = 2.4F;
  constexpr gfx::Color white = hex(0xFFFFFF);
  return contrast(accent, white) >= needed ? white : hex(0x212121);
}

}  // namespace ukuilook::details
