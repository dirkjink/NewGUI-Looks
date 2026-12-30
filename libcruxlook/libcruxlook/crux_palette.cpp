// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcruxlook/crux_look.hpp>
#include <libcruxlook/private/crux_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <cstdint>
#include <optional>

namespace cruxlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette crux_palette(bool dark, const std::optional<gfx::Color>& accent) {
  using details::hex;
  using enum ColorRole;
  // the blue-green of the theme, or the system's accent
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color strong = given ? *accent : hex(0x508083);
  const details::Theme theme =
      details::make_theme(dark ? hex(0x3C3C3C) : hex(0xDDDDDD), strong);
  const gfx::Color on_strong =
      details::is_light(strong) ? hex(0x000000) : hex(0xFFFFFF);

  // NewGUI's colors for the roles GTK has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const ColorRole role : {panel_background, control_background,
                               menu_background, scroll_bar_thumb}) {
    palette.set(role, theme.paper);
  }
  for (const ColorRole role : {panel_text, document_text, control_text,
                               list_item_text, menu_item_text, control_mark}) {
    palette.set(role, theme.ink);
  }
  palette.set(document_background, theme.field);
  palette.set(list_background, theme.field);
  for (const ColorRole role :
       {list_selected_background, menu_selected_background,
        menu_selected_border, keyboard_navigation, status_bar, window_tab}) {
    palette.set(role, strong);
  }
  for (const ColorRole role : {menu_selected_item_text, window_text}) {
    palette.set(role, on_strong);
  }
  // the theme keeps the text of lists black, which suits all but dark accents
  constexpr float darkest = 0.42F;
  const float seen =
      (0.3F * strong.r) + (0.59F * strong.g) + (0.11F * strong.b);
  palette.set(list_selected_item_text,
              !dark && seen > darkest ? theme.ink : on_strong);
  palette.set(control_border, hex(0x000000));
  palette.set(window_border, hex(0x000000));
  constexpr std::uint8_t pale_line = 0x66;
  constexpr std::uint8_t pale_bar = 0xBE;
  palette.set(window_inactive_border, details::metal(theme, pale_line));
  palette.set(window_inactive_tab, details::metal(theme, pale_bar));
  palette.set(window_inactive_text, dark ? hex(0xB4B4B4) : hex(0xFFFFFF));
  palette.set(tool_tip_background, theme.paper);
  palette.set(tool_tip_text, theme.ink);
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

}  // namespace cruxlook
