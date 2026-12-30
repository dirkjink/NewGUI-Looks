// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowmakerlook/private/windowmaker_colors.hpp>
#include <libwindowmakerlook/windowmaker_look.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace windowmakerlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette windowmaker_palette(bool dark,
                            const std::optional<gfx::Color>& accent) {
  using details::hex;
  using enum ColorRole;
  // the red of the title bar, or the system's accent
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color title = given ? *accent : hex(0x850B22);
  const gfx::Color paper = dark ? hex(0x3A383A) : hex(0xAEAAAE);
  const details::Theme theme = details::make_theme(paper);
  const gfx::Color own_done = dark ? theme.light : theme.shadow;
  const gfx::Color done = given ? *accent : own_done;

  // NewGUI's colors for the roles Window Maker has no counterpart for (the
  // desktop, shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const ColorRole role :
       {panel_background, control_background, list_background}) {
    palette.set(role, theme.paper);
  }
  for (const ColorRole role :
       {panel_text, document_text, control_text, list_item_text, menu_item_text,
        control_mark, keyboard_navigation}) {
    palette.set(role, theme.ink);
  }
  palette.set(document_background, theme.field);
  palette.set(menu_background, dark ? hex(0x4A4440) : hex(0xC6B9AE));
  for (const ColorRole role :
       {list_selected_background, menu_selected_background,
        menu_selected_border, tool_tip_background}) {
    palette.set(role, theme.chosen);
  }
  for (const ColorRole role :
       {list_selected_item_text, menu_selected_item_text, tool_tip_text}) {
    palette.set(role, theme.chosen_text);
  }
  palette.set(control_border, theme.shadow);
  palette.set(scroll_bar_thumb, theme.paper);
  palette.set(status_bar, done);
  palette.set(window_border, hex(0x000000));
  palette.set(window_inactive_border, hex(0x000000));
  palette.set(window_tab, title);
  palette.set(window_text,
              details::is_light(title) ? hex(0x000000) : hex(0xFFFFFF));
  palette.set(window_inactive_tab, dark ? hex(0x6B645C) : hex(0xC6B9AE));
  palette.set(window_inactive_text, dark ? hex(0xD0D0D0) : hex(0x000000));
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.4F;
  palette.set(control_highlight, done.with_alpha(done.a * highlight));

  // Window Maker has no colors for these
  const gfx::Color link = dark ? hex(0x8FA8FF) : hex(0x0000C0);
  for (const ColorRole role : {link_text, link_hover, link_active}) {
    palette.set(role, link);
  }
  palette.set(link_visited, dark ? hex(0xD08FD0) : hex(0x800080));
  palette.set(failure, dark ? hex(0xFF8A8A) : hex(0xB00020));
  return palette;
}

}  // namespace windowmakerlook
