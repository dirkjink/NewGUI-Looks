// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsmokeylook/private/smokey_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace smokeylook::details {

namespace gfx = ngui::gfx;

gfx::Color mix(const gfx::Color& from, const gfx::Color& to, float part) {
  return {std::lerp(from.r, to.r, part), std::lerp(from.g, to.g, part),
          std::lerp(from.b, to.b, part), from.a};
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

gfx::Color tinted(const gfx::Color& original, const gfx::Color& accent) {
  if (accent == smoke) {
    return original;
  }
  const float wanted = brightness(original);
  const float given = brightness(accent);
  // towards white or black, as far as it takes
  const gfx::Color tone = accent.with_alpha(original.a);
  if (wanted >= given) {
    return given < 1 ? mix(tone, white, (wanted - given) / (1 - given)) : tone;
  }
  return mix(tone, black, 1 - (wanted / given));
}

namespace {

using Colors = std::array<std::uint32_t, Face::count>;
using Offsets = std::array<float, Face::count>;

// How bright the surfaces are when windows are dark, as parts of the original's
constexpr float dark_gray = 0.36F;
constexpr float dark_blue = 0.52F;

gfx::Color dimmed(const gfx::Color& color, float part) {
  return mix(black.with_alpha(color.a), color, part);
}

std::array<gfx::Color, Face::count> grays(const Theme& theme,
                                          const Colors& colors) {
  std::array<gfx::Color, Face::count> made{};
  for (std::size_t i = 0; i < made.size(); i++) {
    const gfx::Color color = hex(colors.at(i));
    made.at(i) = theme.dark ? dimmed(color, dark_gray) : color;
  }
  return made;
}

std::array<gfx::Color, Face::count> blues(const Theme& theme,
                                          const Colors& colors) {
  std::array<gfx::Color, Face::count> made{};
  for (std::size_t i = 0; i < made.size(); i++) {
    const gfx::Color color = tinted(hex(colors.at(i)), theme.accent);
    made.at(i) = theme.dark ? dimmed(color, dark_blue) : color;
  }
  return made;
}

gfx::Color gray_line(const Theme& theme) {
  return hex(theme.dark ? 0x77777B : 0x98989B);
}

gfx::Color blue_line(const Theme& theme) {
  return tinted(hex(theme.dark ? 0x9C9CB6 : 0x5F5E76), theme.accent);
}

constexpr Offsets even{0, 0.33F, 0.67F, 1};

}  // namespace

// The colors are those of rows or columns of the original's surfaces, at the
// places where their change gets faster or slower.

Face button_face(const Theme& theme) {
  return {.line = gray_line(theme),
          .colors = grays(theme, {0xDCDCDC, 0xD8D8D8, 0xD8D8D8, 0xCFCFCF}),
          .offsets = {0, 0.2F, 0.63F, 1},
          .glow = theme.dark ? 0.06F : 0.23F,
          .dusk = 0.02F,
          .stripes = true};
}

Face hover_face(const Theme& theme) {
  return {.line = blue_line(theme),
          .colors = blues(theme, {0xC9CAD2, 0xC5C6CF, 0xC0C1CC, 0xA2A4B8}),
          .offsets = {0, 0.2F, 0.58F, 1},
          .glow = theme.dark ? 0.08F : 0.27F,
          .dusk = 0.08F,
          .stripes = true};
}

Face pressed_face(const Theme& theme) {
  return {.line = blue_line(theme),
          .colors = blues(theme, {0xA3A6B9, 0xAAACBD, 0xA9ABBC, 0x9EA0B5}),
          .offsets = {0, 0.3F, 0.65F, 1},
          .glow = theme.dark ? 0.0F : -0.22F,
          .dusk = 0,
          .stripes = true};
}

Face knob_face(const Theme& theme) {
  return {.line = blue_line(theme),
          .colors = blues(theme, {0xC8C9D1, 0xBABBC7, 0xA6A8BA, 0x9598B0}),
          .offsets = even,
          .flow = Flow::corner};
}

Face gray_knob_face(const Theme& theme) {
  return {.line = gray_line(theme),
          .colors = grays(theme, {0xE2E2E2, 0xDCDCDC, 0xD6D6D6, 0xCFCFCF}),
          .offsets = even,
          .flow = Flow::corner};
}

Face lane_face(const Theme& theme, Flow flow) {
  return {.line = gray_line(theme),
          .colors = grays(theme, {0xE0E0E0, 0xDCDCDC, 0xD6D6D6, 0xD1D1D1}),
          .offsets = even,
          .flow = flow};
}

Face tab_face(const Theme& theme, bool chosen) {
  if (chosen) {
    return {.line = blue_line(theme),
            .colors = blues(theme, {0xAFB1BF, 0xA5A7B7, 0x8A8DA5, 0x999CAF}),
            .offsets = {0, 0.25F, 0.9F, 1},
            .flow = Flow::right,
            .stripes = true};
  }
  return {.line = gray_line(theme),
          .colors = grays(theme, {0xE2E2E2, 0xDBDBDB, 0xD4D4D4, 0xCCCCCC}),
          .offsets = even,
          .flow = Flow::right,
          .stripes = true};
}

Face plain_face(const gfx::Color& color, const gfx::Color& line) {
  return {
      .line = line, .colors = {color, color, color, color}, .offsets = even};
}

gfx::Color frame_line(const Theme& theme) {
  return tinted(hex(theme.dark ? 0x3A3B47 : 0x686E83), theme.accent);
}

TitleFaces title_faces(const Theme& theme) {
  return {.upper = {.line = frame_line(theme),
                    .colors =
                        blues(theme, {0xDADCE4, 0xB4B9C9, 0x797E8F, 0x5B6073}),
                    .offsets = {0, 0.5F, 0.83F, 1}},
          .lower = {
              .line = frame_line(theme),
              .colors = blues(theme, {0x5F6578, 0x737A8F, 0x8890A9, 0x8890A9}),
              .offsets = {0, 0.44F, 0.89F, 1}}};
}

gfx::Color mark_color(const Theme& theme) {
  return tinted(hex(0xE6E9EF), theme.accent);
}

Theme make_theme(const gfx::Color& paper, const gfx::Color& accent) {
  if (is_light(paper)) {
    return {.dark = false,
            .accent = accent,
            .paper = paper,
            .stripe = hex(0xDBDCE0),
            .ink = black,
            .gray = hex(0x757575),
            .field = white,
            .gray_field = hex(0xCED0D7),
            .light = white,
            .soft = hex(0xDCDAD5),
            .shade = hex(0x9E9A91),
            .edge = black,
            .shadow = hex(0xB7B7B7)};
  }
  return {.dark = true,
          .accent = accent,
          .paper = paper,
          .stripe = hex(0x35363A),
          .ink = hex(0xE8E8EA),
          .gray = hex(0x9A9A9E),
          .field = hex(0x26272A),
          .gray_field = hex(0x36373C),
          .light = hex(0x5C5D62),
          .soft = hex(0x46474B),
          .shade = hex(0x5A5B5F),
          .edge = hex(0x17181A),
          .shadow = hex(0x2A2B2E)};
}

}  // namespace smokeylook::details
