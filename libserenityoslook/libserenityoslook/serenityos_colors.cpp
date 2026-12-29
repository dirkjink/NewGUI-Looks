// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libserenityoslook/private/serenityos_colors.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace serenityoslook::details {

namespace gfx = ngui::gfx;

namespace {

constexpr gfx::Color black = hex(0x000000);
constexpr gfx::Color white = hex(0xFFFFFF);

}  // namespace

gfx::Color over(const gfx::Color& color, const gfx::Color& under) {
  const float a = color.a;
  return {std::lerp(under.r, color.r, a), std::lerp(under.g, color.g, a),
          std::lerp(under.b, color.b, a), 1};
}

gfx::Color toned(const gfx::Color& color, float factor) {
  return {std::min(color.r * factor, 1.0F), std::min(color.g * factor, 1.0F),
          std::min(color.b * factor, 1.0F), color.a};
}

Shades shades_of(const gfx::Color& color, bool is_dark) {
  // the pattern of scroll bars has every other pixel in its second color,
  // which looks like the mean of the two
  constexpr float half = 0.5F;
  if (is_dark) {
    return {.surface = color,
            .light = hex(0x6F6F6F),
            .dark = hex(0x3D3E40),
            .darkest = hex(0x2E2F30),
            .groove = over(hex(0x6E6E6E, half), color),
            .hover = hex(0x696969),
            .disabled = hex(0xA0A0A0),
            .emboss = hex(0x14141A)};
  }
  return {.surface = color,
          .light = white,
          .dark = hex(0x808080),
          .darkest = hex(0x404040),
          .groove = over(white.with_alpha(half), color),
          .hover = hex(0xE3DFDB),
          .disabled = hex(0x808080),
          .emboss = white};
}

gfx::Color caption_end(const gfx::Color& color) {
  if (color == own_accent) {
    return hex(0xF4CA9E);
  }
  if (color == own_dark_accent) {
    return hex(0xB7B7DA);
  }
  if (color == inactive_caption) {
    return hex(0xC0C0C0);
  }
  if (color == dark_inactive_caption) {
    return hex(0xA0A0A0);
  }
  constexpr float way = 0.6F;
  return over(white.with_alpha(way), color);
}

gfx::Color tab_accent(const gfx::Color& color) {
  if (color == own_accent) {
    return hex(0xAB6E4A);
  }
  return color == own_dark_accent ? hex(0x4D4D5F) : color;
}

gfx::Color text_on(const gfx::Color& color) {
  // what the eye sees
  constexpr float bright = 0.6F;
  const float seen = (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
  return seen > bright ? black : white;
}

void draw_shadow(gfx::Canvas& canvas, const gfx::Rect& shape) {
  // the measured opacity of the black, from the edge on, a pixel each
  constexpr auto opacities =
      std::to_array<float>({0.46F, 0.39F, 0.31F, 0.24F, 0.19F, 0.14F, 0.1F,
                            0.075F, 0.05F, 0.04F, 0.025F, 0.015F});
  static_assert(static_cast<float>(opacities.size()) == shadow_reach);
  if (!shape.is_finite() || shape.is_empty()) {
    return;
  }
  const auto grown = [&shape](float by) {
    return gfx::RRect{.rect = shape.inset_by_copy(-by, -by),
                      .radii = {.tl = by, .tr = by, .br = by, .bl = by}};
  };
  float from = 0;
  for (const float opacity : opacities) {
    canvas.fill_ring(grown(from + 1), grown(from),
                     {.color = black.with_alpha(opacity)});
    from++;
  }
}

}  // namespace serenityoslook::details
