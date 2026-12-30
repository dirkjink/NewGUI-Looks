// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libindustriallook/industrial_look.hpp>
#include <libindustriallook/private/industrial_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace industriallook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette industrial_palette(bool dark, const std::optional<gfx::Color>& accent) {
  using details::hex;
  using enum ColorRole;
  // the blue of what is chosen, or the system's accent
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color chosen = given ? *accent : hex(0x6484A4);
  const gfx::Color paper = dark ? hex(0x3C3F41) : hex(0xF6F6F6);
  const details::Theme theme = details::make_theme(paper, chosen);

  // NewGUI's colors for the roles GTK has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const ColorRole role :
       {panel_background, control_background, menu_background}) {
    palette.set(role, theme.paper);
  }
  for (const ColorRole role : {panel_text, document_text, control_text,
                               list_item_text, menu_item_text, control_mark}) {
    palette.set(role, theme.ink);
  }
  for (const ColorRole role : {document_background, list_background}) {
    palette.set(role, theme.field);
  }
  for (const ColorRole role :
       {list_selected_background, menu_selected_background,
        menu_selected_border, keyboard_navigation, window_tab}) {
    palette.set(role, theme.chosen);
  }
  for (const ColorRole role :
       {list_selected_item_text, menu_selected_item_text, window_text}) {
    palette.set(role, theme.chosen_text);
  }
  palette.set(control_border, details::tone(theme.paper, details::part::line));
  palette.set(scroll_bar_thumb, theme.paper);
  // progress is white, not in the accent
  palette.set(status_bar, theme.hover);
  palette.set(window_border, hex(0x000000));
  palette.set(window_inactive_border, hex(0x000000));
  palette.set(window_inactive_tab, theme.paper);
  constexpr float title = 0.317F;
  palette.set(window_inactive_text, details::tone(theme.paper, title));
  constexpr float below_tip = 0.065F;
  palette.set(tool_tip_background, details::tone(theme.paper, below_tip));
  palette.set(tool_tip_text, theme.ink);
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.4F;
  palette.set(control_highlight, chosen.with_alpha(chosen.a * highlight));

  // GTK 2.6 has no colors for these
  const gfx::Color link = dark ? hex(0x8FA8FF) : hex(0x0000C0);
  for (const ColorRole role : {link_text, link_hover, link_active}) {
    palette.set(role, link);
  }
  palette.set(link_visited, dark ? hex(0xD08FD0) : hex(0x800080));
  palette.set(failure, dark ? hex(0xFF8A8A) : hex(0xB00020));
  return palette;
}

}  // namespace industriallook
