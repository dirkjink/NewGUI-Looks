// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libos2warplook/private/os2_warp_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace os2warplook::details {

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
  // OS/2 has a color of its own for every edge. These rules give the measured
  // ones for its surface, CCCCCC, and go on from there to darker surfaces
  // (docs/looks/os2-warp-look.md, "Surfaces").
  const float mean = mean_of(color);
  constexpr float dark = 0.6275F;
  constexpr float groove = 0.9412F;
  constexpr float light = 1.3F;
  constexpr float least_light = 0.25F;
  const auto gray = [mean](float part) {
    return gfx::Color{mean * part, mean * part, mean * part, 1};
  };
  return {
      .surface = color,
      .light = over(
          white.with_alpha(std::clamp(light * mean, least_light, 1.0F)), color),
      .dark = gray(dark),
      .darkest = black,
      .groove = gray(groove),
      .disabled = over(text_on(color).with_alpha(half), color)};
}

Shades faded(const Shades& shades) {
  const auto with = [&shades](const gfx::Color& color) {
    return over(color.with_alpha(half), shades.surface);
  };
  return {.surface = shades.surface,
          .light = with(shades.light),
          .dark = with(shades.dark),
          .darkest = with(shades.darkest),
          .groove = with(shades.groove),
          .disabled = shades.disabled};
}

gfx::Color tab_color(std::int32_t index, const gfx::Color& surface) {
  constexpr auto colors =
      std::to_array<gfx::Color>({hex(0x55DBFF), hex(0x80DBAA), hex(0x8092FF),
                                 hex(0xD5B6AA), hex(0xFFFFAA), hex(0xAA92AA),
                                 hex(0xFF9255), hex(0xFFDB55), hex(0xFFB6AA)});
  const gfx::Color color =
      colors.at(static_cast<std::size_t>(std::max(index, 0)) % colors.size());
  // light text has to be read on it when the page is dark
  constexpr float tone = 0.35F;
  return mean_of(surface) > half ? color
                                 : over(color.with_alpha(tone), surface);
}

gfx::Color text_on(const gfx::Color& color) {
  // what the eye sees
  constexpr float bright = 0.6F;
  const float seen = (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
  return seen > bright ? black : white;
}

}  // namespace os2warplook::details
