// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libriscoslook/private/risc_os_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace riscoslook::details {

namespace gfx = ngui::gfx;

namespace {

constexpr gfx::Color black = hex(0x000000);
constexpr gfx::Color white = hex(0xFFFFFF);

// The mean of a color's channels, 0 to 1.
float mean_of(const gfx::Color& color) {
  return (color.r + color.g + color.b) / 3;
}

gfx::Color part_of(const gfx::Color& color, float part) {
  return {color.r * part, color.g * part, color.b * part, 1};
}

// How much white lies in the light on a surface: on those of RISC OS it is
// white, a dark one would glare
float light_on(const gfx::Color& color) {
  constexpr float strength = 1.4F;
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
  // The Window Manager has fixed grays. These rules give the measured ones for
  // DDDDDD and go on from there to darker surfaces (docs/looks/risc-os-look.md,
  // "Surfaces").
  constexpr float dark = 0.54F;
  constexpr float groove = 0.692F;
  constexpr float sunken = 0.923F;
  constexpr float line = 0.846F;
  constexpr float disabled = 0.42F;
  // what is pressed has to stand out from a dark window too
  constexpr float least_step = 0.06F;
  const float mean = mean_of(color);
  const float most = mean > 0 ? std::max(0.0F, 1 - (least_step / mean)) : 0;
  return {.surface = color,
          .light = over(white.with_alpha(light_on(color)), color),
          .dark = part_of(color, dark),
          .groove = part_of(color, std::min(groove, most)),
          .sunken = part_of(color, std::min(sunken, most)),
          .line = part_of(color, std::min(line, most)),
          .disabled = over(text_on(color).with_alpha(disabled), color)};
}

Shades faded(const Shades& shades) {
  constexpr float half = 0.5F;
  const auto with = [&shades](const gfx::Color& color) {
    return over(color.with_alpha(half), shades.light);
  };
  return {.surface = with(shades.surface),
          .light = shades.light,
          .dark = with(shades.dark),
          .groove = with(shades.groove),
          .sunken = with(shades.sunken),
          .line = with(shades.line),
          .disabled = shades.disabled};
}

Slab slab_of(const gfx::Color& color) {
  // the surface is that of the grain RISC OS has on it, which is a little
  // lighter in the mean than its color
  constexpr float grain = 0.16F;
  constexpr float inner = 0.5F;
  constexpr float inner_dark = 0.82F;
  constexpr float dark = 0.636F;
  constexpr float pressed = 0.9F;
  const float light = light_on(color);
  const auto lit = [&](float part) {
    return over(white.with_alpha(light * part), color);
  };
  return {.face = lit(grain),
          .light = lit(1),
          .inner_light = lit(inner),
          .inner_dark = part_of(color, inner_dark),
          .dark = part_of(color, dark),
          .pressed = part_of(color, pressed)};
}

gfx::Color text_on(const gfx::Color& color) {
  // what the eye sees
  constexpr float bright = 0.6F;
  const float seen = (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
  return seen > bright ? black : white;
}

}  // namespace riscoslook::details
