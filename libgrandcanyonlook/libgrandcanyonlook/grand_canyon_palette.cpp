// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgrandcanyonlook/grand_canyon_look.hpp>
#include <libgrandcanyonlook/private/grand_canyon_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace grandcanyonlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette grand_canyon_palette(bool dark,
                             const std::optional<gfx::Color>& accent) {
  using details::hex;
  using enum ColorRole;
  // the rose of chosen rows, or the system's accent
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color active = given ? accent->with_alpha(1) : details::dust;
  const details::Theme theme =
      details::make_theme(hex(dark ? 0x3A3934 : 0xEEEEE0), active);

  // NewGUI's colors for the roles Grand Canyon has no counterpart for (the
  // desktop, shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const ColorRole role :
       {panel_background, control_background, menu_background}) {
    palette.set(role, theme.paper);
  }
  for (const ColorRole role :
       {panel_text, control_text, menu_item_text, menu_selected_item_text,
        document_text, list_item_text, window_text}) {
    palette.set(role, theme.ink);
  }
  palette.set(window_inactive_text, hex(dark ? 0xB9B0A5 : 0x6C6156));
  for (const ColorRole role : {document_background, list_background}) {
    palette.set(role, theme.field);
  }
  palette.set(tool_tip_background, theme.paper);
  palette.set(tool_tip_text, theme.ink);
  for (const ColorRole role :
       {status_bar, scroll_bar_thumb, list_selected_background, control_mark,
        keyboard_navigation}) {
    palette.set(role, active);
  }
  palette.set(list_selected_item_text, details::text_on(active));
  // surfaces in one color, for what NewGUI draws itself
  const details::Shell item = details::rose_shell(theme);
  palette.set(menu_selected_background, item.middle);
  palette.set(menu_selected_border, item.line);
  const gfx::Color title = details::title_faces(theme).lower.colors[1];
  for (const ColorRole role : {window_tab, window_inactive_tab}) {
    palette.set(role, title);
  }
  for (const ColorRole role : {window_border, window_inactive_border}) {
    palette.set(role, details::frame_line(theme));
  }
  palette.set(control_border, details::sand_shell(theme).line);
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.4F;
  palette.set(control_highlight, active.with_alpha(highlight));

  // Grand Canyon has no colors for these
  const gfx::Color link = hex(dark ? 0x9DB4FF : 0x0000C0);
  for (const ColorRole role : {link_text, link_hover, link_active}) {
    palette.set(role, link);
  }
  palette.set(link_visited, hex(dark ? 0xD8A0D8 : 0x800080));
  palette.set(failure, hex(dark ? 0xFF8A8A : 0xB00020));
  return palette;
}

}  // namespace grandcanyonlook
