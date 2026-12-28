// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbreezelook/private/breeze_colors.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace breezelook::details {

namespace gfx = ngui::gfx;

gfx::Color over(const gfx::Color& color, const gfx::Color& under) {
  const auto channel = [&color](float above, float below) {
    return (above * color.a) + (below * (1 - color.a));
  };
  return {channel(color.r, under.r), channel(color.g, under.g),
          channel(color.b, under.b), 1};
}

gfx::Color brighter(const gfx::Color& color, float factor) {
  const auto channel = [factor](float value) {
    return std::clamp(value * factor, 0.0F, 1.0F);
  };
  return {channel(color.r), channel(color.g), channel(color.b), color.a};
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
  const float deepest = -(std::fabs(shadow.drop) + 1);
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

}  // namespace breezelook::details
