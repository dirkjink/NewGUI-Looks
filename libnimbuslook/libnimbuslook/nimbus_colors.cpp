// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnimbuslook/private/nimbus_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <cmath>

// The rules by which the colors follow from each other. They fit what was
// measured with other base colors, too: docs/looks/nimbus-look.md, "Colors".

namespace nimbuslook::details {

namespace gfx = ngui::gfx;

namespace {

// Hue, saturation and brightness, each 0 to 1.
struct Hsb {
  float hue = 0;
  float saturation = 0;
  float brightness = 0;
};

constexpr float sixth = 1.0F / 6;

Hsb hsb_of(const gfx::Color& color) {
  const float most = std::max({color.r, color.g, color.b});
  const float range = most - std::min({color.r, color.g, color.b});
  if (!(most > 0) || !(range > 0)) {
    return {.hue = 0, .saturation = 0, .brightness = std::max(most, 0.0F)};
  }
  float place = 0;
  if (color.r == most) {
    place = (color.g - color.b) / range;
  } else if (color.g == most) {
    place = 2 + ((color.b - color.r) / range);
  } else {
    place = 4 + ((color.r - color.g) / range);
  }
  const float hue = place * sixth;
  return {.hue = hue - std::floor(hue),
          .saturation = range / most,
          .brightness = most};
}

gfx::Color color_of(const Hsb& hsb) {
  const auto channel = [&hsb](float offset) {
    const float turned = (hsb.hue / sixth) + offset;
    const float place = turned - (6 * std::floor(turned * sixth));
    const float away = std::clamp(std::min(place, 4 - place), 0.0F, 1.0F);
    return hsb.brightness * (1 - (hsb.saturation * away));
  };
  return {channel(5), channel(3), channel(1), 1};
}

// \a color as far from \a other as it was from \a one.
gfx::Color moved(const gfx::Color& color, const Hsb& one, const Hsb& other) {
  const auto shift = [](float value, float before, float after) {
    return std::clamp(value + after - before, 0.0F, 1.0F);
  };
  const Hsb hsb = hsb_of(color);
  return color_of({.hue = hsb.hue + other.hue - one.hue,
                   .saturation =
                       shift(hsb.saturation, one.saturation, other.saturation),
                   .brightness =
                       shift(hsb.brightness, one.brightness, other.brightness)})
      .with_alpha(color.a);
}

Skin gray_skin(Tone tone) {
  switch (tone) {
    case Tone::hover:
      return {.face = {.start = hex(0xFDFDFE),
                       .second = hex(0xF4F6F8),
                       .third = hex(0xE9ECF2),
                       .end = hex(0xFFFFFF)},
              .edge = {.start = hex(0x7A7E86), .end = hex(0x2A2E36)}};
    case Tone::pressed:
      return {.face = {.start = hex(0xCDD1D8),
                       .second = hex(0xBBC1CB),
                       .third = hex(0xA4ABB8),
                       .end = hex(0xD0D7E4)},
              .edge = {.start = hex(0x000007), .end = hex(0x666A72)}};
    case Tone::rest:
      break;
  }
  return {.face = {.start = hex(0xFBFBFC),
                   .second = hex(0xEDEEF1),
                   .third = hex(0xD6D9DF),
                   .end = hex(0xF7F9FE)},
          .edge = {.start = hex(0x959B9E), .end = hex(0x55585E)}};
}

Skin blue_skin(Tone tone) {
  switch (tone) {
    case Tone::hover:
      return {.face = {.start = hex(0xF8FAFC),
                       .second = hex(0xDDE7F0),
                       .third = hex(0xB6CBDE),
                       .end = hex(0xD7ECFE)},
              .edge = {.start = hex(0x3B556D), .end = hex(0x00051D)}};
    case Tone::pressed:
      return {.face = {.start = hex(0x8FA9C0),
                       .second = hex(0x6B8CAB),
                       .third = hex(0x33628C),
                       .end = hex(0x5F8DB8)},
              .edge = {.start = hex(0x000000), .end = hex(0x1C3851)}};
    case Tone::rest:
      break;
  }
  return {.face = {.start = hex(0xF6F8FA),
                   .second = hex(0xD5DFE7),
                   .third = hex(0xA3B8CB),
                   .end = hex(0xC4D9EC)},
          .edge = {.start = hex(0x62778A), .end = hex(0x22374A)}};
}

// one color with a shadow above
Skin on_skin(Tone tone) {
  switch (tone) {
    case Tone::hover:
      return {.face = {.start = hex(0x95989D),
                       .second = hex(0xADB0B6),
                       .third = hex(0xADB0B6),
                       .end = hex(0xACAFB5)},
              .edge = {.start = hex(0x5F6164), .end = hex(0x7B7D80)}};
    case Tone::pressed:
      return {.face = {.start = hex(0x75797E),
                       .second = hex(0x91959C),
                       .third = hex(0x91949C),
                       .end = hex(0x90939B)},
              .edge = {.start = hex(0x424446), .end = hex(0x5B5D61)}};
    case Tone::rest:
      break;
  }
  return {.face = {.start = hex(0xA4A6AC),
                   .second = hex(0xBEC1C7),
                   .third = hex(0xBEC1C7),
                   .end = hex(0xBDC0C6)},
          .edge = {.start = hex(0x7D7F83), .end = hex(0xA2A4A9)}};
}

template <typename Change>
Skin changed(Skin skin, const Change& change) {
  for (gfx::Color* color :
       {&skin.face.start, &skin.face.second, &skin.face.third, &skin.face.end,
        &skin.edge.start, &skin.edge.end}) {
    *color = change(*color);
  }
  return skin;
}

}  // namespace

gfx::Color over(const gfx::Color& color, const gfx::Color& under) {
  const float a = color.a;
  return {std::lerp(under.r, color.r, a), std::lerp(under.g, color.g, a),
          std::lerp(under.b, color.b, a), 1};
}

gfx::Color shifted(const gfx::Color& color, const gfx::Color& from,
                   const gfx::Color& to) {
  return from == to ? color : moved(color, hsb_of(from), hsb_of(to));
}

gfx::Color Theme::from_gray(const gfx::Color& color) const {
  return shifted(color, own_gray, gray);
}

gfx::Color Theme::from_blue(const gfx::Color& color) const {
  const Hsb own = hsb_of(own_accent);
  Hsb blue = hsb_of(accent);
  if (dark) {
    // darker, so that light text can stand on it
    constexpr float darker = 0.42F;
    constexpr float richer = 0.2F;
    blue.brightness = std::min(blue.brightness, own.brightness) - darker;
    blue.saturation += blue.saturation > 0 ? richer : 0;
  } else {
    // not so dark that black text could not be read
    constexpr float darkest = 0.4F;
    blue.brightness = std::max(blue.brightness, darkest);
  }
  return !dark && accent == own_accent ? color : moved(color, own, blue);
}

gfx::Color Theme::light(float part) const {
  constexpr float dim = 0.12F;
  return over(hex(0xFFFFFF, dark ? part * dim : part), panel);
}

Skin skin_of(const Theme& theme, Surface surface, Tone tone) {
  if (surface == Surface::blue) {
    return changed(blue_skin(tone), [&theme](const gfx::Color& color) {
      return theme.from_blue(color);
    });
  }
  return changed(
      surface == Surface::on ? on_skin(tone) : gray_skin(tone),
      [&theme](const gfx::Color& color) { return theme.from_gray(color); });
}

Skin disabled_skin(const Theme& theme, const Skin& skin) {
  constexpr float face_part = 0.35F;
  constexpr float edge_part = 0.2F;
  Skin faint = changed(skin, [&theme](const gfx::Color& color) {
    return over(color.with_alpha(face_part), theme.panel);
  });
  // the light at the lower end is hardly there
  constexpr float light_part = 0.1F;
  faint.face.end = over(skin.face.end.with_alpha(light_part), faint.face.third);
  faint.edge = {
      .start = over(skin.edge.start.with_alpha(edge_part), theme.panel),
      .end = over(skin.edge.end.with_alpha(edge_part), theme.panel)};
  return faint;
}

gfx::Color disabled_color(const Theme& theme) {
  // light text on dark needs more of its color to be seen
  constexpr float dark_text = 0.34F;
  constexpr float light_text = 0.45F;
  return over(theme.text.with_alpha(theme.dark ? light_text : dark_text),
              theme.panel);
}

gfx::Color text_on(const gfx::Color& color) {
  constexpr float bright = 0.6F;
  const float seen = (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
  return seen > bright ? hex(0x000000) : hex(0xFFFFFF);
}

}  // namespace nimbuslook::details
