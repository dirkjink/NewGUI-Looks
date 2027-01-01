// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libqtcurvelook/private/qtcurve_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

// The rules by which the colors follow from each other. They fit what was
// measured with other colors, too: docs/looks/qtcurve-look.md, "Shades".

namespace qtcurvelook::details {

namespace gfx = ngui::gfx;

gfx::Color over(const gfx::Color& color, const gfx::Color& under) {
  const float a = color.a;
  return {std::lerp(under.r, color.r, a), std::lerp(under.g, color.g, a),
          std::lerp(under.b, color.b, a), 1};
}

gfx::Color shade(const gfx::Color& color, float factor) {
  const float most = std::max({color.r, color.g, color.b});
  const float least = std::min({color.r, color.g, color.b});
  const float lightness = (most + least) / 2;
  const float range = most - least;
  // how far the channels can be apart at a lightness
  const auto room = [](float light) { return 1 - std::fabs((2 * light) - 1); };
  const float saturation =
      range > 0 && room(lightness) > 0
          ? std::min(range / room(lightness) * factor, 1.0F)
          : 0;
  const float shaded = std::clamp(lightness * factor, 0.0F, 1.0F);
  // the hue stays, so each channel keeps its place between the two ends
  const float spread =
      range > 0 ? saturation * room(shaded) / range : saturation;
  const auto channel = [&](float value) {
    return std::clamp(shaded + ((value - lightness) * spread), 0.0F, 1.0F);
  };
  return {channel(color.r), channel(color.g), channel(color.b), color.a};
}

Face face_of(const gfx::Color& color, float from, float to) {
  return {.start = shade(color, from), .end = shade(color, to)};
}

Skin skin_of(const gfx::Color& color, Tone tone) {
  const gfx::Color line = shade(color, factor::line);
  const gfx::Color light = shade(color, factor::light);
  switch (tone) {
    case Tone::hover:
      return {
          .face = face_of(color, 1.06F, 1.005F), .line = line, .light = light};
    case Tone::pressed:
      return {.face = face_of(color, 0.867F, 0.817F),
              .line = line,
              .light = light.with_alpha(0)};
    case Tone::rest:
      break;
  }
  return {.face = face_of(color, 1.031F, 0.975F), .line = line, .light = light};
}

gfx::Color disabled_color(const Theme& theme) {
  constexpr float dark_text = 0.39F;
  constexpr float light_text = 0.32F;
  return over(theme.text.with_alpha(theme.dark ? light_text : dark_text),
              theme.panel);
}

gfx::Color text_on(const gfx::Color& color) {
  constexpr float bright = 0.6F;
  const float seen = (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
  return seen > bright ? hex(0x000000) : hex(0xFFFFFF);
}

}  // namespace qtcurvelook::details
