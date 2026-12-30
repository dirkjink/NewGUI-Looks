// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboroboruslook/private/oroborus_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace oroboruslook::details {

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
  // the lightest color of the surface
  return theme.dark ? accent_face(accent).high : accent;
}

Face silver_face(const Theme& theme) {
  if (theme.dark) {
    return {.from = hex(0x505050),
            .high = hex(0x606060),
            .low = hex(0x606060),
            .to = hex(0x2E2E2E)};
  }
  return {.from = hex(0xE5E5E5),
          .high = hex(0xFDFDFD),
          .low = hex(0xFDFDFD),
          .to = hex(0x929292)};
}

Face disk_face(const Theme& theme) {
  constexpr float light_end = 0.4F;
  constexpr float dark_start = 0.72F;
  if (theme.dark) {
    return {.from = hex(0x7A7A7A),
            .high = hex(0x707070),
            .low = hex(0x5A5A5A),
            .to = hex(0x303030),
            .high_place = light_end,
            .low_place = dark_start};
  }
  return {.from = hex(0xF6F6F6),
          .high = hex(0xEAEAEA),
          .low = hex(0xC0C0C0),
          .to = hex(0x6C6C6C),
          .high_place = light_end,
          .low_place = dark_start};
}

namespace {

// Where the surface behind a title is lightest, and where its dark part begins.
constexpr float title_high = 0.1F;
constexpr float title_low = 0.3F;

}  // namespace

Face gray_face(const Theme& theme) {
  if (theme.dark) {
    return {.from = hex(0x3A3A3A),
            .high = hex(0x4A4A4A),
            .low = hex(0x3C3C3C),
            .to = hex(0x1C1C1C),
            .high_place = title_high,
            .low_place = title_low};
  }
  return {.from = hex(0x808080),
          .high = hex(0x9C9C9C),
          .low = hex(0x7C7C7C),
          .to = hex(0x424242),
          .high_place = title_high,
          .low_place = title_low};
}

Face plain_face(const gfx::Color& color) {
  return {.from = color, .high = color, .low = color, .to = color};
}

Face edge_face(const Theme& theme) {
  constexpr float middle = 0.5F;
  if (theme.dark) {
    return {.from = hex(0x5A5A5A),
            .high = hex(0x464646),
            .low = hex(0x464646),
            .to = hex(0x2E2E2E),
            .high_place = middle,
            .low_place = middle};
  }
  return {.from = hex(0xF0F0F0),
          .high = hex(0xD7D7D7),
          .low = hex(0xD7D7D7),
          .to = hex(0x919191),
          .high_place = middle,
          .low_place = middle};
}

Face accent_face(const gfx::Color& color) {
  // the measured differences to the blue
  return {.from = moved(color, 10, 17, 20),
          .high = moved(color, 35, 41, 51),
          .low = moved(color, 9, 7, 9),
          .to = moved(color, -46, -54, -54),
          .high_place = title_high,
          .low_place = title_low};
}

Face pressed_face(const gfx::Color& color) {
  // the measured shades of the blue
  constexpr float dark = 0.53F;
  constexpr float light = 0.53F;
  constexpr float less_light = 0.33F;
  return {.from = shade(color, dark),
          .high = color,
          .low = mix(color, hex(0xFFFFFF), less_light),
          .to = mix(color, hex(0xFFFFFF), light),
          .high_place = 0.5F,
          .low_place = 0.75F};
}

Face turned(const Face& face) {
  return {.from = face.to,
          .high = face.low,
          .low = face.high,
          .to = face.from,
          .high_place = 1 - face.low_place,
          .low_place = 1 - face.high_place,
          .level = face.level};
}

gfx::Color color_at(const Face& face, float part) {
  if (part < face.high_place) {
    return mix(face.from, face.high, std::max(part, 0.0F) / face.high_place);
  }
  if (part < face.low_place) {
    return mix(face.high, face.low,
               (part - face.high_place) / (face.low_place - face.high_place));
  }
  return mix(face.low, face.to,
             std::min((part - face.low_place) / (1 - face.low_place), 1.0F));
}

Theme make_theme(const gfx::Color& paper) {
  if (is_light(paper)) {
    return {.dark = false,
            .paper = paper,
            .ink = hex(0x000000),
            .field = hex(0xFFFFFF),
            .gray = hex(0x7A7A7A),
            .rule = hex(0x9F9F9F),
            .line = hex(0x000000),
            .slot = hex(0xD7D7D7)};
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

}  // namespace oroboruslook::details
