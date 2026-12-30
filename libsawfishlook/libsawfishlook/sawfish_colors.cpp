// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsawfishlook/private/sawfish_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace sawfishlook::details {

namespace gfx = ngui::gfx;

gfx::Color shade(const gfx::Color& color, float factor) {
  const auto tone = [factor](float channel) {
    return std::clamp(channel * factor, 0.0F, 1.0F);
  };
  return {tone(color.r), tone(color.g), tone(color.b), color.a};
}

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
  // the light line of the surface
  return theme.dark ? accent_face(accent).high : accent;
}

Face silver_face(const Theme& theme) {
  if (theme.dark) {
    return {.from = hex(0x5A5A5A),
            .middle = hex(0x515151),
            .to = hex(0x363636),
            .high = hex(0x787878)};
  }
  return {.from = hex(0xEAEAEA),
          .middle = hex(0xDADADA),
          .to = hex(0x9D9D9D),
          .high = hex(0xF4F4F4)};
}

Face gray_face(const Theme& theme) {
  if (theme.dark) {
    return {.from = hex(0x707070),
            .middle = hex(0x666666),
            .to = hex(0x4E4E4E),
            .high = hex(0x949494)};
  }
  return {.from = hex(0x949494),
          .middle = hex(0x888888),
          .to = hex(0x6B6B6B),
          .high = hex(0xB6B6B6)};
}

Face accent_face(const gfx::Color& color) {
  // the measured differences to the blue in the middle
  const gfx::Color from = moved(color, 21, 17, 25);
  const gfx::Color to = moved(color, -23, -17, -25);
  return {.from = from,
          .middle = mix(from, to, middle_place),
          .to = to,
          .high = moved(color, 70, 58, 42)};
}

Face held(const Face& face) {
  Face turned = face;
  turned.from = face.to;
  turned.middle = mix(face.to, face.from, middle_place);
  turned.to = face.from;
  // where the light line was there is a dark one
  constexpr float darker = 0.8F;
  turned.high = shade(face.to, darker);
  return turned;
}

gfx::Color color_at(const Face& face, float part) {
  if (part < middle_place) {
    return mix(face.from, face.middle, std::max(part, 0.0F) / middle_place);
  }
  return mix(
      face.middle, face.to,
      std::min((part - middle_place) / (end_place - middle_place), 1.0F));
}

Theme make_theme(const gfx::Color& paper) {
  if (is_light(paper)) {
    return {.dark = false,
            .paper = paper,
            .ink = hex(0x000000),
            .field = hex(0xFFFFFF),
            .gray = hex(0x707070),
            .rule = hex(0x9D9D9D),
            .line = hex(0x333333)};
  }
  return {.dark = true,
          .paper = paper,
          .ink = hex(0xEAEAEA),
          .field = hex(0x1C1C1C),
          .gray = hex(0x9A9A9A),
          .rule = hex(0x5A5A5A),
          .line = hex(0x101010)};
}

}  // namespace sawfishlook::details
