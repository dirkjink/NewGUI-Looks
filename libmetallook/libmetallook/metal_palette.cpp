// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmetallook/metal_look.hpp>
#include <libmetallook/private/metal_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace metallook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;

// A role and its colors (docs/looks/metal-look.md, "Colors"): the light ones
// are those of Metal's theme Ocean, the dark ones the look's own.
struct Role {
  ColorRole which;
  gfx::Color light;
  gfx::Color dark;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .light = hex(0xEEEEEE),
     .dark = hex(0x2F3439)},
    {.which = ColorRole::panel_text,
     .light = hex(0x333333),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::document_background,
     .light = hex(0xFFFFFF),
     .dark = hex(0x24282D)},
    {.which = ColorRole::document_text,
     .light = hex(0x333333),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::control_background,
     .light = hex(0xEEEEEE),
     .dark = hex(0x2F3439)},
    {.which = ColorRole::control_text,
     .light = hex(0x333333),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::control_border,
     .light = hex(0x7A8A99),
     .dark = hex(0x8A9AAA)},
    {.which = ColorRole::control_mark,
     .light = hex(0x333333),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::shine, .light = hex(0xFFFFFF), .dark = hex(0x5A6672)},
    {.which = ColorRole::shadow, .light = hex(0xB8CFE5), .dark = hex(0x465564)},
    {.which = ColorRole::keyboard_navigation,
     .light = hex(0x6382BF),
     .dark = hex(0x7C9AD6)},
    {.which = ColorRole::scroll_bar_thumb,
     .light = hex(0xB8CFE5),
     .dark = hex(0x465564)},
    {.which = ColorRole::menu_background,
     .light = hex(0xEEEEEE),
     .dark = hex(0x2F3439)},
    {.which = ColorRole::menu_item_text,
     .light = hex(0x333333),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::menu_selected_background,
     .light = hex(0xA3B8CC),
     .dark = hex(0x56697C)},
    {.which = ColorRole::menu_selected_border,
     .light = hex(0x6382BF),
     .dark = hex(0x7C9AD6)},
    {.which = ColorRole::menu_selected_item_text,
     .light = hex(0x333333),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::list_background,
     .light = hex(0xFFFFFF),
     .dark = hex(0x24282D)},
    {.which = ColorRole::list_item_text,
     .light = hex(0x333333),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::window_border,
     .light = hex(0x6382BF),
     .dark = hex(0x7C9AD6)},
    {.which = ColorRole::window_inactive_border,
     .light = hex(0x7A8A99),
     .dark = hex(0x66727E)},
    {.which = ColorRole::window_tab,
     .light = hex(0xB8CFE5),
     .dark = hex(0x465564)},
    {.which = ColorRole::window_text,
     .light = hex(0x333333),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::window_inactive_tab,
     .light = hex(0xEEEEEE),
     .dark = hex(0x2F3439)},
    {.which = ColorRole::window_inactive_text,
     .light = hex(0x333333),
     .dark = hex(0xB4B4B4)},
    {.which = ColorRole::tool_tip_background,
     .light = hex(0xB8CFE5),
     .dark = hex(0x465564)},
    {.which = ColorRole::tool_tip_text,
     .light = hex(0x333333),
     .dark = hex(0xE6E6E6)},
    // Metal has no invalid fields, and leaves links to the program.
    {.which = ColorRole::failure,
     .light = hex(0xB00020),
     .dark = hex(0xFF8A8A)},
    {.which = ColorRole::link_text,
     .light = hex(0x2A4B9B),
     .dark = hex(0x8AB4FF)},
    {.which = ColorRole::link_hover,
     .light = hex(0x2A4B9B),
     .dark = hex(0x8AB4FF)},
    {.which = ColorRole::link_active,
     .light = hex(0xB00020),
     .dark = hex(0xFF8A8A)},
    {.which = ColorRole::link_visited,
     .light = hex(0x6A3D8F),
     .dark = hex(0xD0A0E0)},
});

// What is chosen in lists, and the filled part of progress bars.
constexpr gfx::Color chosen = hex(0xB8CFE5);
constexpr gfx::Color dark_chosen = hex(0x4A6078);
constexpr gfx::Color filled = hex(0xA3B8CC);
constexpr gfx::Color dark_filled = hex(0x6C8BAA);

}  // namespace

Palette metal_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Metal has no counterpart for (the desktop,
  // the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.dark : role.light);
  }

  // an accent color takes the place of the two in lists, progress bars and
  // switches, not in the other controls and the menus
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color row = dark ? dark_chosen : chosen;
  const gfx::Color part = dark ? dark_filled : filled;
  const gfx::Color selected = given ? *accent : row;
  palette.set(ColorRole::list_selected_background, selected);
  // a translucent accent lies on the list
  palette.set(ColorRole::list_selected_item_text,
              details::text_on(details::over(
                  selected, palette.get(ColorRole::list_background))));
  palette.set(ColorRole::status_bar, given ? *accent : part);
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.35F;
  palette.set(ColorRole::control_highlight,
              selected.with_alpha(selected.a * highlight));
  return palette;
}

}  // namespace metallook
