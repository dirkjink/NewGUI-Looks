// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libukuilook/private/ukui_colors.hpp>
#include <libukuilook/ukui_look.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace ukuilook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;
using details::Shade;

// A role and its color (docs/looks/ukui-look.md, "Colors").
struct Role {
  ColorRole which;
  Shade color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .color = {.light = hex(0xF6F6F6), .dark = hex(0x2E2E2E)}},
    {.which = ColorRole::panel_text,
     .color = {.light = hex(0x252525), .dark = hex(0xEAEAEA)}},
    {.which = ColorRole::document_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x1E1E1E)}},
    {.which = ColorRole::document_text,
     .color = {.light = hex(0x262626), .dark = hex(0xE9E9E9)}},
    {.which = ColorRole::control_background,
     .color = {.light = hex(0xE6E6E6), .dark = hex(0x4A4A4A)}},
    {.which = ColorRole::control_text,
     .color = {.light = hex(0x212121), .dark = hex(0xECECEC)}},
    {.which = ColorRole::control_border,
     .color = {.light = hex(0xDDDDDD), .dark = hex(0x434343)}},
    {.which = ColorRole::control_mark,
     .color = {.light = hex(0x252525), .dark = hex(0xEAEAEA)}},
    // menus and lists: the selection is gray in the theme, not in the accent
    {.which = ColorRole::menu_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x1E1E1E)}},
    {.which = ColorRole::menu_item_text,
     .color = {.light = hex(0x262626), .dark = hex(0xE9E9E9)}},
    {.which = ColorRole::menu_selected_background,
     .color = {.light = hex(0xD9D9D9), .dark = hex(0x404040)}},
    {.which = ColorRole::menu_selected_border,
     .color = {.light = hex(0xD9D9D9), .dark = hex(0x404040)}},
    {.which = ColorRole::menu_selected_item_text,
     .color = {.light = hex(0x202020), .dark = hex(0xECECEC)}},
    {.which = ColorRole::list_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x1E1E1E)}},
    {.which = ColorRole::list_item_text,
     .color = {.light = hex(0x262626), .dark = hex(0xE9E9E9)}},
    {.which = ColorRole::list_selected_background,
     .color = {.light = hex(0xCCCCCC), .dark = hex(0x4B4B4B)}},
    {.which = ColorRole::list_selected_item_text,
     .color = {.light = hex(0x1F1F1F), .dark = hex(0xEDEDED)}},
    // window frames; the line around them lets the shadow through
    {.which = ColorRole::window_border,
     .color = {.light = hex(0x000000, 0.1F), .dark = hex(0xFFFFFF, 0.1F)}},
    {.which = ColorRole::window_inactive_border,
     .color = {.light = hex(0x000000, 0.1F), .dark = hex(0xFFFFFF, 0.1F)}},
    {.which = ColorRole::window_tab,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x1E1E1E)}},
    {.which = ColorRole::window_text,
     .color = {.light = hex(0x262626), .dark = hex(0xE9E9E9)}},
    {.which = ColorRole::window_inactive_tab,
     .color = {.light = hex(0xFAFAFA), .dark = hex(0x222222)}},
    {.which = ColorRole::window_inactive_text,
     .color = {.light = hex(0xA3A3A3), .dark = hex(0x646464)}},
    // the rest; the theme has no color for success
    {.which = ColorRole::scroll_bar_thumb,
     .color = {.light = hex(0xE5E5E5), .dark = hex(0x353535)}},
    {.which = ColorRole::tool_tip_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x1E1E1E)}},
    {.which = ColorRole::tool_tip_text,
     .color = {.light = hex(0x262626), .dark = hex(0xE9E9E9)}},
    {.which = ColorRole::failure,
     .color = {.light = hex(0xE93C3C), .dark = hex(0xE93C3C)}},
});

}  // namespace

Palette ukui_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles UKUI has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.color.dark : role.color.light);
  }

  const gfx::Color base =
      accent.has_value() && accent->is_valid() ? *accent : details::blue;
  for (const ColorRole role :
       {ColorRole::status_bar, ColorRole::keyboard_navigation,
        ColorRole::link_text, ColorRole::link_hover, ColorRole::link_active}) {
    palette.set(role, base);
  }
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which could not be read on the accent itself.
  constexpr float highlight = 0.35F;
  palette.set(ColorRole::control_highlight,
              base.with_alpha(base.a * highlight));
  palette.set(ColorRole::link_visited,
              details::over(hex(0x000000, details::veil_pressed), base));
  return palette;
}

}  // namespace ukuilook
