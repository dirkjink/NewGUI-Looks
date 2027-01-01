// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libambiancelook/ambiance_look.hpp>
#include <libambiancelook/private/ambiance_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace ambiancelook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;

// A role and its color (docs/looks/ambiance-look.md, "Colors").
struct Role {
  ColorRole which;
  gfx::Color color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background, .color = hex(0xF2F1F0)},
    {.which = ColorRole::panel_text, .color = hex(0x4C4C4C)},
    {.which = ColorRole::document_background, .color = hex(0xFFFFFF)},
    {.which = ColorRole::document_text, .color = hex(0x3C3C3C)},
    {.which = ColorRole::control_background, .color = hex(0xF6F5F4)},
    {.which = ColorRole::control_text, .color = hex(0x4C4C4C)},
    {.which = ColorRole::control_border, .color = hex(0xB7B7B7)},
    // menus, dark in the light theme, and lists; their selection follows from
    // the accent
    {.which = ColorRole::menu_background, .color = hex(0x41403B)},
    {.which = ColorRole::menu_item_text, .color = hex(0xDFDBD2)},
    {.which = ColorRole::list_background, .color = hex(0xFFFFFF)},
    {.which = ColorRole::list_item_text, .color = hex(0x3C3C3C)},
    // window frames
    {.which = ColorRole::window_tab, .color = hex(0x3C3B37)},
    {.which = ColorRole::window_text, .color = hex(0xDFDBD2)},
    {.which = ColorRole::window_border, .color = hex(0xADA9A5)},
    {.which = ColorRole::window_inactive_tab, .color = hex(0x3C3B37)},
    {.which = ColorRole::window_inactive_text, .color = hex(0x807D78)},
    {.which = ColorRole::window_inactive_border, .color = hex(0xADA9A5)},
    // the rest
    {.which = ColorRole::tool_tip_background, .color = hex(0x323232)},
    {.which = ColorRole::tool_tip_text, .color = hex(0xFFFFFF)},
    {.which = ColorRole::success, .color = hex(0x38B44A)},
    {.which = ColorRole::failure, .color = hex(0xDF382C)},
    // the theme's links are blue whatever is selected
    {.which = ColorRole::link_text, .color = hex(0x007AA6)},
    {.which = ColorRole::link_hover, .color = hex(0x007AA6)},
    {.which = ColorRole::link_active, .color = hex(0x007AA6)},
    {.which = ColorRole::link_visited, .color = hex(0x007AA6)},
});

// What belongs to the accent
constexpr details::Tint focus{
    .own = hex(0xD59C85), .tone = {.lightness = 1.116F, .saturation = 0.574F}};
constexpr details::Tint scroll_bar{
    .own = hex(0xF08F68), .tone = {.lightness = 1.11F, .saturation = 0.964F}};

}  // namespace

Palette ambiance_palette(bool /*dark*/,
                         const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Ambiance has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button). The theme has one
  // variant only.
  Palette palette = Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, role.color);
  }

  const gfx::Color base =
      accent.has_value() && accent->is_valid() ? *accent : details::orange;
  for (const ColorRole role :
       {ColorRole::status_bar, ColorRole::menu_selected_background,
        ColorRole::menu_selected_border, ColorRole::list_selected_background}) {
    palette.set(role, base);
  }
  palette.set(ColorRole::keyboard_navigation, focus.of(base));
  palette.set(ColorRole::scroll_bar_thumb, scroll_bar.of(base));
  // the signs lie on the accent
  palette.set(ColorRole::control_mark, details::text_on(base));
  // NewGUI fills the bars of a list with this color and writes text over them;
  // it lets the row through, so that the text of a selected row can be read too
  constexpr float highlight = 0.35F;
  palette.set(ColorRole::control_highlight,
              base.with_alpha(base.a * highlight));
  for (const ColorRole role : {ColorRole::menu_selected_item_text,
                               ColorRole::list_selected_item_text}) {
    palette.set(role, details::text_on(base));
  }
  return palette;
}

}  // namespace ambiancelook
