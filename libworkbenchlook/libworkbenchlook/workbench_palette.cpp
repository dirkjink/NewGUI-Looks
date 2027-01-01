// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libworkbenchlook/private/workbench_colors.hpp>
#include <libworkbenchlook/workbench_look.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace workbenchlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;

// A role and its colors (docs/looks/workbench-look.md, "Colors"): the light
// ones as Workbench comes with them, the dark ones the look's own.
struct Role {
  ColorRole which;
  gfx::Color light;
  gfx::Color dark;
};

constexpr gfx::Color face = hex(0xAAAAAA);
constexpr gfx::Color dark_face = hex(0x3A3A3A);
constexpr gfx::Color text = hex(0x000000);
constexpr gfx::Color dark_text = hex(0xE6E6E6);
constexpr gfx::Color white = hex(0xFFFFFF);
// menus in the dark
constexpr gfx::Color dark_menu = hex(0x262626);

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background, .light = face, .dark = dark_face},
    {.which = ColorRole::panel_text, .light = text, .dark = dark_text},
    // what one writes in and lists have the gray of the window
    {.which = ColorRole::document_background, .light = face, .dark = dark_face},
    {.which = ColorRole::document_text, .light = text, .dark = dark_text},
    {.which = ColorRole::control_background, .light = face, .dark = dark_face},
    {.which = ColorRole::control_text, .light = text, .dark = dark_text},
    {.which = ColorRole::control_border, .light = text, .dark = text},
    {.which = ColorRole::control_mark, .light = text, .dark = dark_text},
    {.which = ColorRole::keyboard_navigation, .light = text, .dark = dark_text},
    {.which = ColorRole::scroll_bar_thumb,
     .light = white,
     .dark = hex(0xA0A0A0)},
    {.which = ColorRole::menu_background, .light = white, .dark = dark_menu},
    {.which = ColorRole::menu_item_text, .light = text, .dark = dark_text},
    // the item under the mouse exchanges the colors of text and background
    {.which = ColorRole::menu_selected_background,
     .light = text,
     .dark = dark_text},
    {.which = ColorRole::menu_selected_border,
     .light = text,
     .dark = dark_text},
    {.which = ColorRole::menu_selected_item_text,
     .light = white,
     .dark = dark_menu},
    {.which = ColorRole::list_background, .light = face, .dark = dark_face},
    {.which = ColorRole::list_item_text, .light = text, .dark = dark_text},
    // window frames; the active one gets the accent below
    {.which = ColorRole::window_border, .light = text, .dark = text},
    {.which = ColorRole::window_inactive_border, .light = text, .dark = text},
    {.which = ColorRole::window_inactive_tab, .light = face, .dark = dark_face},
    {.which = ColorRole::window_inactive_text,
     .light = text,
     .dark = dark_text},
    {.which = ColorRole::tool_tip_background, .light = face, .dark = dark_face},
    {.which = ColorRole::tool_tip_text, .light = text, .dark = dark_text},
    // Workbench has no color for errors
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

Palette workbench_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Workbench has no counterpart for (the
  // desktop, shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.dark : role.light);
  }

  // the one color of Workbench: what is active, chosen or full
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color own = dark ? details::own_dark_accent : details::own_accent;
  const gfx::Color fill = given ? *accent : own;
  // a translucent accent lies on the window
  const gfx::Color on_fill = details::text_on(
      details::over(fill, palette.get(ColorRole::panel_background)));
  palette.set(ColorRole::status_bar, fill);
  palette.set(ColorRole::list_selected_background, fill);
  palette.set(ColorRole::list_selected_item_text, on_fill);
  palette.set(ColorRole::window_tab, fill);
  palette.set(ColorRole::window_text, on_fill);
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.5F;
  palette.set(ColorRole::control_highlight,
              fill.with_alpha(fill.a * highlight));
  return palette;
}

}  // namespace workbenchlook
