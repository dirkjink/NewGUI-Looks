// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkeramiklook/private/keramik_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

// The rules by which the colors follow from each other. They fit what was
// measured in light and in dark colors: docs/looks/keramik-look.md, "Colors".

namespace keramiklook::details {

namespace gfx = ngui::gfx;

gfx::Color over(const gfx::Color& color, const gfx::Color& under) {
  const float a = color.a;
  return {std::lerp(under.r, color.r, a), std::lerp(under.g, color.g, a),
          std::lerp(under.b, color.b, a), 1};
}

gfx::Color times(const gfx::Color& color, float factor) {
  const auto channel = [factor](float value) {
    return std::clamp(value * factor, 0.0F, 1.0F);
  };
  return {channel(color.r), channel(color.g), channel(color.b), color.a};
}

gfx::Color toned(const Glaze& glaze, const Tone& tone) {
  const auto channel = [&tone](float color, float light) {
    return std::clamp((color * tone.color) + (light * tone.white), 0.0F, 1.0F);
  };
  return {channel(glaze.color.r, glaze.light.r),
          channel(glaze.color.g, glaze.light.g),
          channel(glaze.color.b, glaze.light.b), glaze.color.a};
}

gfx::Color toned(const gfx::Color& color, const Tone& tone) {
  return toned(Glaze{.color = color}, tone);
}

namespace {

// Brightness as the eye sees it.
float seen(const gfx::Color& color) {
  return (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
}

}  // namespace

gfx::Color light_line(const Theme& theme) {
  constexpr float brighter = 1.32F;
  return times(theme.panel, brighter);
}

gfx::Color lower_line(const Theme& theme) {
  constexpr float brighter = 1.195F;
  // so that it can be seen beside white
  constexpr float brightest = 0.906F;
  const gfx::Color color = times(theme.panel, brighter);
  return {std::min(color.r, brightest), std::min(color.g, brightest),
          std::min(color.b, brightest), color.a};
}

gfx::Color edge_color(const Theme& theme) {
  return times(theme.panel, dark_line);
}

gfx::Color disabled_color(const Theme& theme) {
  constexpr float darker = 0.83F;
  return times(theme.panel, darker);
}

Glaze dull(const gfx::Color& color) {
  constexpr float darker = 0.9F;
  constexpr float part = 0.24F;
  constexpr float light = 0.8F;
  const float gray = seen(color);
  const float under = gray * darker;
  const float white = gray * light;
  return {.color = over(gfx::Color{under, under, under, part}, color),
          .light = {white, white, white, 1}};
}

gfx::Color text_on(const gfx::Color& color) {
  constexpr float bright = 0.6F;
  return seen(color) > bright ? hex(0x000000) : hex(0xFFFFFF);
}

}  // namespace keramiklook::details
