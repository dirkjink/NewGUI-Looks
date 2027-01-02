// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/private/jugendstil_colors.hpp>

#include <libjugendstillook/jugendstil_look.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>

#include <array>
#include <cmath>
#include <limits>

namespace {
using namespace jugendstillook::details;

gfx::Color displayed(gfx::Color value) {
  const auto channel = [](float x) { return std::round(x * 255) / 255; };
  return {channel(value.r), channel(value.g), channel(value.b), value.a};
}

bool readable(const Palette& colors) {
  const auto ratio = [&](ColorRole one, ColorRole other) {
    return lookcommon::contrast(displayed(colors.get(one)),
                                displayed(colors.get(other)));
  };
  return ratio(ColorRole::menu_selected_item_text,
               ColorRole::menu_selected_background) >= 4.5F &&
         ratio(ColorRole::list_selected_item_text,
               ColorRole::list_selected_background) >= 4.5F &&
         ratio(ColorRole::link_text, ColorRole::panel_background) >= 4.5F &&
         ratio(ColorRole::control_text, ColorRole::control_background) >=
             4.5F &&
         ratio(ColorRole::list_selected_background,
               ColorRole::panel_background) >= 3 &&
         ratio(ColorRole::status_bar, ColorRole::document_background) >= 3 &&
         ratio(ColorRole::keyboard_navigation, ColorRole::panel_background) >=
             3;
}
}  // namespace

int main() {
  // What is tested: the two palettes with light, dark and midtone accents.
  // Success criteria: labels and links meet a contrast of 4.5, selection
  //   and focus stand out from the panel and progress from its track by
  //   at least 3. Sufficiently contrasting accents are kept as supplied.
  // Why it matters: the system can supply any accent, including the
  //   very color of the surface underneath a selected item.
  constexpr std::array dyes{hex(0xFFFFFF), hex(0x000000), hex(0x747474),
                            hex(0x7C7C7C), hex(0xEF6E28), hex(0xFFF599),
                            hex(0xE541FF), hex(0x192311), hex(0xFFFBEE),
                            night,         pine};
  for (const bool dark : {false, true}) {
    for (const auto& dye : dyes) {
      const auto colors = jugendstillook::jugendstil_palette(dark, dye);
      const bool distinct =
          lookcommon::contrast(dye, colors.get(ColorRole::panel_background)) >=
          3.5F;
      if (colors.is_dark() != dark || !readable(colors) ||
          (distinct && colors.get(ColorRole::status_bar) != dye)) {
        return 1;
      }
    }
    // What is tested: translucent accents close to the contrast limit.
    // Success criteria: labels still pass with 8-bit RGB components.
    // Why it matters: rounding the blended color can reduce its contrast.
    for (const auto& tint : {hex(0xAF737D), hex(0x8264D7)}) {
      if (!readable(jugendstillook::jugendstil_palette(
              dark, tint.with_alpha(193.0F / 255)))) {
        return 3;
      }
    }
    // What is tested: fully transparent and invalid system colors.
    // Success criteria: either falls back to the original palette.
    // Why it matters: no invisible selection or invalid paint reaches a view.
    const auto normal = jugendstillook::jugendstil_palette(dark);
    if (normal !=
            jugendstillook::jugendstil_palette(dark, pine.with_alpha(0)) ||
        normal != jugendstillook::jugendstil_palette(
                      dark, pine.with_alpha(
                                std::numeric_limits<float>::quiet_NaN()))) {
      return 2;
    }
  }
  return 0;
}
