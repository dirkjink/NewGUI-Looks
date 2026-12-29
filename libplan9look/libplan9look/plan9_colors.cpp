// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplan9look/private/plan9_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>

namespace plan9look::details {

namespace gfx = ngui::gfx;

const Theme& theme_for(const gfx::Color& paper) {
  constexpr float middle = 0.5F;
  const float seen = (0.3F * paper.r) + (0.59F * paper.g) + (0.11F * paper.b);
  return seen < middle ? dark_theme : light_theme;
}

gfx::Color inactive_frame(const gfx::Color& accent, bool dark) {
  // about as pale as rio's own beside its own accent
  constexpr float light_part = 0.55F;
  constexpr float dark_part = 0.25F;
  const float target = dark ? 0 : 1;
  const float kept = dark ? dark_part : 1 - light_part;
  return {std::lerp(target, accent.r, kept), std::lerp(target, accent.g, kept),
          std::lerp(target, accent.b, kept), accent.a};
}

}  // namespace plan9look::details
