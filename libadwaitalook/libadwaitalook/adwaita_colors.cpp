// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libadwaitalook/private/adwaita_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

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

}  // namespace adwaitalook::details
