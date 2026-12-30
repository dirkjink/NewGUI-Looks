// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libescolook/private/esco_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace escolook::details {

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
  return is_light(accent) ? hex(0x000000) : hex(0xFFFFFF);
}

gfx::Color toned(const gfx::Color& color, float factor) {
  // the lightness and the saturation, each times the factor; the hue stays
  const float most = std::max({color.r, color.g, color.b});
  const float least = std::min({color.r, color.g, color.b});
  constexpr float half = 0.5F;
  const float lightness = (most + least) / 2;
  const float range = most - least;
  const float room = lightness <= half ? most + least : 2 - most - least;
  const float saturation = room > 0 ? range / room : 0;
  const float light = std::clamp(lightness * factor, 0.0F, 1.0F);
  const float strong = std::clamp(saturation * factor, 0.0F, 1.0F);
  const float reach = strong * std::min(light, 1 - light);
  const auto tone = [&](float channel) {
    const float place = range > 0 ? (channel - least) / range : half;
    return std::clamp(light - reach + (2 * reach * place), 0.0F, 1.0F);
  };
  return {tone(color.r), tone(color.g), tone(color.b), color.a};
}

namespace {

// How much lighter and darker the lines of a window's frame are, and the first
// and the last row of its title bar.
constexpr float lighter = 1.3F;
constexpr float darker = 0.7F;

}  // namespace

gfx::Color mark_on(const Theme& theme, const gfx::Color& accent) {
  return theme.dark ? toned(accent, lighter) : accent;
}

Face button_face(const Theme& theme) {
  return {.from = theme.paper,
          .to = theme.paper,
          .light = theme.light,
          .shade = theme.shade,
          .has_edge = true};
}

Face hover_face(const Theme& theme) {
  const gfx::Color surface = theme.dark ? hex(0x484848) : hex(0xEEEBE7);
  return {.from = surface,
          .to = surface,
          .light = theme.light,
          .shade = theme.shade,
          .has_edge = true};
}

Face pressed_face(const Theme& theme) {
  const gfx::Color surface = theme.dark ? hex(0x303030) : hex(0xC4C2BD);
  return {.from = surface,
          .to = surface,
          .light = theme.dark ? hex(0x212121) : hex(0x8C8982),
          .shade = theme.dark ? hex(0x3E3E3E) : hex(0xFBFBFA),
          .has_edge = true};
}

Face gray_face(const Theme& theme) {
  return theme.dark ? plain_face(hex(0x5C5C5C)) : plain_face(hex(0x9E9A91));
}

Face plain_face(const gfx::Color& color) {
  return {.from = color, .to = color};
}

Face accent_face(const gfx::Color& color) {
  return {.from = toned(color, lighter), .to = toned(color, darker)};
}

Face frame_face(const gfx::Color& color) {
  return {.from = color,
          .to = color,
          .light = toned(color, lighter),
          .shade = toned(color, darker),
          .has_edge = true};
}

Face turned(const Face& face) {
  return {.from = face.to,
          .to = face.from,
          .light = face.shade,
          .shade = face.light,
          .has_edge = face.has_edge};
}

Theme make_theme(const gfx::Color& paper) {
  if (is_light(paper)) {
    return {.dark = false,
            .paper = paper,
            .ink = black,
            .field = white,
            .gray = hex(0x7A766E),
            .rule = hex(0x9E9A91),
            .line = black,
            .slot = hex(0xC4C2BD),
            .light = white,
            .shade = hex(0xAFA699)};
  }
  return {.dark = true,
          .paper = paper,
          .ink = hex(0xE6E6E6),
          .field = hex(0x262626),
          .gray = hex(0x8E8E8E),
          .rule = hex(0x5C5C5C),
          .line = black,
          .slot = hex(0x2A2A2A),
          .light = hex(0x5D5D5D),
          .shade = hex(0x323232)};
}

}  // namespace escolook::details
