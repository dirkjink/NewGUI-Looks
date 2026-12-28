// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnumixlook/private/numix_colors.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace numixlook::details {

namespace gfx = ngui::gfx;

gfx::Color over(const gfx::Color& color, const gfx::Color& under) {
  const auto channel = [&color](float above, float below) {
    return (above * color.a) + (below * (1 - color.a));
  };
  return {channel(color.r, under.r), channel(color.g, under.g),
          channel(color.b, under.b), 1};
}

gfx::Color toned(const gfx::Color& color, float lightness, float lightest) {
  // to HSL, whose hue stays implicit: the channels keep their order and their
  // distances' proportions
  const float high = std::max({color.r, color.g, color.b});
  const float low = std::min({color.r, color.g, color.b});
  const float middle = (high + low) / 2;
  const float range = high - low;
  const float most = 1 - std::fabs((2 * middle) - 1);
  const float saturation = most > 0 ? range / most : 0;

  const float target =
      std::clamp(middle * lightness, 0.0F, std::max(0.0F, lightest));
  const float wanted = saturation * (1 - std::fabs((2 * target) - 1));
  const float scale = range > 0 ? wanted / range : 0;
  const auto channel = [&](float value) {
    return std::clamp(target + ((value - middle) * scale), 0.0F, 1.0F);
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

gfx::Color legible_on(const gfx::Color& wanted, const gfx::Color& ground) {
  // white has 3.4 on the theme's own red
  constexpr float needed = 2.4F;
  if (contrast(wanted, ground) >= needed) {
    return wanted;
  }
  constexpr gfx::Color white = hex(0xFFFFFF);
  constexpr gfx::Color dark = hex(0x333333);
  return contrast(white, ground) > contrast(dark, ground) ? white : dark;
}

gfx::Color text_on(const gfx::Color& accent) {
  return legible_on(hex(0xFFFFFF), accent);
}

void draw_shadow(gfx::Canvas& canvas, const gfx::RRect& shape,
                 const Shadow& shadow) {
  if (!shape.rect.is_finite() || shape.rect.is_empty() || !(shadow.blur > 0)) {
    return;
  }
  const gfx::Rect base{shape.rect.x0 - shadow.spread,
                       shape.rect.y0 - shadow.spread + shadow.drop,
                       shape.rect.x1 + shadow.spread,
                       shape.rect.y1 + shadow.spread + shadow.drop};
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

}  // namespace numixlook::details
