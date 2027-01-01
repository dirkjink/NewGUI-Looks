// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmentalook/menta_look.hpp>
#include <libmentalook/private/menta_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace mentalook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;

// A role and its color (docs/looks/menta-look.md, "Colors").
struct Role {
  ColorRole which;
  gfx::Color color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background, .color = hex(0xD4D4D4)},
    {.which = ColorRole::panel_text, .color = hex(0x2C2C2C)},
    {.which = ColorRole::document_background, .color = hex(0xF7F7F7)},
    {.which = ColorRole::document_text, .color = hex(0x2C2C2C)},
    {.which = ColorRole::control_background, .color = hex(0xE8E8E8)},
    {.which = ColorRole::control_text, .color = hex(0x2C2C2C)},
    {.which = ColorRole::control_border, .color = hex(0x989898)},
    // menus and lists; their selection follows from the accent
    {.which = ColorRole::menu_background, .color = hex(0xEAEAEA)},
    {.which = ColorRole::menu_item_text, .color = hex(0x2C2C2C)},
    {.which = ColorRole::list_background, .color = hex(0xF7F7F7)},
    {.which = ColorRole::list_item_text, .color = hex(0x2C2C2C)},
    // window frames
    {.which = ColorRole::window_tab, .color = hex(0xD4D4D4)},
    {.which = ColorRole::window_text, .color = hex(0x2C2C2C)},
    {.which = ColorRole::window_border, .color = hex(0x6A6A6A)},
    {.which = ColorRole::window_inactive_tab, .color = hex(0xD4D4D4)},
    {.which = ColorRole::window_inactive_text, .color = hex(0x7F7F7F)},
    {.which = ColorRole::window_inactive_border, .color = hex(0x7F7F7F)},
    // the rest
    {.which = ColorRole::scroll_bar_thumb, .color = hex(0xBABABA)},
    {.which = ColorRole::tool_tip_background, .color = hex(0xF5F5B5)},
    {.which = ColorRole::tool_tip_text, .color = hex(0x2C2C2C)},
    {.which = ColorRole::success, .color = hex(0x4E9A06)},
    {.which = ColorRole::failure, .color = hex(0xCC0000)},
});

// What belongs to the accent
constexpr details::Tint mark{
    .own = hex(0x6B8A4C), .tone = {.lightness = 0.624F, .saturation = 0.722F}};
constexpr details::Tint focus{
    .own = hex(0x18A569), .tone = {.lightness = 0.551F, .saturation = 1.86F}};
constexpr details::Tint link{
    .own = hex(0x61BF00), .tone = {.lightness = 0.557F, .saturation = 2.493F}};

}  // namespace

Palette menta_palette(bool /*dark*/, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Menta has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button). The theme has one
  // variant only.
  Palette palette = Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, role.color);
  }

  const gfx::Color base =
      accent.has_value() && accent->is_valid() ? *accent : details::green;
  for (const ColorRole role :
       {ColorRole::status_bar, ColorRole::menu_selected_background,
        ColorRole::menu_selected_border, ColorRole::list_selected_background}) {
    palette.set(role, base);
  }
  palette.set(ColorRole::keyboard_navigation, focus.of(base));
  palette.set(ColorRole::control_mark, mark.of(base));
  // NewGUI fills the bars of a list with this color and writes text over them;
  // it lets the row through, so that the text of a selected row can be read too
  constexpr float highlight = 0.35F;
  palette.set(ColorRole::control_highlight,
              base.with_alpha(base.a * highlight));
  for (const ColorRole role : {ColorRole::menu_selected_item_text,
                               ColorRole::list_selected_item_text}) {
    palette.set(role, details::text_on(base));
  }
  for (const ColorRole role :
       {ColorRole::link_text, ColorRole::link_hover, ColorRole::link_active,
        ColorRole::link_visited}) {
    palette.set(role, link.of(base));
  }
  return palette;
}

}  // namespace mentalook
