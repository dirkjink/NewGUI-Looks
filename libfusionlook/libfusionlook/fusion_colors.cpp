// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfusionlook/private/fusion_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

// The rules by which the colors follow from each other. They fit what was
// measured in light and in dark colors: docs/looks/fusion-look.md, "Colors".

namespace fusionlook::details {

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

Face button_face(const Theme& theme) {
  return {.start = theme.start, .end = theme.end};
}

Face light_face(const Theme& theme) {
  constexpr float lighter = 1.04F;
  return {.start = times(theme.start, lighter),
          .end = times(theme.end, lighter)};
}

Face default_face(const Theme& theme) {
  // next to white nothing is seen of the accent
  constexpr float from_white = 0.17F;
  constexpr float at_end = 0.1F;
  const float at_start = from_white * (1 - theme.start.g);
  return {.start = over(theme.accent.with_alpha(at_start), theme.start),
          .end = over(theme.accent.with_alpha(at_end), theme.end)};
}

Face bar_face(const Theme& theme) {
  constexpr float half = 0.5F;
  return {.start = theme.page,
          .end = over(theme.end.with_alpha(half), theme.page)};
}

gfx::Color pressed_color(const Theme& theme) {
  constexpr float darker = 0.927F;
  return times(theme.end, darker);
}

gfx::Color disabled_color(const Theme& theme) {
  // light text on dark needs more of its color to be seen
  constexpr float dark_text = 0.205F;
  constexpr float light_text = 0.23F;
  return over(theme.text.with_alpha(dark_text + (light_text * theme.text.g)),
              theme.panel);
}

gfx::Color done_line(const Theme& theme, const gfx::Color& color) {
  constexpr float darker = 0.714F;
  constexpr float half = 0.5F;
  return theme.panel.g < half ? theme.line : times(color, darker);
}

gfx::Color faint_line(const Theme& theme, float part) {
  return over(theme.line.with_alpha(part), theme.panel);
}

gfx::Color text_on(const gfx::Color& color) {
  constexpr float bright = 0.6F;
  const float seen = (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
  return seen > bright ? hex(0x000000) : hex(0xFFFFFF);
}

}  // namespace fusionlook::details
