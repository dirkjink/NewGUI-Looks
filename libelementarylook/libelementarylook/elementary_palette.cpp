// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libelementarylook/elementary_look.hpp>
#include <libelementarylook/private/elementary_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace elementarylook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;
using details::Shade;

// A role and its color (docs/looks/elementary-look.md, "Colors").
struct Role {
  ColorRole which;
  Shade color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .color = {.light = hex(0xFAFAFA), .dark = hex(0x333333)}},
    {.which = ColorRole::panel_text,
     .color = {.light = hex(0x333333), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::document_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x3A3A3A)}},
    {.which = ColorRole::document_text,
     .color = {.light = hex(0x333333), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::control_background,
     .color = {.light = hex(0xFAFAFA), .dark = hex(0x444444)}},
    {.which = ColorRole::control_text,
     .color = {.light = hex(0x333333), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::control_border,
     .color = {.light = hex(0xC8C8C8), .dark = hex(0x242424)}},
    {.which = ColorRole::control_mark,
     .color = {.light = hex(0x333333), .dark = hex(0xFFFFFF)}},
    // menus
    {.which = ColorRole::menu_background,
     .color = {.light = hex(0xFAFAFA), .dark = hex(0x333333)}},
    {.which = ColorRole::menu_item_text,
     .color = {.light = hex(0x333333), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::menu_selected_background,
     .color = {.light = hex(0xDCDCDC), .dark = hex(0x515151)}},
    {.which = ColorRole::menu_selected_border,
     .color = {.light = hex(0xDCDCDC), .dark = hex(0x515151)}},
    {.which = ColorRole::menu_selected_item_text,
     .color = {.light = hex(0x333333), .dark = hex(0xFFFFFF)}},
    // lists, whose selection is gray
    {.which = ColorRole::list_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x3A3A3A)}},
    {.which = ColorRole::list_item_text,
     .color = {.light = hex(0x333333), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::list_selected_background,
     .color = {.light = hex(0xE0E0E0), .dark = hex(0x575757)}},
    {.which = ColorRole::list_selected_item_text,
     .color = {.light = hex(0x333333), .dark = hex(0xFFFFFF)}},
    // window frames
    {.which = ColorRole::window_tab,
     .color = {.light = hex(0xE2E2E2), .dark = hex(0x2F2F2F)}},
    {.which = ColorRole::window_text,
     .color = {.light = hex(0x333333), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::window_border,
     .color = {.light = hex(0xC8C8C8), .dark = hex(0x0D0D0D)}},
    {.which = ColorRole::window_inactive_tab,
     .color = {.light = hex(0xEAEAEA), .dark = hex(0x393939)}},
    {.which = ColorRole::window_inactive_text,
     .color = {.light = hex(0x333333), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::window_inactive_border,
     .color = {.light = hex(0xC8C8C8), .dark = hex(0x0D0D0D)}},
    // the rest
    {.which = ColorRole::scroll_bar_thumb,
     .color = {.light = hex(0x828282), .dark = hex(0xBFBFBF)}},
    {.which = ColorRole::tool_tip_background,
     .color = {.light = hex(0x303030), .dark = hex(0x1C1C1C)}},
    {.which = ColorRole::tool_tip_text,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::success,
     .color = {.light = hex(0x3A9104), .dark = hex(0x9BDB4D)}},
    {.which = ColorRole::failure,
     .color = {.light = hex(0xC6262E), .dark = hex(0xED5353)}},
});

// The color of links on blueberry, and how much darker than another accent
// they are.
constexpr Shade blueberry_link{.light = hex(0x2684D6), .dark = hex(0x5FABF4)};
constexpr float link_factor = 0.76F;

}  // namespace

Palette elementary_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles elementary has no counterpart for (the
  // desktop, shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.color.dark : role.color.light);
  }

  const gfx::Color own = details::blueberry.for_palette(palette);
  const gfx::Color base =
      accent.has_value() && accent->is_valid() ? *accent : own;
  for (const ColorRole role :
       {ColorRole::control_highlight, ColorRole::status_bar,
        ColorRole::keyboard_navigation}) {
    palette.set(role, base);
  }
  gfx::Color link = blueberry_link.for_palette(palette);
  if (base != own) {
    link = dark ? base : details::darker(base, link_factor);
  }
  for (const ColorRole role :
       {ColorRole::link_text, ColorRole::link_hover, ColorRole::link_active,
        ColorRole::link_visited}) {
    palette.set(role, link);
  }
  return palette;
}

}  // namespace elementarylook
