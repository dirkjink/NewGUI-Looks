// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbluecurvelook/private/bluecurve_colors.hpp>

#include <libngui/gfx/color.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using namespace bluecurvelook::details;
using ngui::gfx::Color;

bool is_near(const Color& color, std::uint32_t wanted, float steps) {
  const Color other = hex(wanted);
  const float most = (steps + 0.5F) / 255;
  return std::fabs(color.r - other.r) <= most &&
         std::fabs(color.g - other.g) <= most &&
         std::fabs(color.b - other.b) <= most;
}

// A tone measured in two of Red Hat's color schemes: the blue one and
// "Tangerine".
struct Tone {
  float factor;
  std::uint32_t blue;
  std::uint32_t orange;
};

bool all_near(const auto& tones, std::uint32_t blue, std::uint32_t orange) {
  return std::ranges::all_of(tones, [&](const Tone& tone) {
    return is_near(shade(hex(blue), tone.factor), tone.blue, 2) &&
           is_near(shade(hex(orange), tone.factor), tone.orange, 2);
  });
}

}  // namespace

int main() {
  // What is tested: shade() of the color of what is chosen and of that of
  //   windows, each in two schemes.
  // Success criteria: the tones measured, within 2 of 255.
  // Why it matters: every line and gradient is such a tone; with a factor that
  //   fitted one scheme only, other accents would look wrong.
  constexpr std::array chosen{
      Tone{.factor = 0.72F, .blue = 0x3B4C71, .orange = 0x8A5317},
      Tone{.factor = 0.92F, .blue = 0x425D9B, .orange = 0xC56B09},
      Tone{.factor = 1.052F, .blue = 0x4468B8, .orange = 0xEC7B00},
      Tone{.factor = 1.622F, .blue = 0x98B2ED, .orange = 0xFFB96C}};
  constexpr std::array windows{
      Tone{.factor = 0.4F, .blue = 0x5C5C5C, .orange = 0x5A5550},
      Tone{.factor = 0.665F, .blue = 0x999999, .orange = 0x998D83},
      Tone{.factor = 0.77F, .blue = 0xB1B1B1, .orange = 0xAFA39A},
      Tone{.factor = 0.85F, .blue = 0xC4C4C4, .orange = 0xBFB5AD},
      Tone{.factor = 0.895F, .blue = 0xCECECE, .orange = 0xC8BFB8},
      Tone{.factor = 1.4F, .blue = 0xFFFFFF, .orange = 0xFFFFFF}};
  if (!all_near(chosen, 0x4464AC, 0xDE7501) ||
      !all_near(windows, 0xE6E6E6, 0xDCD5D0)) {
    return 1;
  }

  // What is tested: shade() of black, white and a translucent color.
  // Success criteria: valid colors; the opacity stays.
  // Why it matters: an accent can be any color; a division by the room black
  //   has for saturation would give a NaN, which draws nothing.
  for (const Color& color :
       {hex(0x000000), hex(0xFFFFFF), hex(0x010000), hex(0xFFFF00, 0.5F)}) {
    for (const float factor : {0.0F, 0.4F, 1.0F, 3.0F}) {
      const Color tone = shade(color, factor);
      if (!tone.is_valid() || tone.a != color.a) {
        return 2;
      }
    }
  }

  // What is tested: make_theme() for light and dark windows and for a dark and
  //   a light accent.
  // Success criteria: black text on light windows, white on dark ones; white
  //   text on the blue, black on a yellow; what is raised has a lighter and a
  //   darker edge than the window in both.
  // Why it matters: text in the color of what it stands on cannot be read, and
  //   without its edges a button is a flat box.
  const Theme light = make_theme(hex(0xE6E6E6), hex(0x4464AC));
  const Theme dark = make_theme(hex(0x3C3C3C), hex(0xFFE000));
  if (light.ink != hex(0x000000) || dark.ink != hex(0xFFFFFF) ||
      light.chosen_text != hex(0xFFFFFF) || dark.chosen_text != hex(0x000000)) {
    return 3;
  }
  for (const Theme& theme : {light, dark}) {
    if (!(theme.light.g > theme.paper.g) || !(theme.edge.g < theme.paper.g) ||
        !(theme.line.g < theme.edge.g)) {
      return 4;
    }
  }

  // What is tested: caption_of() of an active window in the blue scheme.
  // Success criteria: what the buttons stand on and their line are as measured,
  //   within 3 of 255 and 8.
  // Why it matters: they are a mixture of two colors and follow the accent.
  const Caption caption = caption_of(light, true);
  if (!is_near(caption.area, 0xBEC6D8, 3) ||
      !is_near(caption.outline, 0x858FA4, 8)) {
    return 5;
  }
  return 0;
}
