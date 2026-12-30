// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libaginggorillalook/private/aginggorilla_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace aginggorillalook::details {

namespace gfx = ngui::gfx;

gfx::Color mix(const gfx::Color& from, const gfx::Color& to, float part) {
  return {std::lerp(from.r, to.r, part), std::lerp(from.g, to.g, part),
          std::lerp(from.b, to.b, part), from.a};
}

bool is_light(const gfx::Color& color) {
  constexpr float middle = 0.5F;
  return (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b) > middle;
}

gfx::Color text_on(const gfx::Color& accent) {
  constexpr float bright = 0.78F;
  const float seen =
      (0.3F * accent.r) + (0.59F * accent.g) + (0.11F * accent.b);
  return seen > bright ? black : white;
}

gfx::Color toned(const gfx::Color& color, float factor) {
  const auto tone = [factor](float channel) {
    return std::clamp(channel * factor, 0.0F, 1.0F);
  };
  return {tone(color.r), tone(color.g), tone(color.b), color.a};
}

namespace {

// The two ends of the round buttons, as parts of gold. The straight line
// between them is the nearest to the pixels measured.
constexpr float lighter = 1.055F;
constexpr float darker = 0.59F;

}  // namespace

gfx::Color mark_on(const Theme& theme, const gfx::Color& accent) {
  constexpr float deep = 0.7F;
  return theme.dark ? accent : toned(accent, deep);
}

Face button_face(const Theme& theme) {
  const gfx::Color surface = theme.dark ? hex(0x555555) : border;
  return {.from = surface,
          .to = surface,
          .light = theme.light,
          .shade = theme.shade,
          .has_edge = true};
}

Face hover_face(const Theme& theme) {
  const gfx::Color surface = theme.dark ? hex(0x646464) : hex(0xE6E6E6);
  return {.from = surface,
          .to = surface,
          .light = theme.light,
          .shade = theme.shade,
          .has_edge = true};
}

Face pressed_face(const Theme& theme) {
  const gfx::Color surface = theme.dark ? hex(0x444444) : hex(0xBEBEBE);
  return {.from = surface,
          .to = surface,
          .light = theme.dark ? hex(0x303030) : hex(0x8A8A8A),
          .shade = theme.dark ? hex(0x5A5A5A) : hex(0xE6E6E6),
          .has_edge = true};
}

Face gray_face(const Theme& theme) {
  return plain_face(theme.dark ? hex(0x6E6E6E) : hex(0x8E8E8E));
}

Face plain_face(const gfx::Color& color) {
  return {.from = color, .to = color};
}

Face title_face() {
  return {.from = slate, .to = light_slate, .flow = Flow::stripes};
}

Face accent_face(const gfx::Color& color, Flow flow) {
  return {
      .from = toned(color, lighter), .to = toned(color, darker), .flow = flow};
}

Face frame_face() {
  return {.from = border,
          .to = border,
          .light = border_shade,
          .shade = border,
          .has_edge = true};
}

Face turned(const Face& face) {
  return {.from = face.to,
          .to = face.from,
          .light = face.shade,
          .shade = face.light,
          .has_edge = face.has_edge,
          .flow = face.flow};
}

Theme make_theme(const gfx::Color& paper) {
  if (is_light(paper)) {
    return {.dark = false,
            .paper = paper,
            .ink = black,
            .field = white,
            .gray = hex(0x74726E),
            .rule = border_shade,
            .line = black,
            .slot = hex(0xBEBEBE),
            .light = white,
            .shade = border_shade};
  }
  return {.dark = true,
          .paper = paper,
          .ink = hex(0xE6E6E6),
          .field = hex(0x262626),
          .gray = hex(0x9A9A9A),
          .rule = hex(0x6E6E6E),
          .line = black,
          .slot = hex(0x2A2A2A),
          .light = hex(0x747474),
          .shade = hex(0x3A3A3A)};
}

}  // namespace aginggorillalook::details
