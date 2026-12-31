// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowsclassiclook/private/windows_classic_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace windowsclassiclook::details {

namespace gfx = ngui::gfx;

namespace {

constexpr gfx::Color black = hex(0x000000);
constexpr gfx::Color white = hex(0xFFFFFF);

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
  // Windows has a color of its own for every edge. These rules give the
  // measured ones for its surface, D4D0C8, and go on from there to the darker
  // surfaces it had no scheme for (docs/looks/windows-classic-look.md,
  // "Surfaces").
  const float mean = mean_of(color);
  constexpr float dark = 0.6174F;
  constexpr float darkest = 0.3087F;
  constexpr float light = 1.3F;
  constexpr float least_light = 0.25F;
  constexpr float half = 0.5F;
  const auto gray = [mean](float part) {
    return gfx::Color{mean * part, mean * part, mean * part, 1};
  };
  Shades shades{
      .surface = color,
      .light = over(
          white.with_alpha(std::clamp(light * mean, least_light, 1.0F)), color),
      .dark = gray(dark),
      .darkest = gray(darkest)};
  shades.groove = over(shades.light.with_alpha(half), color);
  if (mean > half) {
    shades.disabled = shades.dark;
    shades.emboss = shades.light;
  } else {
    // the dark edge could not be read on a dark surface
    constexpr float readable = 0.4F;
    shades.disabled = over(white.with_alpha(readable), color);
    shades.emboss = shades.darkest;
  }
  return shades;
}

gfx::Color caption_end(const gfx::Color& color) {
  if (color == own_accent) {
    return hex(0xA6CAF0);
  }
  if (color == inactive_caption) {
    return hex(0xC0C0C0);
  }
  constexpr float way = 0.6F;
  return over(white.with_alpha(way), color);
}

gfx::Color text_on(const gfx::Color& color) {
  // what the eye sees
  constexpr float bright = 0.6F;
  const float seen = (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
  return seen > bright ? black : white;
}

}  // namespace windowsclassiclook::details
