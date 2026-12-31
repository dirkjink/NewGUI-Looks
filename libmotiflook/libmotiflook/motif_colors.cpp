// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmotiflook/private/motif_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace motiflook::details {

namespace gfx = ngui::gfx;

namespace {

// How bright Motif takes a color for, 0 to 1: mostly the mean of its channels.
float brightness_of(const gfx::Color& color) {
  const float mean = (color.r + color.g + color.b) / 3;
  const float seen = (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
  return (0.75F * mean) + (0.25F * seen);
}

gfx::Color scaled(const gfx::Color& color, float factor) {
  return {color.r * factor, color.g * factor, color.b * factor, color.a};
}

}  // namespace

gfx::Color over(const gfx::Color& color, const gfx::Color& under) {
  const float a = color.a;
  return {std::lerp(under.r, color.r, a), std::lerp(under.g, color.g, a),
          std::lerp(under.b, color.b, a), 1};
}

Shades shades_of(const gfx::Color& color) {
  // Straight lines through the factors measured for the five colors of CDE's
  // default palette (docs/looks/motif-look.md): how far the light is from the
  // color to white, what is left of the color in the shade and when pressed.
  const float brightness = brightness_of(color);
  const float light = 0.498F + (0.103F * brightness);
  const float dark = 0.385F + (0.217F * brightness);
  constexpr float select = 0.85F;
  constexpr gfx::Color white = hex(0xFFFFFF);
  return {.surface = color,
          .light = over(white.with_alpha(light), color),
          .dark = scaled(color, dark),
          .select = scaled(color, select)};
}

gfx::Color text_on(const gfx::Color& color) {
  // between the orange of the title bar (0.69), with white text, and the beige
  // of windows (0.71), with black
  constexpr float bright = 0.7F;
  return brightness_of(color) > bright ? hex(0x000000) : hex(0xFFFFFF);
}

}  // namespace motiflook::details
