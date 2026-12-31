// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde1look/kde1_look.hpp>
#include <libkde1look/private/kde1_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace kde1look {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette kde1_palette(bool dark, const std::optional<gfx::Color>& accent) {
  using details::hex;
  using enum ColorRole;
  // docs/looks/kde1-look.md, "Colors": the light ones are KDE's own, the dark
  // ones the look's. The navy would hardly stand out from a dark window.
  const gfx::Color own = dark ? hex(0x3050B0) : hex(0x000080);
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color chosen = given ? *accent : own;
  const gfx::Color chosen_text = details::text_on(chosen);
  const gfx::Color paper = dark ? hex(0x3C3C3C) : hex(0xC0C0C0);
  const gfx::Color field = dark ? hex(0x262626) : hex(0xFFFFFF);
  const gfx::Color ink = dark ? hex(0xE6E6E6) : hex(0x000000);

  // NewGUI's colors for the roles KDE has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const ColorRole role :
       {panel_background, control_background, menu_background, scroll_bar_thumb,
        window_border, window_inactive_border, window_inactive_tab}) {
    palette.set(role, paper);
  }
  for (const ColorRole role :
       {panel_text, document_text, control_text, list_item_text, menu_item_text,
        control_mark, keyboard_navigation}) {
    palette.set(role, ink);
  }
  for (const ColorRole role : {document_background, list_background}) {
    palette.set(role, field);
  }
  for (const ColorRole role :
       {list_selected_background, menu_selected_background,
        menu_selected_border, window_tab, status_bar}) {
    palette.set(role, chosen);
  }
  for (const ColorRole role :
       {list_selected_item_text, menu_selected_item_text, window_text}) {
    palette.set(role, chosen_text);
  }
  palette.set(control_border, details::shades_of(paper).shade);
  palette.set(window_inactive_text, dark ? hex(0xB0B0B0) : hex(0x808080));
  palette.set(tool_tip_background, hex(0xFFFFDC));
  palette.set(tool_tip_text, hex(0x000000));
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.4F;
  palette.set(control_highlight, chosen.with_alpha(chosen.a * highlight));

  // KDE has no colors for these
  const gfx::Color link = dark ? hex(0x8FA8FF) : hex(0x0000C0);
  for (const ColorRole role : {link_text, link_hover, link_active}) {
    palette.set(role, link);
  }
  palette.set(link_visited, dark ? hex(0xD08FD0) : hex(0x800080));
  palette.set(failure, dark ? hex(0xFF8A8A) : hex(0xB00020));
  return palette;
}

}  // namespace kde1look
