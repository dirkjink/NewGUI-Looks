// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libopenboxlook/openbox_look.hpp>
#include <libopenboxlook/private/openbox_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace openboxlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette openbox_palette(bool dark, const std::optional<gfx::Color>& accent) {
  using details::hex;
  using enum ColorRole;
  // the blue of what is active, or the system's accent; it gets darker
  // downwards
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color top = given ? *accent : hex(0x6375CE);
  const gfx::Color bottom = given ? details::lower_end(top) : hex(0x4A5194);
  const gfx::Color on_top =
      details::is_light(bottom) ? hex(0x000000) : hex(0xF2F2F9);
  const gfx::Color paper = dark ? hex(0x2E2F36) : hex(0xE6E6E6);
  const details::Theme theme = details::make_theme(paper);

  // NewGUI's colors for the roles Openbox has no counterpart for (the
  // desktop, shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const ColorRole role : {panel_background, control_background}) {
    palette.set(role, theme.paper);
  }
  for (const ColorRole role : {panel_text, document_text, control_text,
                               list_item_text, menu_item_text, tool_tip_text}) {
    palette.set(role, theme.ink);
  }
  for (const ColorRole role : {document_background, list_background}) {
    palette.set(role, theme.field);
  }
  for (const ColorRole role : {menu_background, tool_tip_background}) {
    palette.set(role, theme.panel);
  }
  for (const ColorRole role :
       {list_selected_background, menu_selected_background,
        menu_selected_border, status_bar, control_mark, keyboard_navigation}) {
    palette.set(role, top);
  }
  for (const ColorRole role :
       {list_selected_item_text, menu_selected_item_text, window_text}) {
    palette.set(role, on_top);
  }
  palette.set(control_border, theme.line);
  palette.set(scroll_bar_thumb, theme.paper);
  palette.set(window_border, theme.line);
  palette.set(window_inactive_border, theme.line);
  // the lower end: the look needs both, and a role holds one color
  palette.set(window_tab, bottom);
  palette.set(window_inactive_tab, theme.bottom);
  palette.set(window_inactive_text, dark ? hex(0xC4C5CD) : hex(0xFFFFFF));
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.4F;
  palette.set(control_highlight, top.with_alpha(top.a * highlight));

  // Openbox has no colors for these
  const gfx::Color link = dark ? hex(0x8FA8FF) : hex(0x0000C0);
  for (const ColorRole role : {link_text, link_hover, link_active}) {
    palette.set(role, link);
  }
  palette.set(link_visited, dark ? hex(0xD08FD0) : hex(0x800080));
  palette.set(failure, dark ? hex(0xFF8A8A) : hex(0xB00020));
  return palette;
}

}  // namespace openboxlook
