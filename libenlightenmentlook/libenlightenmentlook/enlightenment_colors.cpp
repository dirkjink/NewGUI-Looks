// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenmentlook/private/enlightenment_colors.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <algorithm>
#include <cmath>

namespace enlightenmentlook::details {

namespace gfx = ngui::gfx;
using ngui::look::Palette;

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

gfx::Color text_on(const Palette& palette, const gfx::Color& accent) {
  // the theme's own pairs have 2.7 and 2.9
  constexpr float needed = 2.3F;
  const gfx::Color strong = strong_text.for_palette(palette);
  return contrast(accent, strong) >= needed ? strong : hex(0x202020);
}

}  // namespace enlightenmentlook::details
