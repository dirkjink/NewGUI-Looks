// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbluecurvelook/bluecurve_look.hpp>
#include <libbluecurvelook/private/bluecurve_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace bluecurvelook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette bluecurve_palette(bool dark, const std::optional<gfx::Color>& accent) {
  using details::hex;
  using enum ColorRole;
  // the blue of what is chosen, or the system's accent
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color chosen = given ? *accent : hex(0x4464AC);
  const gfx::Color paper = dark ? hex(0x3C3C3C) : hex(0xE6E6E6);
  const details::Theme theme = details::make_theme(paper, chosen);
  const details::Caption behind = details::caption_of(theme, false);

  // NewGUI's colors for the roles GTK has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const ColorRole role :
       {panel_background, control_background, menu_background}) {
    palette.set(role, theme.paper);
  }
  for (const ColorRole role : {panel_text, document_text, control_text,
                               list_item_text, menu_item_text}) {
    palette.set(role, theme.ink);
  }
  for (const ColorRole role : {document_background, list_background}) {
    palette.set(role, theme.field);
  }
  for (const ColorRole role :
       {list_selected_background, menu_selected_background,
        menu_selected_border, keyboard_navigation, control_mark, status_bar,
        window_tab}) {
    palette.set(role, theme.chosen);
  }
  for (const ColorRole role :
       {list_selected_item_text, menu_selected_item_text, window_text}) {
    palette.set(role, theme.chosen_text);
  }
  palette.set(control_border, theme.line);
  palette.set(scroll_bar_thumb, theme.paper);
  palette.set(window_border, hex(0x000000));
  palette.set(window_inactive_border, hex(0x000000));
  palette.set(window_inactive_tab, behind.bar);
  palette.set(window_inactive_text, behind.sign);
  // the yellow of GTK's tool tips
  palette.set(tool_tip_background, hex(0xFFFFBF));
  palette.set(tool_tip_text, hex(0x000000));
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.4F;
  palette.set(control_highlight, chosen.with_alpha(chosen.a * highlight));

  // KDE's scheme "Bluecurve" names the two; GTK 2.4 has neither
  const gfx::Color link = dark ? hex(0x8FA8FF) : hex(0x0000C0);
  for (const ColorRole role : {link_text, link_hover, link_active}) {
    palette.set(role, link);
  }
  palette.set(link_visited, dark ? hex(0xD08FD0) : hex(0x800080));
  palette.set(failure, dark ? hex(0xFF8A8A) : hex(0xB00020));
  return palette;
}

}  // namespace bluecurvelook
