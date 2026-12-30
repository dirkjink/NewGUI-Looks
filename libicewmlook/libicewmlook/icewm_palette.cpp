// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libicewmlook/icewm_look.hpp>
#include <libicewmlook/private/icewm_colors.hpp>
#include <libicewmlook/private/icewm_drawing.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace icewmlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette icewm_palette(bool dark, const std::optional<gfx::Color>& accent) {
  using details::hex;
  using enum ColorRole;
  // the tan of what is chosen, or the system's accent; titles are lighter
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color own = dark ? hex(0x6B6257) : hex(0xC1B9AF);
  const gfx::Color own_title = dark ? hex(0x7D6A50) : hex(0xDDC5A7);
  const gfx::Color chosen = given ? *accent : own;
  const gfx::Color title = given ? *accent : own_title;
  const gfx::Color paper = dark ? hex(0x3C3A3A) : hex(0xDCD9D9);
  const details::Theme theme = details::make_theme(paper, chosen);

  // NewGUI's colors for the roles IceWM has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const ColorRole role :
       {panel_background, control_background, menu_background, list_background,
        tool_tip_background}) {
    palette.set(role, theme.paper);
  }
  for (const ColorRole role :
       {panel_text, document_text, control_text, list_item_text, menu_item_text,
        control_mark, tool_tip_text}) {
    palette.set(role, theme.ink);
  }
  palette.set(document_background, theme.field);
  for (const ColorRole role :
       {list_selected_background, menu_selected_background,
        menu_selected_border, keyboard_navigation}) {
    palette.set(role, theme.chosen);
  }
  for (const ColorRole role :
       {list_selected_item_text, menu_selected_item_text}) {
    palette.set(role, theme.chosen_text);
  }
  palette.set(control_border, details::surface_of(theme.paper).dark);
  palette.set(scroll_bar_thumb, theme.chosen);
  palette.set(status_bar, theme.chosen);
  palette.set(window_border, hex(0x000000));
  palette.set(window_inactive_border, hex(0x000000));
  palette.set(window_tab, title);
  palette.set(window_text, details::title_text_of(theme, title));
  palette.set(window_inactive_tab, dark ? theme.paper : hex(0xC2C2C2));
  palette.set(window_inactive_text, dark ? theme.gray : theme.ink);
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.4F;
  palette.set(control_highlight, chosen.with_alpha(chosen.a * highlight));

  // IceWM has no colors for these
  const gfx::Color link = dark ? hex(0x8FA8FF) : hex(0x0000C0);
  for (const ColorRole role : {link_text, link_hover, link_active}) {
    palette.set(role, link);
  }
  palette.set(link_visited, dark ? hex(0xD08FD0) : hex(0x800080));
  palette.set(failure, dark ? hex(0xFF8A8A) : hex(0xB00020));
  return palette;
}

}  // namespace icewmlook
