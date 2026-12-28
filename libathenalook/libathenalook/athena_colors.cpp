// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libathenalook/private/athena_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace athenalook::details {

namespace gfx = ngui::gfx;

gfx::Color mixed(const gfx::Color& from, const gfx::Color& to, float share) {
  return {std::lerp(from.r, to.r, share), std::lerp(from.g, to.g, share),
          std::lerp(from.b, to.b, share), 1};
}

gfx::Color title_on(const gfx::Color& color) {
  // twm's own green blue has a brightness of 0.5
  constexpr float bright = 0.6F;
  const float seen = (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
  return seen > bright ? hex(0x000000) : hex(0xD9D9D9);
}

}  // namespace athenalook::details
