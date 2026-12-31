// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenmentlook/enlightenment_look.hpp>
#include <libenlightenmentlook/private/enlightenment_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace enlightenmentlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;
using details::Shade;

// A role and its color (docs/looks/enlightenment-look.md, "Colors").
struct Role {
  ColorRole which;
  Shade color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .color = {.light = hex(0xD8D8D8), .dark = hex(0x404040)}},
    {.which = ColorRole::panel_text,
     .color = {.light = hex(0x505050), .dark = hex(0xA0A0A0)}},
    {.which = ColorRole::document_background,
     .color = {.light = hex(0xCCCCCC), .dark = hex(0x303030)}},
    {.which = ColorRole::document_text,
     .color = {.light = hex(0x505050), .dark = hex(0xA0A0A0)}},
    {.which = ColorRole::control_background,
     .color = {.light = hex(0xF0F0F0), .dark = hex(0x606060)}},
    {.which = ColorRole::control_text,
     .color = {.light = hex(0x404040), .dark = hex(0xC0C0C0)}},
    {.which = ColorRole::control_border,
     .color = {.light = hex(0xB8B8B8), .dark = hex(0x505050)}},
    {.which = ColorRole::control_mark,
     .color = {.light = hex(0x505050), .dark = hex(0xA0A0A0)}},
    // menus and lists have the window's color
    {.which = ColorRole::menu_background,
     .color = {.light = hex(0xD8D8D8), .dark = hex(0x404040)}},
    {.which = ColorRole::menu_item_text,
     .color = {.light = hex(0x505050), .dark = hex(0xA0A0A0)}},
    {.which = ColorRole::menu_selected_item_text,
     .color = {.light = hex(0xE0E0E0), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::list_background,
     .color = {.light = hex(0xD8D8D8), .dark = hex(0x404040)}},
    {.which = ColorRole::list_item_text,
     .color = {.light = hex(0x505050), .dark = hex(0xA0A0A0)}},
    // window frames, without a line around them
    {.which = ColorRole::window_border,
     .color = {.light = hex(0x000000, 0), .dark = hex(0x000000, 0)}},
    {.which = ColorRole::window_inactive_border,
     .color = {.light = hex(0x000000, 0), .dark = hex(0x000000, 0)}},
    {.which = ColorRole::window_text,
     .color = {.light = hex(0xE0E0E0), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::window_inactive_tab,
     .color = {.light = hex(0xD8D8D8), .dark = hex(0x404040)}},
    {.which = ColorRole::window_inactive_text,
     .color = {.light = hex(0x505050), .dark = hex(0xA0A0A0)}},
    // the rest; the theme has no color for failure
    {.which = ColorRole::tool_tip_background,
     .color = {.light = hex(0x878787), .dark = hex(0x181818)}},
    {.which = ColorRole::tool_tip_text,
     .color = {.light = hex(0xE0E0E0), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::failure,
     .color = {.light = hex(0xC8372D), .dark = hex(0xF0524F)}},
});

}  // namespace

Palette enlightenment_palette(bool dark,
                              const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Enlightenment has no counterpart for (the
  // desktop, shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.color.dark : role.color.light);
  }

  const gfx::Color own = dark ? details::accents.dark : details::accents.light;
  const gfx::Color base =
      accent.has_value() && accent->is_valid() ? *accent : own;
  for (const ColorRole role :
       {ColorRole::status_bar, ColorRole::keyboard_navigation,
        ColorRole::link_text, ColorRole::link_hover, ColorRole::link_active,
        ColorRole::list_selected_background, ColorRole::scroll_bar_thumb}) {
    palette.set(role, base);
  }
  const gfx::Color on_accent = details::text_on(palette, base);
  palette.set(ColorRole::list_selected_item_text, on_accent);
  // An open menu item and the title bar are in the accent in the light variant
  // only, nearly black in the dark one.
  constexpr gfx::Color night = hex(0x202020);
  const gfx::Color bar = dark ? night : base;
  for (const ColorRole role :
       {ColorRole::menu_selected_background, ColorRole::menu_selected_border,
        ColorRole::window_tab}) {
    palette.set(role, bar);
  }
  if (!dark) {
    palette.set(ColorRole::menu_selected_item_text, on_accent);
    palette.set(ColorRole::window_text, on_accent);
  }
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which could not be read on the accent itself.
  constexpr float highlight = 0.35F;
  palette.set(ColorRole::control_highlight,
              base.with_alpha(base.a * highlight));
  constexpr float visited = 0.2F;
  palette.set(ColorRole::link_visited,
              details::over(hex(0x000000, visited), base));
  return palette;
}

}  // namespace enlightenmentlook
