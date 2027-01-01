// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libopenlooklook/private/open_look_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace openlooklook::details {

namespace gfx = ngui::gfx;

namespace {

constexpr gfx::Color black = hex(0x000000);
constexpr gfx::Color white = hex(0xFFFFFF);
constexpr float half = 0.5F;

// The mean of a color's channels, 0 to 1.
float mean_of(const gfx::Color& color) {
  return (color.r + color.g + color.b) / 3;
}

}  // namespace

gfx::Color over(const gfx::Color& color, const gfx::Color& under) {
  const float a = color.a;
  return {std::lerp(under.r, color.r, a), std::lerp(under.g, color.g, a),
          std::lerp(under.b, color.b, a), 1};
}

Shades shades_of(const gfx::Color& color) {
  // The toolkit derives the colors of its edges from the window's, which the
  // user chooses. These rules give the measured ones for CCCCCC and go on from
  // there to darker surfaces (docs/looks/open-look-look.md, "Surfaces").
  const float mean = mean_of(color);
  constexpr float dark = 0.5F;
  constexpr float groove = 0.897F;
  constexpr float light = 0.98F;
  constexpr float least_light = 0.25F;
  // what is pressed has to stand out from a dark window too
  constexpr float least_step = 0.06F;
  const float sunken =
      mean > 0 ? std::clamp(1 - (least_step / mean), 0.0F, groove) : 0;
  const auto part_of = [&color](float part) {
    return gfx::Color{color.r * part, color.g * part, color.b * part, 1};
  };
  // carved into a dark surface, a dark triangle could not be seen
  const bool bright = mean > half;
  const gfx::Color pale = over(white.with_alpha(half), color);
  return {
      .surface = color,
      .light = over(
          white.with_alpha(std::clamp(light * mean, least_light, 1.0F)), color),
      .dark = part_of(dark),
      .groove = part_of(sunken),
      .disabled = over(text_on(color).with_alpha(half), color),
      .sign = bright ? part_of(dark) : pale,
      .carving = bright ? part_of(sunken) : pale};
}

Shades faded(const Shades& shades) {
  const auto with = [&shades](const gfx::Color& color) {
    return over(color.with_alpha(half), shades.surface);
  };
  return {.surface = shades.surface,
          .light = with(shades.light),
          .dark = with(shades.dark),
          .groove = with(shades.groove),
          .disabled = shades.disabled,
          .sign = with(shades.sign),
          .carving = with(shades.carving)};
}

gfx::Color text_on(const gfx::Color& color) {
  // what the eye sees
  constexpr float bright = 0.6F;
  const float seen = (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
  return seen > bright ? black : white;
}

}  // namespace openlooklook::details
