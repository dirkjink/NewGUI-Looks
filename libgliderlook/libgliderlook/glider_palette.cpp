// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgliderlook/glider_look.hpp>
#include <libgliderlook/private/glider_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace gliderlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette glider_palette(bool dark, const std::optional<gfx::Color>& accent) {
  using details::hex;
  using enum ColorRole;
  // the blue of chosen rows, or the system's accent
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color active = given ? accent->with_alpha(1) : details::steel;
  const details::Theme theme =
      details::make_theme(hex(dark ? 0x3C3C3C : 0xEAE8E3), active);

  // NewGUI's colors for the roles Glider has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const ColorRole role :
       {panel_background, control_background, menu_background}) {
    palette.set(role, theme.paper);
  }
  for (const ColorRole role : {panel_text, control_text, menu_item_text,
                               document_text, list_item_text, control_mark}) {
    palette.set(role, theme.ink);
  }
  for (const ColorRole role : {document_background, list_background}) {
    palette.set(role, theme.field);
  }
  // the same in dark windows
  palette.set(tool_tip_background, hex(0xFFF1BE));
  palette.set(tool_tip_text, details::black);
  for (const ColorRole role :
       {status_bar, scroll_bar_thumb, list_selected_background,
        menu_selected_background, menu_selected_border, keyboard_navigation,
        window_tab}) {
    palette.set(role, active);
  }
  for (const ColorRole role :
       {list_selected_item_text, menu_selected_item_text, window_text}) {
    palette.set(role, details::text_on(active));
  }
  // without the focus the frame has the color of windows, and its title is a
  // mixture of that and the text
  constexpr float pale = 0.6F;
  palette.set(window_inactive_tab, theme.paper);
  palette.set(window_inactive_text, details::mix(theme.ink, theme.paper, pale));
  for (const ColorRole role : {window_border, window_inactive_border}) {
    palette.set(role, details::black);
  }
  palette.set(control_border, details::field_face(theme, false).dark);
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.4F;
  palette.set(control_highlight, active.with_alpha(highlight));

  // Glider has no colors for these
  const gfx::Color link = hex(dark ? 0x9DB4FF : 0x0000C0);
  for (const ColorRole role : {link_text, link_hover, link_active}) {
    palette.set(role, link);
  }
  palette.set(link_visited, hex(dark ? 0xD8A0D8 : 0x800080));
  palette.set(failure, hex(dark ? 0xFF8A8A : 0xB00020));
  return palette;
}

}  // namespace gliderlook
