// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgemlook/gem_look.hpp>
#include <libgemlook/private/gem_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace gemlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;

// A role and its colors (docs/looks/gem-look.md, "Colors"): the light ones as
// GEM comes with them, the dark ones the look's own.
struct Role {
  ColorRole which;
  gfx::Color light;
  gfx::Color dark;
};

constexpr gfx::Color paper = hex(0xFFFFFF);
constexpr gfx::Color dark_paper = hex(0x1E1E1E);
constexpr gfx::Color ink = hex(0x000000);
constexpr gfx::Color dark_ink = hex(0xE6E6E6);

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background, .light = paper, .dark = dark_paper},
    {.which = ColorRole::panel_text, .light = ink, .dark = dark_ink},
    {.which = ColorRole::document_background,
     .light = paper,
     .dark = dark_paper},
    {.which = ColorRole::document_text, .light = ink, .dark = dark_ink},
    {.which = ColorRole::control_background,
     .light = paper,
     .dark = dark_paper},
    {.which = ColorRole::control_text, .light = ink, .dark = dark_ink},
    {.which = ColorRole::control_border, .light = ink, .dark = dark_ink},
    {.which = ColorRole::control_mark, .light = ink, .dark = dark_ink},
    {.which = ColorRole::keyboard_navigation, .light = ink, .dark = dark_ink},
    {.which = ColorRole::scroll_bar_thumb, .light = paper, .dark = dark_paper},
    {.which = ColorRole::menu_background, .light = paper, .dark = dark_paper},
    {.which = ColorRole::menu_item_text, .light = ink, .dark = dark_ink},
    // the item under the mouse exchanges the colors of text and background
    {.which = ColorRole::menu_selected_background,
     .light = ink,
     .dark = dark_ink},
    {.which = ColorRole::menu_selected_border, .light = ink, .dark = dark_ink},
    {.which = ColorRole::menu_selected_item_text,
     .light = paper,
     .dark = dark_paper},
    {.which = ColorRole::list_background, .light = paper, .dark = dark_paper},
    {.which = ColorRole::list_item_text, .light = ink, .dark = dark_ink},
    // window frames: the pattern and the color of the title tell the active one
    {.which = ColorRole::window_border, .light = ink, .dark = dark_ink},
    {.which = ColorRole::window_inactive_border,
     .light = ink,
     .dark = dark_ink},
    {.which = ColorRole::window_tab, .light = paper, .dark = dark_paper},
    {.which = ColorRole::window_text, .light = ink, .dark = dark_ink},
    {.which = ColorRole::window_inactive_tab,
     .light = paper,
     .dark = dark_paper},
    {.which = ColorRole::window_inactive_text,
     .light = hex(0x808080),
     .dark = hex(0x8C8C8C)},
    {.which = ColorRole::tool_tip_background,
     .light = paper,
     .dark = dark_paper},
    {.which = ColorRole::tool_tip_text, .light = ink, .dark = dark_ink},
    // The screen measured has two colors, neither for errors nor for links.
    {.which = ColorRole::failure,
     .light = hex(0x900000),
     .dark = hex(0xFF8A8A)},
    {.which = ColorRole::link_text,
     .light = hex(0x0000C0),
     .dark = hex(0x8AB4FF)},
    {.which = ColorRole::link_hover,
     .light = hex(0x0000C0),
     .dark = hex(0x8AB4FF)},
    {.which = ColorRole::link_active,
     .light = hex(0x900000),
     .dark = hex(0xFF8A8A)},
    {.which = ColorRole::link_visited,
     .light = hex(0x800080),
     .dark = hex(0xD0A0E0)},
});

}  // namespace

Palette gem_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles GEM has no counterpart for (the
  // desktop, shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.dark : role.light);
  }

  // GEM fills what is chosen with black; an accent color takes its place in
  // lists and progress bars, not in the controls and menus
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color own = dark ? dark_ink : ink;
  const gfx::Color fill = given ? *accent : own;
  // a translucent accent lies on the window
  const gfx::Color below = palette.get(ColorRole::panel_background);
  const gfx::Color on_fill =
      given ? details::text_on(details::over(fill, below)) : below;
  palette.set(ColorRole::status_bar, fill);
  palette.set(ColorRole::list_selected_background, fill);
  palette.set(ColorRole::list_selected_item_text, on_fill);
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.25F;
  palette.set(ColorRole::control_highlight,
              fill.with_alpha(fill.a * highlight));
  return palette;
}

}  // namespace gemlook
