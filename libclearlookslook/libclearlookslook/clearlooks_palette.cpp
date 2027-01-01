// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libclearlookslook/clearlooks_look.hpp>
#include <libclearlookslook/private/clearlooks_colors.hpp>
#include <libclearlookslook/private/clearlooks_drawing.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace clearlookslook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;

// A role and its color (docs/looks/clearlooks-look.md, "Colors").
struct Role {
  ColorRole which;
  gfx::Color color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background, .color = hex(0xEDECEB)},
    {.which = ColorRole::panel_text, .color = hex(0x1A1A1A)},
    {.which = ColorRole::document_background, .color = hex(0xFFFFFF)},
    {.which = ColorRole::document_text, .color = hex(0x1A1A1A)},
    {.which = ColorRole::control_background, .color = hex(0xEDECEB)},
    {.which = ColorRole::control_text, .color = hex(0x1A1A1A)},
    {.which = ColorRole::control_border, .color = hex(0x918E8C)},
    // menus and lists, whose selection follows from the accent
    {.which = ColorRole::menu_background, .color = hex(0xFFFFFF)},
    {.which = ColorRole::menu_item_text, .color = hex(0x000000)},
    {.which = ColorRole::list_background, .color = hex(0xFFFFFF)},
    {.which = ColorRole::list_item_text, .color = hex(0x1A1A1A)},
    // window frames, where the active title bar has the accent
    {.which = ColorRole::window_border, .color = hex(0x6D6A68)},
    {.which = ColorRole::window_inactive_tab, .color = hex(0xDDDBD9)},
    {.which = ColorRole::window_inactive_text, .color = hex(0x6B6A6A)},
    {.which = ColorRole::window_inactive_border, .color = hex(0x85827E)},
    // the rest
    // the signs lie on white or on a pale tone
    {.which = ColorRole::control_mark, .color = hex(0x1A1A1A)},
    {.which = ColorRole::tool_tip_background, .color = hex(0xF5F5B5)},
    {.which = ColorRole::tool_tip_text, .color = hex(0x000000)},
    {.which = ColorRole::failure, .color = hex(0xCC0000)},
    // the theme only underlines its links
    {.which = ColorRole::link_text, .color = hex(0x1A1A1A)},
    {.which = ColorRole::link_hover, .color = hex(0x1A1A1A)},
    {.which = ColorRole::link_active, .color = hex(0x1A1A1A)},
    {.which = ColorRole::link_visited, .color = hex(0x1A1A1A)},
});

}  // namespace

Palette clearlooks_palette(bool /*dark*/,
                           const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Clearlooks has no counterpart for (the
  // desktop, shine and shadow, the pulse of a default button). The theme has
  // one variant only.
  Palette palette = Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, role.color);
  }

  const gfx::Color base =
      accent.has_value() && accent->is_valid() ? *accent : details::blue;
  for (const ColorRole role :
       {ColorRole::status_bar, ColorRole::menu_selected_background,
        ColorRole::menu_selected_border, ColorRole::list_selected_background,
        ColorRole::scroll_bar_thumb, ColorRole::window_tab}) {
    palette.set(role, base);
  }
  palette.set(ColorRole::keyboard_navigation, details::focus_line.of(base));
  // NewGUI fills the bars of a list with this color and writes text over them;
  // it lets the row through, so that the text of a selected row can be read too
  constexpr float highlight = 0.35F;
  palette.set(ColorRole::control_highlight,
              base.with_alpha(base.a * highlight));
  for (const ColorRole role :
       {ColorRole::menu_selected_item_text, ColorRole::list_selected_item_text,
        ColorRole::window_text}) {
    palette.set(role, details::text_on(base));
  }
  return palette;
}

}  // namespace clearlookslook
