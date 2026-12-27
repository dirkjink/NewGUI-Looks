// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libadwaitalook/private/adwaita_colors.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace adwaitalook::details {

namespace gfx = ngui::gfx;

namespace {

// The transfer function of sRGB and its inverse
float to_linear(float value) {
  return value <= 0.04045F ? value / 12.92F
                           : std::pow((value + 0.055F) / 1.055F, 2.4F);
}

float from_linear(float value) {
  const float encoded = value <= 0.0031308F
                            ? value * 12.92F
                            : (1.055F * std::pow(value, 1 / 2.4F)) - 0.055F;
  return std::clamp(encoded, 0.0F, 1.0F);
}

}  // namespace

// The conversion is Björn Ottosson's
// (https://bottosson.github.io/posts/oklab/), the one of CSS's oklab().
gfx::Color standalone_accent(const gfx::Color& accent, bool is_dark) {
  const float red = to_linear(accent.r);
  const float green = to_linear(accent.g);
  const float blue = to_linear(accent.b);
  const float l = std::cbrt((0.4122214708F * red) + (0.5363325363F * green) +
                            (0.0514459929F * blue));
  const float m = std::cbrt((0.2119034982F * red) + (0.6806995451F * green) +
                            (0.1073969566F * blue));
  const float s = std::cbrt((0.0883024619F * red) + (0.2817188376F * green) +
                            (0.6299787005F * blue));
  const float lightness =
      (0.2104542553F * l) + (0.7936177850F * m) - (0.0040720468F * s);
  constexpr float most_light = 0.5F;
  constexpr float least_dark = 0.85F;
  // a and b stay; each cone response moves with the lightness
  const float moved = (is_dark ? std::max(lightness, least_dark)
                               : std::min(lightness, most_light)) -
                      lightness;
  const auto cube = [moved](float value) {
    const float sum = value + moved;
    return sum * sum * sum;
  };
  const float l3 = cube(l);
  const float m3 = cube(m);
  const float s3 = cube(s);
  return {from_linear((4.0767416621F * l3) - (3.3077115913F * m3) +
                      (0.2309699292F * s3)),
          from_linear((-1.2684380046F * l3) + (2.6097574011F * m3) -
                      (0.3413193965F * s3)),
          from_linear((-0.0041960863F * l3) - (0.7034186147F * m3) +
                      (1.7076147010F * s3)),
          accent.a};
}

gfx::Color over(const gfx::Color& color, const gfx::Color& under) {
  const auto channel = [&color](float above, float below) {
    return (above * color.a) + (below * (1 - color.a));
  };
  return {channel(color.r, under.r), channel(color.g, under.g),
          channel(color.b, under.b), 1};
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

}  // namespace adwaitalook::details
