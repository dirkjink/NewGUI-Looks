// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboceandreamlook/private/ocean_dream_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>
#include <cstdint>

namespace oceandreamlook::details {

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
  constexpr gfx::Color pale = hex(0xF5F5F5);
  return brightness(accent) > bright ? black : pale;
}

namespace {

// The faces of a control in a table: line, color, light and dark edge.
constexpr Face raised(std::uint32_t line, std::uint32_t color,
                      std::uint32_t light, std::uint32_t shade) {
  return {.line = hex(line),
          .color = hex(color),
          .light = hex(light),
          .shade = hex(shade)};
}

constexpr Face sunken(std::uint32_t line, std::uint32_t color,
                      std::uint32_t light, std::uint32_t shade) {
  Face face = raised(line, color, light, shade);
  face.sunken = true;
  return face;
}

}  // namespace

// All colors are those of the original; the dark ones are what its engine makes
// of a dark theme.

Face button_face(const Theme& theme, State state) {
  switch (state) {
    case State::hover:
      return theme.dark ? raised(0x1F1F1E, 0x62625C, 0x818176, 0x474742)
                        : raised(0x5B5B50, 0xFFFFF0, 0xFFFFFF, 0xCACAB7);
    case State::pressed:
      return theme.dark ? sunken(0x1F1F1E, 0x34342F, 0x44443C, 0x474742)
                        : sunken(0x5B5B50, 0xCCCCC0, 0xFFFFFF, 0xCACAB7);
    case State::off:
      return theme.dark ? raised(0x1F1F1E, 0x454545, 0x5A5A5A, 0x474742)
                        : raised(0x5B5B50, 0xD6D6D6, 0xFFFFFF, 0xCACAB7);
    case State::off_on:
      return theme.dark ? sunken(0x1F1F1E, 0x454545, 0x5A5A5A, 0x474742)
                        : sunken(0x5B5B50, 0xD6D6D6, 0xFFFFFF, 0xCACAB7);
    case State::rest:
      break;
  }
  return theme.dark ? raised(0x1F1F1E, 0x50504A, 0x69695F, 0x474742)
                    : raised(0x5B5B50, 0xDDDDD0, 0xFFFFFF, 0xCACAB7);
}

Face knob_face(const Theme& theme, State state) {
  switch (state) {
    case State::hover:
    case State::pressed:
      return theme.dark ? raised(0x171716, 0x50504A, 0x69695F, 0x373734)
                        : raised(0x676751, 0xDDDDD0, 0xFFFFFF, 0xA2A28A);
    case State::off:
    case State::off_on:
      return theme.dark ? raised(0x171716, 0x454545, 0x5A5A5A, 0x303030)
                        : raised(0x676751, 0xD6D6D6, 0xFFFFFF, 0x969696);
    case State::rest:
      break;
  }
  Face face = theme.dark ? raised(0x171716, 0, 0x4F4F48, 0x292927)
                         : raised(0x676751, 0, 0xFFFFFF, 0xB5B58F);
  face.color = theme.paper;
  return face;
}

Face stepper_face(const Theme& theme, State state) {
  switch (state) {
    case State::hover:
      return theme.dark ? raised(0x272725, 0x50504A, 0x69695F, 0x353532)
                        : raised(0xADAD86, 0xDDDDD0, 0xFFFFFF, 0xDCDCC3);
    case State::pressed:
      return theme.dark ? sunken(0x272725, 0x34342F, 0x44443C, 0x353532)
                        : sunken(0xADAD86, 0xCCCCC0, 0xFFFFFF, 0xDCDCC3);
    default:
      break;
  }
  return {.line = theme.line,
          .color = theme.paper,
          .light = theme.light,
          .shade = theme.shade};
}

Face mark_face(const Theme& theme, State state) {
  switch (state) {
    case State::hover:
      return theme.dark ? raised(0, 0x62625C, 0x818176, 0x444441)
                        : raised(0, 0xFFFFF0, 0xFFFFFF, 0xE7E774);
    case State::pressed:
      return theme.dark ? sunken(0, 0x50504A, 0x69695F, 0x373734)
                        : sunken(0, 0xDDDDD0, 0xFFFFFF, 0xA2A28A);
    case State::off:
      return theme.dark ? raised(0, 0x454545, 0x5A5A5A, 0x303030)
                        : raised(0, 0xD6D6D6, 0xFFFFFF, 0x969696);
    case State::off_on:
      return theme.dark ? sunken(0, 0x454545, 0x5A5A5A, 0x303030)
                        : sunken(0, 0xD6D6D6, 0xFFFFFF, 0x969696);
    case State::rest:
      break;
  }
  return theme.dark ? raised(0, 0x50504A, 0x69695F, 0x373734)
                    : raised(0, 0xDDDDD0, 0xFFFFFF, 0xA2A28A);
}

Face tab_face(const Theme& theme, bool chosen) {
  if (chosen) {
    return button_face(theme, State::rest);
  }
  return theme.dark ? raised(0x1F1F1E, 0x464640, 0x5C5C52, 0x474742)
                    : raised(0x5B5B50, 0xE6E6E0, 0xFFFFFF, 0xCACAB7);
}

Face lane_face(const Theme& theme) {
  return theme.dark ? raised(0x171716, 0x2D2D2B, 0x2D2D2B, 0x2D2D2B)
                    : raised(0x676751, 0xC3C3A0, 0xC3C3A0, 0xC3C3A0);
}

Face field_face(const Theme& theme, bool disabled) {
  return {.line = theme.line,
          .color = disabled ? theme.gray_field : theme.field,
          .light = theme.light,
          .shade = theme.shade,
          .sunken = true};
}

gfx::Color divider(const Theme& theme, State state) {
  if (state == State::hover) {
    return hex(theme.dark ? 0x444441 : 0xE7E774);
  }
  return hex(theme.dark ? 0x373734 : 0xA2A28A);
}

Theme make_theme(const gfx::Color& paper, const gfx::Color& accent) {
  if (is_light(paper)) {
    return {.dark = false,
            .accent = accent,
            .paper = paper,
            .ink = black,
            .gray = hex(0x747474),
            .field = hex(0xF5F5F5),
            .gray_field = hex(0xE9E9E9),
            .light = white,
            .shade = hex(0xDCDCC3),
            .line = hex(0xADAD86),
            .group = hex(0x9B9B83),
            .rule = hex(0xB5B58F),
            .bar_light = hex(0xF9F9F4)};
  }
  return {.dark = true,
          .accent = accent,
          .paper = paper,
          .ink = hex(0xE6E6E0),
          .gray = hex(0x9A9A92),
          .field = hex(0x242422),
          .gray_field = hex(0x30302E),
          .light = hex(0x4F4F48),
          .shade = hex(0x353532),
          .line = hex(0x272725),
          .group = hex(0x343432),
          .rule = hex(0x292927),
          .bar_light = hex(0x40403B)};
}

}  // namespace oceandreamlook::details
