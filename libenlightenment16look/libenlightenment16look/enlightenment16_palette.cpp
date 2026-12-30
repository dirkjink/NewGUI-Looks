// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenment16look/enlightenment16_look.hpp>
#include <libenlightenment16look/private/enlightenment16_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace enlightenment16look {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette enlightenment16_palette(bool dark,
                                const std::optional<gfx::Color>& accent) {
  using details::hex;
  using enum ColorRole;
  // the blue of an active title bar, or the system's accent; the look makes the
  // other shades from it
  const gfx::Color own = dark ? hex(0x5E6B80) : hex(0xB3BBC7);
  const gfx::Color base =
      accent.has_value() && accent->is_valid() ? *accent : own;
  const gfx::Color on_base = details::text_on(base);
  const gfx::Color paper = dark ? hex(0x3E4043) : hex(0xF4F3F2);
  const details::Theme theme = details::make_theme(paper);

  // NewGUI's colors for the roles Enlightenment has no counterpart for (the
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
    palette.set(role, theme.paper);
  }
  // chosen rows, as the buttons of a window under the mouse
  constexpr float flat = 1.069F;
  palette.set(list_selected_background, details::shade(base, flat));
  palette.set(status_bar, base);
  palette.set(control_mark, theme.sign);
  // a shade that differs from the windows
  constexpr float deep = 0.6F;
  constexpr float bright = 1.5F;
  palette.set(keyboard_navigation,
              details::shade(base, theme.dark ? bright : deep));
  for (const ColorRole role : {list_selected_item_text, window_text}) {
    palette.set(role, on_base);
  }
  palette.set(menu_selected_background, theme.item_bottom);
  palette.set(menu_selected_border, theme.edge);
  palette.set(menu_selected_item_text, theme.ink);
  palette.set(control_border, theme.line);
  palette.set(scroll_bar_thumb, theme.paper);
  palette.set(window_border, theme.line);
  palette.set(window_inactive_border, theme.line);
  palette.set(window_tab, base);
  palette.set(window_inactive_tab, theme.idle_bottom);
  palette.set(window_inactive_text, dark ? theme.gray : hex(0x808080));
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.7F;
  palette.set(control_highlight, base.with_alpha(base.a * highlight));

  // Enlightenment has no colors for these
  const gfx::Color link = dark ? hex(0x8FA8FF) : hex(0x0000C0);
  for (const ColorRole role : {link_text, link_hover, link_active}) {
    palette.set(role, link);
  }
  palette.set(link_visited, dark ? hex(0xD08FD0) : hex(0x800080));
  palette.set(failure, dark ? hex(0xFF8A8A) : hex(0xB00020));
  return palette;
}

}  // namespace enlightenment16look
