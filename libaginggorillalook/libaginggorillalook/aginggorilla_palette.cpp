// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libaginggorillalook/aginggorilla_look.hpp>
#include <libaginggorillalook/private/aginggorilla_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace aginggorillalook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette aginggorilla_palette(bool dark,
                             const std::optional<gfx::Color>& accent) {
  using details::hex;
  using enum ColorRole;
  // the gold of the round buttons, or the system's accent
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color active = given ? *accent : details::gold;
  const gfx::Color paper = dark ? hex(0x3C3C3C) : hex(0xDCDAD5);
  const details::Theme theme = details::make_theme(paper);

  // NewGUI's colors for the roles AgingGorilla has no counterpart for (the
  // desktop, shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  palette.set(panel_background, theme.paper);
  palette.set(control_background, theme.paper);
  palette.set(menu_background, theme.paper);
  palette.set(window_inactive_text, hex(0xBEBEBE));
  for (const ColorRole role : {panel_text, control_text, menu_item_text,
                               document_text, list_item_text}) {
    palette.set(role, theme.ink);
  }
  for (const ColorRole role : {document_background, list_background}) {
    palette.set(role, theme.field);
  }
  palette.set(tool_tip_background, theme.field);
  palette.set(tool_tip_text, theme.ink);
  palette.set(status_bar, active);
  // the stripes behind the title, in one color
  constexpr float half = 0.5F;
  const gfx::Color title =
      details::mix(details::slate, details::light_slate, half);
  for (const ColorRole role :
       {window_tab, window_inactive_tab, list_selected_background,
        menu_selected_background, menu_selected_border}) {
    palette.set(role, title);
  }
  for (const ColorRole role :
       {window_text, list_selected_item_text, menu_selected_item_text}) {
    palette.set(role, details::white);
  }
  for (const ColorRole role : {control_mark, keyboard_navigation}) {
    palette.set(role, details::mark_on(theme, active));
  }
  for (const ColorRole role : {control_border, window_border}) {
    palette.set(role, theme.line);
  }
  palette.set(window_inactive_border, theme.paper);
  palette.set(scroll_bar_thumb, active);
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.4F;
  palette.set(control_highlight,
              palette.get(status_bar).with_alpha(active.a * highlight));

  // AgingGorilla has no colors for these
  const gfx::Color link = dark ? hex(0x8FA8FF) : hex(0x0000C0);
  for (const ColorRole role : {link_text, link_hover, link_active}) {
    palette.set(role, link);
  }
  palette.set(link_visited, dark ? hex(0xD08FD0) : hex(0x800080));
  palette.set(failure, dark ? hex(0xFF8A8A) : hex(0xB00020));
  return palette;
}

}  // namespace aginggorillalook
