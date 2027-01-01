// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmintlook/mint_look.hpp>
#include <libmintlook/private/mint_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace mintlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;
using details::Shade;

// A role and its color (docs/looks/mint-look.md, "Colors").
struct Role {
  ColorRole which;
  Shade color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .color = {.light = hex(0xF5F5F5), .dark = hex(0x383838)}},
    {.which = ColorRole::panel_text,
     .color = {.light = hex(0x202020), .dark = hex(0xE5E5E5)}},
    {.which = ColorRole::document_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x404040)}},
    {.which = ColorRole::document_text,
     .color = {.light = hex(0x303030), .dark = hex(0xDADADA)}},
    {.which = ColorRole::control_background,
     .color = {.light = hex(0xFAFAFA), .dark = hex(0x454545)}},
    {.which = ColorRole::control_text,
     .color = {.light = hex(0x212121), .dark = hex(0xE6E6E6)}},
    {.which = ColorRole::control_border,
     .color = {.light = hex(0xC7C7C7), .dark = hex(0x292929)}},
    {.which = ColorRole::control_mark,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x2B303B)}},
    // menus
    {.which = ColorRole::menu_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x383838)}},
    {.which = ColorRole::menu_item_text,
     .color = {.light = hex(0x212121), .dark = hex(0xE5E5E5)}},
    {.which = ColorRole::menu_selected_background,
     .color = {.light = hex(0xE6E6E6), .dark = hex(0x4C4C4C)}},
    {.which = ColorRole::menu_selected_border,
     .color = {.light = hex(0xE6E6E6), .dark = hex(0x4C4C4C)}},
    {.which = ColorRole::menu_selected_item_text,
     .color = {.light = hex(0x1E1E1E), .dark = hex(0xE8E8E8)}},
    // lists
    {.which = ColorRole::list_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x404040)}},
    {.which = ColorRole::list_item_text,
     .color = {.light = hex(0x303030), .dark = hex(0xDADADA)}},
    {.which = ColorRole::list_selected_item_text,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0xFFFFFF)}},
    // links, which the theme does not derive from the accent
    {.which = ColorRole::link_text,
     .color = {.light = hex(0x5294E2), .dark = hex(0x5294E2)}},
    {.which = ColorRole::link_hover,
     .color = {.light = hex(0x5294E2), .dark = hex(0x5294E2)}},
    {.which = ColorRole::link_active,
     .color = {.light = hex(0x5294E2), .dark = hex(0x5294E2)}},
    {.which = ColorRole::link_visited,
     .color = {.light = hex(0x5294E2), .dark = hex(0x5294E2)}},
    // window frames
    {.which = ColorRole::window_tab,
     .color = {.light = hex(0xE8E8E8), .dark = hex(0x2B2B2B)}},
    {.which = ColorRole::window_text,
     .color = {.light = hex(0x1E1E1E), .dark = hex(0xE4E4E4)}},
    {.which = ColorRole::window_border,
     .color = {.light = hex(0xC7C7C7), .dark = hex(0x292929)}},
    {.which = ColorRole::window_inactive_tab,
     .color = {.light = hex(0xE8E8E8), .dark = hex(0x2B2B2B)}},
    {.which = ColorRole::window_inactive_text,
     .color = {.light = hex(0x7B7B7B), .dark = hex(0x8F8F8F)}},
    {.which = ColorRole::window_inactive_border,
     .color = {.light = hex(0xC7C7C7), .dark = hex(0x292929)}},
    // the rest
    {.which = ColorRole::scroll_bar_thumb,
     .color = {.light = hex(0xA7A7A7), .dark = hex(0x787878)}},
    {.which = ColorRole::tool_tip_text,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::success,
     .color = {.light = hex(0x6DB442), .dark = hex(0x6DB442)}},
    {.which = ColorRole::failure,
     .color = {.light = hex(0xFC4138), .dark = hex(0xFC4138)}},
});

}  // namespace

Palette mint_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Mint has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.color.dark : role.color.light);
  }

  const gfx::Color base =
      accent.has_value() && accent->is_valid() ? *accent : details::mint_accent;
  palette.set(ColorRole::control_highlight, base);
  palette.set(ColorRole::status_bar, base);
  palette.set(ColorRole::list_selected_background, base);
  palette.set(ColorRole::keyboard_navigation, base);
  // a tool tip is the accent, a little darker and not quite opaque
  constexpr float shaded = 0.05F;
  constexpr float opacity = 0.95F;
  palette.set(
      ColorRole::tool_tip_background,
      details::over(
          details::over(hex(0x000000, shaded), base).with_alpha(opacity),
          palette.get(ColorRole::panel_background)));
  return palette;
}

}  // namespace mintlook
