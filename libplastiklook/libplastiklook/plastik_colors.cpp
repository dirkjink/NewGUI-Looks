// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplastiklook/private/plastik_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

// The rules by which the colors follow from each other. They fit what was
// measured in light and in dark colors: docs/looks/plastik-look.md, "Colors".

namespace plastiklook::details {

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

gfx::Color lit(const gfx::Color& color) {
  // what is nearly white gets a part of the way that is left
  constexpr float factor = 1.28F;
  constexpr float to_white = 0.56F;
  const auto channel = [](float value) {
    return std::min(value * factor, std::lerp(value, 1.0F, to_white));
  };
  return {channel(color.r), channel(color.g), channel(color.b), color.a};
}

gfx::Color brighter(const gfx::Color& color) {
  constexpr float factor = 1.3F;
  const float most = std::max({color.r, color.g, color.b});
  const float least = std::min({color.r, color.g, color.b});
  const float over_white = (most * factor) - 1;
  if (over_white <= 0 || most <= least) {
    return times(color, factor);
  }
  // the hue stays, the distance to white shrinks
  const float saturation = (most - least) / most;
  const float left = std::max(0.0F, saturation - over_white) / saturation;
  const auto channel = [&](float value) {
    return 1 - ((1 - (value / most)) * left);
  };
  return {channel(color.r), channel(color.g), channel(color.b), color.a};
}

namespace {

// How much brighter than a color the parts of a surface in it are.
struct Tones {
  float light;
  float start;
  float end;
  float shade;
  float near;
  float far;
};

Bevel bevel_of(const gfx::Color& color, const Tones& tones) {
  return {.light = times(color, tones.light),
          .start = times(color, tones.start),
          .end = times(color, tones.end),
          .shade = times(color, tones.shade),
          .near = tones.near,
          .far = tones.far};
}

}  // namespace

Bevel button_bevel(const Theme& theme) {
  return bevel_of(theme.button, {.light = 1.072F,
                                 .start = 1.025F,
                                 .end = 0.95F,
                                 .shade = 0.918F,
                                 .near = 1.045F,
                                 .far = 0.967F});
}

Bevel strong_bevel(const Theme& theme) {
  return bevel_of(theme.button, {.light = 1.1F,
                                 .start = 1.04F,
                                 .end = 0.933F,
                                 .shade = 0.886F,
                                 .near = 1.05F,
                                 .far = 0.94F});
}

Bevel pressed_bevel(const Theme& theme) {
  return bevel_of(theme.button, {.light = 0.815F,
                                 .start = 0.832F,
                                 .end = 0.862F,
                                 .shade = 0.885F,
                                 .near = 0.98F,
                                 .far = 1});
}

Bevel disabled_bevel(const Theme& theme) {
  return bevel_of(theme.panel, {.light = 1.015F,
                                .start = 0.995F,
                                .end = 0.972F,
                                .shade = 0.962F,
                                .near = 1.01F,
                                .far = 0.99F});
}

Bevel chosen_bevel(const gfx::Color& color) {
  return bevel_of(color, {.light = 1.13F,
                          .start = 1.065F,
                          .end = 0.955F,
                          .shade = 0.9F,
                          .near = 1,
                          .far = 1});
}

Bevel done_bevel(const gfx::Color& color) {
  return bevel_of(color, {.light = 1.075F,
                          .start = 1.045F,
                          .end = 0.995F,
                          .shade = 0.968F,
                          .near = 1,
                          .far = 1});
}

Bevel mark_bevel(const Theme& theme) {
  return bevel_of(theme.base, {.light = 1.02F,
                               .start = 1,
                               .end = 0.935F,
                               .shade = 0.886F,
                               .near = 1.02F,
                               .far = 0.955F});
}

Bevel tinted(const Bevel& bevel, const Theme& theme) {
  constexpr float line = 0.7F;
  constexpr float surface = 0.05F;
  const auto tint = [&theme](const gfx::Color& color, float part) {
    return over(theme.accent.with_alpha(part), color);
  };
  return {.light = tint(bevel.light, line),
          .start = tint(bevel.start, surface),
          .end = tint(bevel.end, surface),
          .shade = tint(bevel.shade, line),
          .near = bevel.near,
          .far = bevel.far};
}

gfx::Color edge_color(const Theme& theme) {
  constexpr float darker = 0.573F;
  return times(theme.panel, darker);
}

gfx::Color disabled_line(const Theme& theme) {
  constexpr float darker = 0.72F;
  return times(theme.panel, darker);
}

gfx::Color disabled_color(const Theme& theme) {
  constexpr float darker = 0.83F;
  return times(theme.panel, darker);
}

gfx::Color done_line(const Theme& theme, const gfx::Color& color) {
  constexpr float darker = 0.67F;
  constexpr float half = 0.5F;
  return over(color.with_alpha(half), times(theme.line, darker));
}

gfx::Color text_on(const gfx::Color& color) {
  constexpr float bright = 0.6F;
  const float seen = (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
  return seen > bright ? hex(0x000000) : hex(0xFFFFFF);
}

}  // namespace plastiklook::details
