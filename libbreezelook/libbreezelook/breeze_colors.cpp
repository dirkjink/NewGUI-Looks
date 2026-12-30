// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbreezelook/private/breeze_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

namespace breezelook::details {

namespace gfx = ngui::gfx;

gfx::Color brighter(const gfx::Color& color, float factor) {
  const auto channel = [factor](float value) {
    return std::clamp(value * factor, 0.0F, 1.0F);
  };
  return {channel(color.r), channel(color.g), channel(color.b), color.a};
}

}  // namespace breezelook::details
