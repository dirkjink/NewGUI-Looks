// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwaimealook/private/waimea_colors.hpp>
#include <libwaimealook/waimea_look.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace waimealook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette waimea_palette(bool dark, const std::optional<gfx::Color>& accent) {
  using details::hex;
  using enum ColorRole;
  // the blue of what is active, or the system's accent
  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color active = given ? *accent : details::blue;
  const gfx::Color on_active = details::text_on(active);
  const gfx::Color paper = dark ? hex(0x2B2B2B) : hex(0xDFDFDF);
  const details::Theme theme = details::make_theme(paper);

  // NewGUI's colors for the roles Waimea has no counterpart for (the
  // desktop, shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  palette.set(panel_background, theme.paper);
  constexpr float middle = 0.5F;
  const auto middle_of = [](const details::Face& face) {
    return details::color_at(face, middle, middle);
  };
  palette.set(control_background, middle_of(details::button_face(theme)));
  // as over Waimea's desktop; where NewGUI can, that itself shows through
  const gfx::Color menu = details::menu_tint(theme);
  palette.set(menu_background,
              details::mix(details::behind(active), menu, menu.a));
  palette.set(window_inactive_text, dark ? hex(0xB8B8B8) : hex(0x222222));
  for (const ColorRole role : {panel_text, control_text, menu_item_text,
                               document_text, list_item_text}) {
    palette.set(role, theme.ink);
  }
  for (const ColorRole role : {document_background, list_background}) {
    palette.set(role, theme.field);
  }
  palette.set(tool_tip_background, theme.field);
  palette.set(tool_tip_text, theme.ink);
  palette.set(window_tab, active);
  palette.set(window_text, on_active);
  palette.set(status_bar, given ? active : details::green);
  // nearly black at the left, whatever the accent
  const gfx::Color chosen =
      details::color_at(details::chosen_face(active), 0, 0);
  for (const ColorRole role :
       {list_selected_background, menu_selected_background,
        menu_selected_border}) {
    palette.set(role, chosen);
  }
  for (const ColorRole role :
       {list_selected_item_text, menu_selected_item_text}) {
    palette.set(role, hex(0xFFFFFF));
  }
  for (const ColorRole role : {control_mark, keyboard_navigation}) {
    palette.set(role, details::mark_on(theme, active));
  }
  for (const ColorRole role :
       {control_border, window_border, window_inactive_border}) {
    palette.set(role, theme.line);
  }
  palette.set(scroll_bar_thumb, middle_of(details::grip_face()));
  palette.set(window_inactive_tab,
              middle_of(details::title_face(theme, active, false)));
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.4F;
  palette.set(control_highlight,
              palette.get(status_bar).with_alpha(active.a * highlight));

  // Waimea has no colors for these
  const gfx::Color link = dark ? hex(0x8FA8FF) : hex(0x0000C0);
  for (const ColorRole role : {link_text, link_hover, link_active}) {
    palette.set(role, link);
  }
  palette.set(link_visited, dark ? hex(0xD08FD0) : hex(0x800080));
  palette.set(failure, dark ? hex(0xFF8A8A) : hex(0xB00020));
  return palette;
}

}  // namespace waimealook
