// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgemlook/private/gem_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace gemlook::details {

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

Inks inks_from(const gfx::Color& paper, const gfx::Color& ink) {
  constexpr float every_other = 0.5F;
  constexpr float every_fourth = 0.25F;
  return {.paper = paper,
          .ink = ink,
          .gray = over(ink.with_alpha(every_other), paper),
          .tint = over(ink.with_alpha(every_fourth), paper)};
}

gfx::Color text_on(const gfx::Color& color) {
  // what the eye sees; black stands out as well as white from this one
  constexpr float bright = 0.46F;
  const float seen = (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
  return seen > bright ? black : white;
}

}  // namespace gemlook::details
