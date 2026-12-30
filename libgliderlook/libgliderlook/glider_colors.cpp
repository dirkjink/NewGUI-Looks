// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgliderlook/private/glider_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace gliderlook::details {

namespace gfx = ngui::gfx;

gfx::Color mix(const gfx::Color& from, const gfx::Color& to, float part) {
  return {std::lerp(from.r, to.r, part), std::lerp(from.g, to.g, part),
          std::lerp(from.b, to.b, part), from.a};
}

gfx::Color shade(const gfx::Color& color, float factor) {
  // In the model of hue, lightness and saturation the hue stays, so each
  // channel keeps its place between the smallest and the largest one: these
  // two are all there is to compute.
  const float least = std::min({color.r, color.g, color.b});
  const float most = std::max({color.r, color.g, color.b});
  const float lightness = (least + most) / 2;
  const float range = most - least;
  const float room = 1 - std::fabs((2 * lightness) - 1);
  const float saturation = room > 0 ? std::min(range / room, 1.0F) : 0;

  const float shaded = std::clamp(lightness * factor, 0.0F, 1.0F);
  const float strong = std::clamp(saturation * factor, 0.0F, 1.0F);
  const float half = strong * (1 - std::fabs((2 * shaded) - 1)) / 2;
  const auto channel = [&](float value) {
    const float place = range > 0 ? (value - least) / range : 0;
    return std::clamp(std::lerp(shaded - half, shaded + half, place), 0.0F,
                      1.0F);
  };
  return {channel(color.r), channel(color.g), channel(color.b), color.a};
}

float brightness(const gfx::Color& color) {
  return (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
}

bool is_light(const gfx::Color& color) {
  constexpr float middle = 0.5F;
  return brightness(color) > middle;
}

gfx::Color text_on(const gfx::Color& accent) {
  constexpr float bright = 0.65F;
  return brightness(accent) > bright ? black : white;
}

Face plain_face(const gfx::Color& edges, const gfx::Color& color, bool sunken) {
  // the factors of GTK for the edges; the line between is their middle
  constexpr float lighter = 1.2F;
  constexpr float darker = 0.667F;
  constexpr float half = 0.5F;
  const gfx::Color light = shade(edges, lighter);
  const gfx::Color dark = shade(edges, darker);
  return {.upper = color,
          .lower = color,
          .light = light,
          .dark = dark,
          .line = mix(light, dark, half),
          .sunken = sunken};
}

Face shaded_face(const gfx::Color& color, bool sunken) {
  constexpr float first = 1.05F;
  constexpr float last = 0.95F;
  Face face = plain_face(color, color, sunken);
  face.upper = shade(color, first);
  face.lower = shade(color, last);
  return face;
}

Face button_face(const Theme& theme, State state) {
  switch (state) {
    case State::hover:
      return shaded_face(theme.hover);
    case State::pressed:
      return shaded_face(theme.pressed, true);
    case State::off_on:
      return shaded_face(theme.paper, true);
    case State::rest:
    case State::off:
      break;
  }
  return shaded_face(theme.paper);
}

Face knob_face(const Theme& theme, State state) {
  const bool hovered = state == State::hover || state == State::pressed;
  return shaded_face(hovered ? theme.hover : theme.paper);
}

Face tab_face(const Theme& theme, bool chosen) {
  const gfx::Color color = chosen ? theme.paper : theme.pressed;
  return plain_face(color, color, false);
}

Face lane_face(const Theme& theme, bool disabled) {
  return plain_face(theme.paper, disabled ? theme.paper : theme.pressed, true);
}

Face field_face(const Theme& theme, bool disabled) {
  return plain_face(theme.paper, disabled ? theme.gray_field : theme.field,
                    true);
}

FrameColors frame_colors(const Theme& theme) {
  // the factors are those of the original
  constexpr float light = 1.56F;
  constexpr float first = 1.1F;
  constexpr float last = 0.7F;
  constexpr float corner = 0.45F;
  constexpr float corner_below = 0.65F;
  constexpr float half = 0.5F;
  return {.light = shade(theme.accent, light),
          .shade = shade(theme.accent, last),
          .upper = shade(theme.accent, first),
          .lower = shade(theme.accent, last),
          .side = mix(theme.paper, theme.accent, half),
          .corner = shade(theme.accent, corner),
          .corner_below = shade(theme.accent, corner_below)};
}

Theme make_theme(const gfx::Color& paper, const gfx::Color& accent) {
  if (is_light(paper)) {
    return {.dark = false,
            .accent = accent,
            .paper = paper,
            .hover = hex(0xF2F0EB),
            .pressed = hex(0xBAB5AB),
            .ink = black,
            .gray = hex(0x565248),
            .field = white,
            .gray_field = hex(0xDEDCD7)};
  }
  return {.dark = true,
          .accent = accent,
          .paper = paper,
          .hover = hex(0x484848),
          .pressed = hex(0x303030),
          .ink = hex(0xE6E6E6),
          .gray = hex(0x8C8C8C),
          .field = hex(0x262626),
          .gray_field = hex(0x303030)};
}

}  // namespace gliderlook::details
