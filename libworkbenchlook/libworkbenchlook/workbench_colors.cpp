// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libworkbenchlook/private/workbench_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace workbenchlook::details {

namespace gfx = ngui::gfx;

namespace {

constexpr gfx::Color black = hex(0x000000);
constexpr gfx::Color white = hex(0xFFFFFF);

// The mean of a color's channels, 0 to 1.
float mean_of(const gfx::Color& color) {
  return (color.r + color.g + color.b) / 3;
}

// How much white lies in the light on a surface: on those of Workbench it is
// white, a dark one would glare
float light_on(const gfx::Color& color) {
  constexpr float strength = 2;
  constexpr float least = 0.25F;
  return std::clamp(strength * mean_of(color), least, 1.0F);
}

}  // namespace

gfx::Color over(const gfx::Color& color, const gfx::Color& under) {
  const float a = color.a;
  return {std::lerp(under.r, color.r, a), std::lerp(under.g, color.g, a),
          std::lerp(under.b, color.b, a), 1};
}

Shades shades_of(const gfx::Color& color) {
  // Workbench has four colors, and mixes them with every other pixel. These
  // rules give the measured ones for AAAAAA and go on from there to darker
  // surfaces (docs/looks/workbench-look.md, "Surfaces").
  constexpr float half = 0.5F;
  constexpr float disabled = 0.6F;
  const gfx::Color text = text_on(color);
  return {.surface = color,
          .light = over(white.with_alpha(light_on(color)), color),
          .dark = black,
          .trough = over(black.with_alpha(half), color),
          .pressed = text == black ? own_accent : own_dark_accent,
          .disabled = over(text.with_alpha(disabled), color)};
}

Shades faded(const Shades& shades) {
  // every fourth pixel is black
  constexpr float part = 0.25F;
  const auto with = [&shades](const gfx::Color& color) {
    return over(shades.dark.with_alpha(part), color);
  };
  return {.surface = with(shades.surface),
          .light = with(shades.light),
          .dark = shades.dark,
          .trough = with(shades.trough),
          .pressed = with(shades.pressed),
          .disabled = shades.disabled};
}

gfx::Color text_on(const gfx::Color& color) {
  // what the eye sees; black stands out as well as white from this one
  constexpr float bright = 0.46F;
  const float seen = (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
  return seen > bright ? black : white;
}

}  // namespace workbenchlook::details
