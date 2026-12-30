// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboceandreamlook/ocean_dream_look.hpp>
#include <liboceandreamlook/private/ocean_dream_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace oceandreamlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette ocean_dream_palette(bool dark,
                            const std::optional<gfx::Color>& accent) {
  using details::hex;
  using enum ColorRole;
  // the blue of chosen rows, or the system's accent
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color active = given ? accent->with_alpha(1) : details::water;
  const details::Theme theme =
      details::make_theme(hex(dark ? 0x3C3C38 : 0xEEEEE0), active);

  // NewGUI's colors for the roles Ocean Dream has no counterpart for (the
  // desktop, shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const ColorRole role :
       {panel_background, control_background, menu_background}) {
    palette.set(role, theme.paper);
  }
  for (const ColorRole role : {panel_text, control_text, menu_item_text,
                               document_text, list_item_text}) {
    palette.set(role, theme.ink);
  }
  // the frame is a picture of its own, the same in dark windows
  palette.set(window_text, details::black);
  palette.set(window_inactive_text, details::white);
  for (const ColorRole role : {document_background, list_background}) {
    palette.set(role, theme.field);
  }
  palette.set(tool_tip_background, theme.paper);
  palette.set(tool_tip_text, theme.ink);
  for (const ColorRole role :
       {status_bar, scroll_bar_thumb, list_selected_background,
        menu_selected_background, menu_selected_border, control_mark,
        keyboard_navigation}) {
    palette.set(role, active);
  }
  palette.set(list_selected_item_text, details::text_on(active));
  palette.set(menu_selected_item_text, details::text_on(active));
  for (const ColorRole role : {window_tab, window_inactive_tab}) {
    palette.set(role, hex(0x247EB2));
  }
  for (const ColorRole role : {window_border, window_inactive_border}) {
    palette.set(role, hex(0x2D2D2D));
  }
  palette.set(control_border, theme.line);
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.4F;
  palette.set(control_highlight, active.with_alpha(highlight));

  // Ocean Dream has no colors for these
  const gfx::Color link = hex(dark ? 0x9DB4FF : 0x0000C0);
  for (const ColorRole role : {link_text, link_hover, link_active}) {
    palette.set(role, link);
  }
  palette.set(link_visited, hex(dark ? 0xD8A0D8 : 0x800080));
  palette.set(failure, hex(dark ? 0xFF8A8A : 0xB00020));
  return palette;
}

}  // namespace oceandreamlook
