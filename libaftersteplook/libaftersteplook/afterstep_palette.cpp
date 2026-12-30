// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libaftersteplook/afterstep_look.hpp>
#include <libaftersteplook/private/afterstep_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace aftersteplook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette afterstep_palette(bool dark, const std::optional<gfx::Color>& accent) {
  using details::hex;
  using enum ColorRole;
  // the brown of what is active, or the system's accent
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color active = given ? *accent : details::brown;
  const gfx::Color on_active = details::text_on(active);
  const gfx::Color paper = dark ? hex(0x262D33) : hex(0xD9DDE1);
  const details::Theme theme = details::make_theme(paper);

  // NewGUI's colors for the roles AfterStep has no counterpart for (the
  // desktop, shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  palette.set(panel_background, theme.paper);
  // menus and buttons are blue in light windows too
  for (const ColorRole role : {control_background, menu_background}) {
    palette.set(role, details::blue);
  }
  for (const ColorRole role :
       {control_text, menu_item_text, window_inactive_text}) {
    palette.set(role, details::bright);
  }
  for (const ColorRole role : {panel_text, document_text, list_item_text}) {
    palette.set(role, theme.ink);
  }
  for (const ColorRole role : {document_background, list_background}) {
    palette.set(role, theme.field);
  }
  // the names AfterStep shows beside the buttons of its title bars
  palette.set(tool_tip_background, hex(0x332B23));
  palette.set(tool_tip_text, hex(0xF5F8FA));
  for (const ColorRole role :
       {list_selected_background, menu_selected_background, status_bar,
        window_tab, menu_selected_border}) {
    palette.set(role, active);
  }
  for (const ColorRole role :
       {list_selected_item_text, menu_selected_item_text, window_text}) {
    palette.set(role, on_active);
  }
  for (const ColorRole role : {control_mark, keyboard_navigation}) {
    palette.set(role, details::mark_on(theme, active));
  }
  for (const ColorRole role :
       {control_border, window_border, window_inactive_border}) {
    palette.set(role, details::line);
  }
  palette.set(scroll_bar_thumb, details::blue);
  palette.set(window_inactive_tab, details::violet);
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.4F;
  palette.set(control_highlight, active.with_alpha(active.a * highlight));

  // AfterStep has no colors for these
  const gfx::Color link = dark ? hex(0x8FA8FF) : hex(0x0000C0);
  for (const ColorRole role : {link_text, link_hover, link_active}) {
    palette.set(role, link);
  }
  palette.set(link_visited, dark ? hex(0xD08FD0) : hex(0x800080));
  palette.set(failure, dark ? hex(0xFF8A8A) : hex(0xB00020));
  return palette;
}

}  // namespace aftersteplook
