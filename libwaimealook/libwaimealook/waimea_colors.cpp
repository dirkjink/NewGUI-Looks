// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwaimealook/private/waimea_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace waimealook::details {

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

namespace {

// A color some steps of 255 away from another.
gfx::Color moved(const gfx::Color& color, int red, int green, int blue) {
  const auto by = [](float channel, int steps) {
    return std::clamp(channel + (static_cast<float>(steps) / 255.0F), 0.0F,
                      1.0F);
  };
  return {by(color.r, red), by(color.g, green), by(color.b, blue), color.a};
}

}  // namespace

gfx::Color mark_on(const Theme& theme, const gfx::Color& accent) {
  return theme.dark ? accent_face(accent).from : accent;
}

Face button_face(const Theme& theme) {
  return theme.dark ? Face{.from = hex(0x5C5C5C), .to = hex(0x383838)}
                    : Face{.from = hex(0xFFFFFF), .to = hex(0xBFBFBF)};
}

Face gray_face(const Theme& theme) {
  return theme.dark ? Face{.from = hex(0x4A4A4A), .to = hex(0x303030)}
                    : Face{.from = hex(0xA0A0A0), .to = hex(0x7F7F7F)};
}

Face plain_face(const gfx::Color& color) {
  return {.from = color, .to = color};
}

Face accent_face(const gfx::Color& color) {
  // the measured differences to the blue
  return {.from = moved(color, 48, 48, 32), .to = moved(color, -16, -16, -48)};
}

Face edge_face(const gfx::Color& color) {
  // the measured differences to the green
  return {.from = moved(color, 32, 40, 32), .to = moved(color, -32, -40, -32)};
}

Face grip_face() { return {.from = hex(0xFFF0A0), .to = hex(0xC0A040)}; }

gfx::Color behind(const gfx::Color& accent) {
  // the measured difference between the desktop and the blue
  return moved(accent, -15, -12, 0);
}

gfx::Color menu_tint(const Theme& theme) {
  // less shows through dark menus, whose light text a bright window behind them
  // would swallow
  constexpr float dark_opacity = 0.8F;
  return theme.dark ? hex(0x202020, dark_opacity)
                    : hex(0xFFFFFF, 1 - see_through);
}

Face title_face(const Theme& theme, const gfx::Color& accent, bool focus) {
  if (focus) {
    return {.from = accent, .to = theme.dark ? hex(0x3C3C3C) : hex(0xDFDFDF)};
  }
  const gfx::Color desktop = behind(accent);
  return {.from = mix(accent, desktop, see_through),
          .to = mix(theme.dark ? hex(0x303030) : hex(0x7F7F7F), desktop,
                    see_through)};
}

Face chosen_face(const gfx::Color& accent) {
  // the light end is darker than Waimea's, so that white text can be read there
  // too
  const gfx::Color desktop = behind(accent);
  return {.from = mix(hex(0x555555), desktop, see_through),
          .to = mix(hex(0x000000), desktop, see_through),
          .level = true};
}

Face turned(const Face& face) {
  return {.from = face.to, .to = face.from, .level = face.level};
}

gfx::Color color_at(const Face& face, float x, float y) {
  const float part = face.level ? 1 - x : ((1 - x) + y) / 2;
  return mix(face.from, face.to, std::clamp(part, 0.0F, 1.0F));
}

Theme make_theme(const gfx::Color& paper) {
  if (is_light(paper)) {
    return {.dark = false,
            .paper = paper,
            .ink = hex(0x000000),
            .field = hex(0xFFFFFF),
            .gray = hex(0x666666),
            .rule = hex(0x9F9F9F),
            .line = hex(0x000000),
            .slot = hex(0xC8C8C8)};
  }
  return {.dark = true,
          .paper = paper,
          .ink = hex(0xF0F0F0),
          .field = hex(0x1A1A1A),
          .gray = hex(0x9A9A9A),
          .rule = hex(0x5A5A5A),
          .line = hex(0x000000),
          .slot = hex(0x1E1E1E)};
}

}  // namespace waimealook::details
