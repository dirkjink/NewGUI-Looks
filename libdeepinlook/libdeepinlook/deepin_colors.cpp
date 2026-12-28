// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libdeepinlook/private/deepin_colors.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace deepinlook::details {

namespace gfx = ngui::gfx;

gfx::Color over(const gfx::Color& color, const gfx::Color& under) {
  const auto channel = [&color](float above, float below) {
    return (above * color.a) + (below * (1 - color.a));
  };
  return {channel(color.r, under.r), channel(color.g, under.g),
          channel(color.b, under.b), 1};
}

gfx::Color lightened(const gfx::Color& color, float by) {
  // in HSL, whose hue stays implicit: the channels keep their order and their
  // distances' proportions
  const float high = std::max({color.r, color.g, color.b});
  const float low = std::min({color.r, color.g, color.b});
  const float middle = (high + low) / 2;
  const float lightness = std::clamp(
      by > 0 ? middle + ((1 - middle) * by) : middle * (1 + by), 0.0F, 1.0F);
  // the widest range of the channels a lightness allows
  const auto most = [](float value) { return 1 - std::fabs((2 * value) - 1); };
  const float scale = most(middle) > 0 ? most(lightness) / most(middle) : 0;
  const auto channel = [&](float value) {
    return std::clamp(lightness + ((value - middle) * scale), 0.0F, 1.0F);
  };
  return {channel(color.r), channel(color.g), channel(color.b), color.a};
}

namespace {

// Relative luminance (WCAG 2).
float luminance(const gfx::Color& color) {
  const auto linear = [](float channel) {
    return channel <= 0.04045F ? channel / 12.92F
                               : std::pow((channel + 0.055F) / 1.055F, 2.4F);
  };
  return (0.2126F * linear(color.r)) + (0.7152F * linear(color.g)) +
         (0.0722F * linear(color.b));
}

}  // namespace

float contrast(const gfx::Color& one, const gfx::Color& other) {
  constexpr float flare = 0.05F;
  const float first = luminance(one) + flare;
  const float second = luminance(other) + flare;
  return std::max(first, second) / std::min(first, second);
}

gfx::Color text_on(const gfx::Color& accent) {
  // white has 3.9 on the theme's own blue
  constexpr float needed = 2.4F;
  constexpr gfx::Color white = hex(0xFFFFFF);
  return contrast(accent, white) >= needed ? white : hex(0x212121);
}

void draw_shadow(gfx::Canvas& canvas, const gfx::RRect& shape,
                 const Shadow& shadow) {
  if (!shape.rect.is_finite() || shape.rect.is_empty() || !(shadow.blur > 0)) {
    return;
  }
  // something lower than two insets still throws a shadow
  const float inset = std::min(shadow.inset, shape.rect.height() / 4);
  const gfx::Rect base{shape.rect.x0 - shadow.spread,
                       shape.rect.y0 - shadow.spread + shadow.drop + inset,
                       shape.rect.x1 + shadow.spread,
                       shape.rect.y1 + shadow.spread + shadow.drop - inset};
  const auto grown = [&](float by) {
    const auto radius = [&](float given) {
      return std::max(0.0F, given + shadow.spread + by);
    };
    return gfx::RRect{.rect = base.inset_by_copy(-by, -by),
                      .radii = {.tl = radius(shape.radii.tl),
                                .tr = radius(shape.radii.tr),
                                .br = radius(shape.radii.br),
                                .bl = radius(shape.radii.bl)}};
  };
  // CSS blurs with a Gaussian whose deviation is half the blur radius: at the
  // shadow's edge half its opacity is left. A step is half a pixel for a
  // small blur, a pixel for a large one.
  const float step = shadow.blur < 4 ? 0.5F : 1.0F;
  const float scale = shadow.blur / 2 * std::numbers::sqrt2_v<float>;
  // Where the drop moves the shadow away from its shape's top, the shape
  // covers it; inside, it begins as deep as the drop and the spread need.
  const float deepest =
      -(std::fabs(shadow.drop) + std::max(0.0F, shadow.spread) + 1);
  const auto rings =
      static_cast<int>(std::ceil((shadow.blur - deepest) / step));
  for (int ring = 0; ring < rings; ring++) {
    const float from = deepest + (static_cast<float>(ring) * step);
    const float to = std::min(from + step, shadow.blur);
    const float opacity =
        shadow.opacity * std::erfc((from + to) / 2 / scale) / 2;
    const gfx::Paint paint{.color = {0, 0, 0, opacity}};
    const gfx::RRect inner = grown(from);
    if (inner.rect.is_empty()) {
      canvas.fill_rrect(grown(to), paint);
    } else {
      canvas.fill_ring(grown(to), inner, paint);
    }
  }
}

}  // namespace deepinlook::details
