// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsyllablelook/private/syllable_colors.hpp>
#include <libsyllablelook/syllable_look.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace syllablelook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette syllable_palette(bool dark, const std::optional<gfx::Color>& accent) {
  using details::hex;
  using enum ColorRole;
  // the blues of the original, or the system's accent
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color chosen = given ? accent->with_alpha(1) : details::menu_blue;
  const gfx::Color row = details::pale(chosen);
  const gfx::Color frame = given ? chosen : details::frame_blue;
  const details::Theme theme =
      details::make_theme(hex(dark ? 0x3A3A3A : 0xD3D3D3));

  // NewGUI's colors for the roles Syllable has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const ColorRole role :
       {panel_background, control_background, scroll_bar_thumb}) {
    palette.set(role, theme.paper);
  }
  for (const ColorRole role : {panel_text, control_text, menu_item_text,
                               document_text, list_item_text, control_mark}) {
    palette.set(role, theme.ink);
  }
  palette.set(menu_background, theme.menu);
  palette.set(document_background, theme.field);
  palette.set(list_background, theme.list);
  // the same in dark windows
  palette.set(tool_tip_background, hex(0xFFF1BE));
  palette.set(tool_tip_text, details::black);
  for (const ColorRole role :
       {menu_selected_background, menu_selected_border}) {
    palette.set(role, chosen);
  }
  palette.set(menu_selected_item_text, details::text_on(chosen));
  for (const ColorRole role : {list_selected_background, status_bar}) {
    palette.set(role, row);
  }
  palette.set(list_selected_item_text, details::text_on(row));
  // whatever the accent is, as in the original
  palette.set(keyboard_navigation, details::focus_green);
  palette.set(window_tab, frame);
  palette.set(window_text, details::text_on(frame));
  palette.set(window_inactive_tab, details::plain_frame(theme, frame).side);
  palette.set(window_inactive_text, hex(dark ? 0x9A9A9A : 0x808080));
  palette.set(window_border, details::focused_frame(frame).line);
  palette.set(window_inactive_border, details::plain_frame(theme, frame).line);
  palette.set(control_border, theme.shadow);
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.4F;
  palette.set(control_highlight, chosen.with_alpha(highlight));

  // Syllable has no colors for these
  const gfx::Color link = hex(dark ? 0x9DB4FF : 0x0000C0);
  for (const ColorRole role : {link_text, link_hover, link_active}) {
    palette.set(role, link);
  }
  palette.set(link_visited, hex(dark ? 0xD8A0D8 : 0x800080));
  palette.set(failure, hex(dark ? 0xFF8A8A : 0xB00020));
  return palette;
}

}  // namespace syllablelook
