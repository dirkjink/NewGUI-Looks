// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnumixlook/numix_look.hpp>
#include <libnumixlook/private/numix_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace numixlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;
using details::Shade;

// A role and its color (docs/looks/numix-look.md, "Colors").
struct Role {
  ColorRole which;
  Shade color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .color = {.light = hex(0xDEDEDE), .dark = hex(0x444444)}},
    {.which = ColorRole::panel_text,
     .color = {.light = hex(0x555555), .dark = hex(0xDDDDDD)}},
    {.which = ColorRole::document_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x333333)}},
    {.which = ColorRole::document_text,
     .color = {.light = hex(0x333333), .dark = hex(0xEEEEEE)}},
    {.which = ColorRole::control_background,
     .color = {.light = hex(0xF0F0F0), .dark = hex(0x525252)}},
    {.which = ColorRole::control_text,
     .color = {.light = hex(0x555555), .dark = hex(0xDDDDDD)}},
    {.which = ColorRole::control_border,
     .color = {.light = hex(0xB2B2B2), .dark = hex(0x404040)}},
    {.which = ColorRole::control_mark,
     .color = {.light = hex(0x555555), .dark = hex(0xDDDDDD)}},
    // menus, dark in both variants, and lists; their selection follows from
    // the accent
    {.which = ColorRole::menu_background,
     .color = {.light = hex(0x444444), .dark = hex(0x444444)}},
    {.which = ColorRole::menu_item_text,
     .color = {.light = hex(0xEEEEEE), .dark = hex(0xEEEEEE)}},
    {.which = ColorRole::list_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x333333)}},
    {.which = ColorRole::list_item_text,
     .color = {.light = hex(0x333333), .dark = hex(0xEEEEEE)}},
    // window frames
    {.which = ColorRole::window_tab,
     .color = {.light = hex(0x444444), .dark = hex(0x444444)}},
    {.which = ColorRole::window_text,
     .color = {.light = hex(0xDDDDDD), .dark = hex(0xDDDDDD)}},
    {.which = ColorRole::window_border,
     .color = {.light = hex(0x444444), .dark = hex(0x444444)}},
    {.which = ColorRole::window_inactive_tab,
     .color = {.light = hex(0x444444), .dark = hex(0x444444)}},
    {.which = ColorRole::window_inactive_text,
     .color = {.light = hex(0xAAAAAA), .dark = hex(0xAAAAAA)}},
    {.which = ColorRole::window_inactive_border,
     .color = {.light = hex(0x444444), .dark = hex(0x444444)}},
    // the rest
    {.which = ColorRole::scroll_bar_thumb,
     .color = {.light = hex(0x6F6F6F), .dark = hex(0x222222)}},
    {.which = ColorRole::tool_tip_background,
     .color = {.light = hex(0x444444), .dark = hex(0x444444)}},
    {.which = ColorRole::tool_tip_text,
     .color = {.light = hex(0xEEEEEE), .dark = hex(0xEEEEEE)}},
    // the theme's green, 0x4CAF50, could hardly be read on its light window
    {.which = ColorRole::success,
     .color = {.light = hex(0x2E7D32), .dark = hex(0x4CAF50)}},
    {.which = ColorRole::failure,
     .color = {.light = hex(0xF44336), .dark = hex(0xF44336)}},
});

// Links: a paler tone of the accent
constexpr float link_tone = 1.09F;
constexpr float lightest_link = 0.81F;

}  // namespace

Palette numix_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Numix has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.color.dark : role.color.light);
  }

  const gfx::Color base =
      accent.has_value() && accent->is_valid() ? *accent : details::red;
  for (const ColorRole role :
       {ColorRole::status_bar, ColorRole::keyboard_navigation,
        ColorRole::menu_selected_background, ColorRole::menu_selected_border,
        ColorRole::list_selected_background}) {
    palette.set(role, base);
  }
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which could not be read on the accent itself. It lets the row through, so
  // that the white text of a selected row can be read too.
  constexpr float highlight = 0.35F;
  palette.set(ColorRole::control_highlight,
              base.with_alpha(base.a * highlight));
  for (const ColorRole role : {ColorRole::menu_selected_item_text,
                               ColorRole::list_selected_item_text}) {
    palette.set(role, details::text_on(base));
  }
  const gfx::Color link = details::toned(base, link_tone, lightest_link);
  for (const ColorRole role :
       {ColorRole::link_text, ColorRole::link_hover, ColorRole::link_active,
        ColorRole::link_visited}) {
    palette.set(role, link);
  }
  return palette;
}

}  // namespace numixlook
