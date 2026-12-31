// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplan9look/plan9_look.hpp>
#include <libplan9look/private/plan9_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace plan9look {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;
using details::Theme;

// The roles that take a color of the theme (docs/looks/plan9-look.md,
// "Colors").
void set_theme(Palette& palette, const Theme& theme) {
  using enum ColorRole;
  for (const ColorRole role : {panel_background, control_background}) {
    palette.set(role, theme.paper);
  }
  for (const ColorRole role :
       {panel_text, document_text, control_text, control_border, control_mark,
        list_item_text, window_text, tool_tip_text}) {
    palette.set(role, theme.ink);
  }
  for (const ColorRole role :
       {document_background, list_background, tool_tip_background}) {
    palette.set(role, theme.page);
  }
  palette.set(list_selected_background, theme.chosen);
  // black in both: the colors of what is chosen are light ones
  palette.set(list_selected_item_text, theme.on_text);
  palette.set(scroll_bar_thumb, theme.page);
  palette.set(window_tab, theme.tag);
  palette.set(window_inactive_tab, theme.tag);
}

// Menus are light in rio's dark variant too. NewGUI writes the titles of menu
// bars and the text of drop-downs in the color of the menus' items: here it has
// to be readable on a dark window.
void set_menus(Palette& palette, bool dark) {
  constexpr gfx::Color pale_green = hex(0xEAFFEA);
  constexpr gfx::Color dark_green = hex(0x448844);
  palette.set(ColorRole::menu_background, dark ? hex(0x0F220F) : pale_green);
  palette.set(ColorRole::menu_item_text, dark ? hex(0xFFFFFF) : hex(0x000000));
  palette.set(ColorRole::menu_selected_background, dark_green);
  palette.set(ColorRole::menu_selected_border, dark_green);
  palette.set(ColorRole::menu_selected_item_text, pale_green);
}

}  // namespace

Palette plan9_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Plan 9 has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  const Theme& theme = dark ? details::dark_theme : details::light_theme;
  set_theme(palette, theme);
  set_menus(palette, dark);
  palette.set(ColorRole::window_inactive_text,
              dark ? hex(0x999999) : hex(0x666666));

  // the frames of rio, and what else follows an accent color
  const bool given = accent.has_value() && accent->is_valid();
  gfx::Color active = dark ? hex(0x8888CC) : hex(0x55AAAA);
  gfx::Color inactive = dark ? hex(0x222222) : hex(0x9EEEEE);
  if (given) {
    active = *accent;
    inactive = details::inactive_frame(active, dark);
  }
  palette.set(ColorRole::window_border, active);
  palette.set(ColorRole::window_inactive_border, inactive);
  palette.set(ColorRole::keyboard_navigation, active);
  palette.set(ColorRole::status_bar, given ? active : theme.pressed);
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.4F;
  palette.set(ColorRole::control_highlight,
              active.with_alpha(active.a * highlight));

  // Plan 9 has one color for links, the blue of the browser Mothra, and none
  // for errors.
  const gfx::Color link = dark ? hex(0x9999FF) : hex(0x0000FF);
  for (const ColorRole role :
       {ColorRole::link_text, ColorRole::link_hover, ColorRole::link_active,
        ColorRole::link_visited}) {
    palette.set(role, link);
  }
  palette.set(ColorRole::failure, dark ? hex(0xFF6060) : hex(0xC00000));
  return palette;
}

}  // namespace plan9look
