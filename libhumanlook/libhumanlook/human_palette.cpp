// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libhumanlook/human_look.hpp>
#include <libhumanlook/private/human_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace humanlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette human_palette(bool dark, const std::optional<gfx::Color>& accent) {
  using details::hex;
  using enum ColorRole;
  // the orange of the theme, or the system's accent; the theme has colors of
  // their own for chosen rows and the title bar
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color strong = given ? *accent : hex(0xFF6D0C);
  const gfx::Color paper = dark ? hex(0x3C3A37) : hex(0xEFEBE7);
  constexpr float pale = 0.55F;
  constexpr float deep = 0.65F;
  gfx::Color chosen = dark ? hex(0x6B4A26) : hex(0xFFD799);
  if (given) {
    chosen =
        details::mix(strong, dark ? paper : hex(0xFFFFFF), dark ? deep : pale);
  }
  const details::Theme theme = details::make_theme(
      paper, strong, chosen, given ? strong : hex(0xCC863E));

  // NewGUI's colors for the roles GTK has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const ColorRole role : {panel_background, control_background}) {
    palette.set(role, theme.paper);
  }
  constexpr float menu = 1.043F;
  palette.set(menu_background, details::shade(theme.paper, menu));
  for (const ColorRole role : {panel_text, document_text, control_text,
                               list_item_text, menu_item_text, control_mark}) {
    palette.set(role, theme.ink);
  }
  palette.set(document_background, theme.field);
  palette.set(list_background, dark ? theme.field : hex(0xFAF9F7));
  for (const ColorRole role :
       {list_selected_background, menu_selected_background,
        menu_selected_border}) {
    palette.set(role, theme.chosen);
  }
  for (const ColorRole role :
       {list_selected_item_text, menu_selected_item_text}) {
    palette.set(role, theme.chosen_text);
  }
  palette.set(keyboard_navigation, theme.accent);
  palette.set(control_border,
              details::shade(theme.paper, details::factor::button_line));
  palette.set(scroll_bar_thumb, theme.paper);
  palette.set(status_bar, theme.accent);
  palette.set(window_tab, theme.title);
  palette.set(window_text,
              details::is_light(theme.title) ? hex(0x000000) : hex(0xFFFFFF));
  constexpr float frame = 0.249F;
  palette.set(window_border, details::shade(theme.paper, frame));
  palette.set(window_inactive_border, details::shade(theme.paper, frame));
  palette.set(window_inactive_tab, theme.paper);
  palette.set(window_inactive_text,
              dark ? hex(0xB4B0AA) : details::shade(theme.paper, frame));
  palette.set(tool_tip_background, hex(0xF5F5B5));
  palette.set(tool_tip_text, hex(0x000000));
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.4F;
  palette.set(control_highlight, strong.with_alpha(strong.a * highlight));

  // the theme has no colors for these
  const gfx::Color link = dark ? hex(0x8FA8FF) : hex(0x0000C0);
  for (const ColorRole role : {link_text, link_hover, link_active}) {
    palette.set(role, link);
  }
  palette.set(link_visited, dark ? hex(0xD08FD0) : hex(0x800080));
  palette.set(failure, dark ? hex(0xFF8A8A) : hex(0xB00020));
  return palette;
}

}  // namespace humanlook
