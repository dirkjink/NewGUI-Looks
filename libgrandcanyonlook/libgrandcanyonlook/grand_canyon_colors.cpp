// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgrandcanyonlook/private/grand_canyon_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <cmath>
#include <cstdint>

namespace grandcanyonlook::details {

namespace gfx = ngui::gfx;

gfx::Color mix(const gfx::Color& from, const gfx::Color& to, float part) {
  return {std::lerp(from.r, to.r, part), std::lerp(from.g, to.g, part),
          std::lerp(from.b, to.b, part), from.a};
}

float brightness(const gfx::Color& color) {
  return (0.3F * color.r) + (0.59F * color.g) + (0.11F * color.b);
}

bool is_light(const gfx::Color& color) {
  constexpr float middle = 0.5F;
  return brightness(color) > middle;
}

gfx::Color text_on(const gfx::Color& accent) {
  constexpr float bright = 0.65F;
  return brightness(accent) > bright ? black : white;
}

gfx::Color tinted(const gfx::Color& original, const gfx::Color& accent) {
  if (accent == dust) {
    return original;
  }
  const float wanted = brightness(original);
  const float given = brightness(accent);
  // towards white or black, as far as it takes
  const gfx::Color tone = accent.with_alpha(original.a);
  if (wanted >= given) {
    return given < 1 ? mix(tone, white, (wanted - given) / (1 - given)) : tone;
  }
  return mix(tone, black, 1 - (wanted / given));
}

namespace {

// How bright the surfaces are when windows are dark, as parts of the original's
constexpr float dark_sand = 0.36F;
constexpr float dark_rose = 0.52F;
// and their lines, which have to stand out from dark windows
constexpr float dark_line = 0.2F;

// The colors of the original from its own numbers.
class Paint {
 public:
  Paint(const Theme& theme, bool rose)
      : accent_(theme.accent), dark_(theme.dark), rose_(rose) {}

  gfx::Color operator()(std::uint32_t original) const {
    const gfx::Color color =
        rose_ ? tinted(hex(original), accent_) : hex(original);
    return dark_ ? mix(black, color, rose_ ? dark_rose : dark_sand) : color;
  }

  // The same for the line around a surface.
  [[nodiscard]] gfx::Color line(std::uint32_t original) const {
    const gfx::Color color =
        rose_ ? tinted(hex(original), accent_) : hex(original);
    return dark_ ? mix(black, color, dark_line) : color;
  }

 private:
  gfx::Color accent_;
  bool dark_;
  bool rose_;
};

}  // namespace

Shell sand_shell(const Theme& theme) {
  const Paint sand(theme, false);
  return {
      .line = sand.line(0xB0AB8F),
      .last = sand.line(0xBAB598),
      .upper = {sand(0xDCD7BB), sand(0xE7E3CC), sand(0xE3DEC4)},
      .lower = {sand(0xE6E2C9), sand(0xEFECDC), sand(0xECE9D5), sand(0xE8E4CD)},
      .middle = sand(0xE1DCC2),
      .glint = sand(0xFAF9F5),
      .glow = sand(0xEFECDA)};
}

Shell rose_shell(const Theme& theme) {
  const Paint rose(theme, true);
  return {
      .line = rose.line(0x756352),
      .last = rose.line(0x8C745D),
      .upper = {rose(0xC6AB91), rose(0xD8C2AD), rose(0xD1B8A0)},
      .lower = {rose(0xD7BFA8), rose(0xE6D6C7), rose(0xE1CDBA), rose(0xDAC4AF)},
      .middle = rose(0xCFB69E),
      .glint = rose(0xF7F3F0),
      .glow = rose(0xE5D4C4)};
}

gfx::Color frame_line(const Theme& theme) {
  return Paint(theme, true)(0xAD9B8A);
}

// The colors are those of a column of the original's title bar, at the places
// where their change gets faster or slower.
TitleFaces title_faces(const Theme& theme) {
  const Paint rose(theme, true);
  return {.upper = {.colors = {rose(0xF4EDE7), rose(0xE8DBCE), rose(0xB4A698),
                               rose(0x98897A)},
                    .offsets = {0, 0.5F, 0.83F, 1}},
          .lower = {.colors = {rose(0xA08F81), rose(0xBCAA97), rose(0xDAC5B2),
                               rose(0xDAC5B2)},
                    .offsets = {0, 0.44F, 0.89F, 1}}};
}

Theme make_theme(const gfx::Color& paper, const gfx::Color& accent) {
  if (is_light(paper)) {
    return {.dark = false,
            .accent = accent,
            .paper = paper,
            .ink = black,
            .gray = hex(0xBAB598),
            .field = white,
            .light = white,
            .shade = hex(0xB5B58F),
            .edge = black,
            .moss = hex(0xD1D49B),
            .gleam = hex(0xF4F4D9),
            .rim = hex(0xA39990),
            .rim_light = hex(0xDDD4CC)};
  }
  return {.dark = true,
          .accent = accent,
          .paper = paper,
          .ink = hex(0xE8E6DC),
          .gray = hex(0x8C897A),
          .field = hex(0x272622),
          .light = hex(0x5A584E),
          .shade = hex(0x5C5A4A),
          .edge = hex(0x181814),
          .moss = hex(0x24241B),
          .gleam = hex(0x4E4D3C),
          .rim = hex(0x6A645D),
          .rim_light = hex(0x47443F)};
}

}  // namespace grandcanyonlook::details
