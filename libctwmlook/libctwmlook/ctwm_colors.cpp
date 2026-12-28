// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libctwmlook/private/ctwm_colors.hpp>

#include <libngui/gfx/color.hpp>

namespace ctwmlook::details {

namespace gfx = ngui::gfx;

Shades shades_of(const gfx::Color& surface) {
  constexpr float share = 0.4F;
  const auto lighter = [](float value) {
    return value + ((1 - value) * share);
  };
  return {
      .light = {lighter(surface.r), lighter(surface.g), lighter(surface.b), 1},
      .dark = {surface.r * share, surface.g * share, surface.b * share, 1}};
}

}  // namespace ctwmlook::details
