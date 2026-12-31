// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcosmiclook/cosmic_look.hpp>
#include <libcosmiclook/private/cosmic_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace cosmiclook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;
using details::Shade;

// A role and its color (docs/looks/cosmic-look.md, "Colors").
struct Role {
  ColorRole which;
  Shade color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .color = {.light = hex(0xD7D7D7), .dark = hex(0x1B1B1B)}},
    {.which = ColorRole::panel_text,
     .color = {.light = hex(0x121212), .dark = hex(0xE7E7E7)}},
    {.which = ColorRole::document_background,
     .color = {.light = hex(0xF5F5F5), .dark = hex(0x2E2E2E)}},
    {.which = ColorRole::document_text,
     .color = {.light = hex(0x272727), .dark = hex(0xC0C0C0)}},
    {.which = ColorRole::control_background,
     .color = {.light = hex(0xACACAC), .dark = hex(0x3D3D3D)}},
    {.which = ColorRole::control_text,
     .color = {.light = hex(0x121212), .dark = hex(0xE7E7E7)}},
    {.which = ColorRole::control_border,
     .color = {.light = hex(0xB4B4B4), .dark = hex(0x3C3C3C)}},
    {.which = ColorRole::control_mark,
     .color = {.light = hex(0x121212), .dark = hex(0xE7E7E7)}},
    // menus
    {.which = ColorRole::menu_background,
     .color = {.light = hex(0xF5F5F5), .dark = hex(0x2E2E2E)}},
    {.which = ColorRole::menu_item_text,
     .color = {.light = hex(0x272727), .dark = hex(0xC0C0C0)}},
    {.which = ColorRole::menu_selected_background,
     .color = {.light = hex(0xDEDEDE), .dark = hex(0x434343)}},
    {.which = ColorRole::menu_selected_border,
     .color = {.light = hex(0xDEDEDE), .dark = hex(0x434343)}},
    {.which = ColorRole::menu_selected_item_text,
     .color = {.light = hex(0x272727), .dark = hex(0xC0C0C0)}},
    // lists, whose selected text has the accent
    {.which = ColorRole::list_background,
     .color = {.light = hex(0xF5F5F5), .dark = hex(0x2E2E2E)}},
    {.which = ColorRole::list_item_text,
     .color = {.light = hex(0x272727), .dark = hex(0xC0C0C0)}},
    {.which = ColorRole::list_selected_background,
     .color = {.light = hex(0xDEDEDE), .dark = hex(0x4A4A4A)}},
    // window frames
    {.which = ColorRole::window_tab,
     .color = {.light = hex(0xD7D7D7), .dark = hex(0x1B1B1B)}},
    {.which = ColorRole::window_text,
     .color = {.light = hex(0x121212), .dark = hex(0xE7E7E7)}},
    {.which = ColorRole::window_border,
     .color = {.light = hex(0xB0B0B0), .dark = hex(0x444444)}},
    {.which = ColorRole::window_inactive_tab,
     .color = {.light = hex(0xD7D7D7), .dark = hex(0x1B1B1B)}},
    {.which = ColorRole::window_inactive_text,
     .color = {.light = hex(0x7F7F7F), .dark = hex(0x6E6E6E)}},
    {.which = ColorRole::window_inactive_border,
     .color = {.light = hex(0xB0B0B0), .dark = hex(0x444444)}},
    // the rest
    {.which = ColorRole::scroll_bar_thumb,
     .color = {.light = hex(0x828282), .dark = hex(0x656565)}},
    {.which = ColorRole::tool_tip_background,
     .color = {.light = hex(0xBEBEBE), .dark = hex(0x161616)}},
    {.which = ColorRole::tool_tip_text,
     .color = {.light = hex(0x121212), .dark = hex(0xE7E7E7)}},
    {.which = ColorRole::success,
     .color = {.light = hex(0x00572C), .dark = hex(0x5EDB8C)}},
    {.which = ColorRole::failure,
     .color = {.light = hex(0x890418), .dark = hex(0xFFA09A)}},
});

}  // namespace

Palette cosmic_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles COSMIC has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.color.dark : role.color.light);
  }

  const gfx::Color base = accent.has_value() && accent->is_valid()
                              ? *accent
                              : details::default_accent.for_palette(palette);
  palette.set(ColorRole::status_bar, base);
  palette.set(ColorRole::keyboard_navigation, base);
  // NewGUI writes the text of a list over this color, a selected row's in the
  // accent: neither could be read on the accent itself
  const gfx::Color veil{base.r, base.g, base.b, base.a * 0.35F};
  palette.set(ColorRole::control_highlight,
              details::over(veil, palette.get(ColorRole::list_background)));
  const gfx::Color readable = details::readable_accent(base, dark);
  for (const ColorRole role :
       {ColorRole::link_text, ColorRole::link_hover, ColorRole::link_active,
        ColorRole::link_visited, ColorRole::list_selected_item_text}) {
    palette.set(role, readable);
  }
  return palette;
}

}  // namespace cosmiclook
