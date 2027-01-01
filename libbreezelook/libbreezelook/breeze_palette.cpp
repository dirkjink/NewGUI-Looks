// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbreezelook/breeze_look.hpp>
#include <libbreezelook/private/breeze_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace breezelook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;
using details::Shade;

// A role and its color (docs/looks/breeze-look.md, "Colors").
struct Role {
  ColorRole which;
  Shade color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .color = {.light = hex(0xEFF0F1), .dark = hex(0x202326)}},
    {.which = ColorRole::panel_text,
     .color = {.light = hex(0x232629), .dark = hex(0xFCFCFC)}},
    {.which = ColorRole::document_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x141618)}},
    {.which = ColorRole::document_text,
     .color = {.light = hex(0x232629), .dark = hex(0xFCFCFC)}},
    {.which = ColorRole::control_background,
     .color = {.light = hex(0xFCFCFC), .dark = hex(0x292C30)}},
    {.which = ColorRole::control_text,
     .color = {.light = hex(0x232629), .dark = hex(0xFCFCFC)}},
    {.which = ColorRole::control_border,
     .color = {.light = hex(0xD1D1D2), .dark = hex(0x535659)}},
    {.which = ColorRole::control_mark,
     .color = {.light = hex(0x232629), .dark = hex(0xFCFCFC)}},
    // menus; the selected item is a tint of the accent
    {.which = ColorRole::menu_background,
     .color = {.light = hex(0xF4F5F5), .dark = hex(0x1C1F22)}},
    {.which = ColorRole::menu_item_text,
     .color = {.light = hex(0x232629), .dark = hex(0xFCFCFC)}},
    {.which = ColorRole::menu_selected_item_text,
     .color = {.light = hex(0x232629), .dark = hex(0xFCFCFC)}},
    // lists
    {.which = ColorRole::list_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x141618)}},
    {.which = ColorRole::list_item_text,
     .color = {.light = hex(0x232629), .dark = hex(0xFCFCFC)}},
    {.which = ColorRole::list_selected_item_text,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0xFCFCFC)}},
    // links, which the theme does not derive from the accent
    {.which = ColorRole::link_text,
     .color = {.light = hex(0x2980B9), .dark = hex(0x1D99F3)}},
    {.which = ColorRole::link_hover,
     .color = {.light = hex(0x2980B9), .dark = hex(0x1D99F3)}},
    {.which = ColorRole::link_active,
     .color = {.light = hex(0x2980B9), .dark = hex(0x1D99F3)}},
    {.which = ColorRole::link_visited,
     .color = {.light = hex(0x9B59B6), .dark = hex(0x9B59B6)}},
    // window frames
    {.which = ColorRole::window_tab,
     .color = {.light = hex(0xDEE0E2), .dark = hex(0x292C30)}},
    {.which = ColorRole::window_text,
     .color = {.light = hex(0x232629), .dark = hex(0xFCFCFC)}},
    {.which = ColorRole::window_border,
     .color = {.light = hex(0xC6C8C9), .dark = hex(0x4C4E51)}},
    {.which = ColorRole::window_inactive_tab,
     .color = {.light = hex(0xEFF0F1), .dark = hex(0x202326)}},
    {.which = ColorRole::window_inactive_text,
     .color = {.light = hex(0x232629), .dark = hex(0xFCFCFC)}},
    {.which = ColorRole::window_inactive_border,
     .color = {.light = hex(0xC6C8C9), .dark = hex(0x4C4E51)}},
    // the rest
    {.which = ColorRole::scroll_bar_thumb,
     .color = {.light = hex(0xBCBEBF), .dark = hex(0x57595B)}},
    {.which = ColorRole::tool_tip_background,
     .color = {.light = hex(0xF7F7F7), .dark = hex(0x292C30)}},
    {.which = ColorRole::tool_tip_text,
     .color = {.light = hex(0x232629), .dark = hex(0xFCFCFC)}},
    {.which = ColorRole::success,
     .color = {.light = hex(0x27AE60), .dark = hex(0x27AE60)}},
    {.which = ColorRole::failure,
     .color = {.light = hex(0xDA4453), .dark = hex(0xDA4453)}},
});

}  // namespace

Palette breeze_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Breeze has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.color.dark : role.color.light);
  }

  const gfx::Color base = accent.has_value() && accent->is_valid()
                              ? *accent
                              : details::breeze_accent;
  palette.set(ColorRole::control_highlight, base);
  palette.set(ColorRole::status_bar, base);
  palette.set(ColorRole::list_selected_background, base);
  palette.set(ColorRole::keyboard_navigation, base);
  constexpr details::Tint selected_item{0.3F};
  palette.set(ColorRole::menu_selected_background,
              selected_item.on(palette, ColorRole::menu_background));
  constexpr details::Ink selected_item_line{0.15F};
  palette.set(ColorRole::menu_selected_border,
              selected_item_line.on(palette, ColorRole::control_highlight));
  return palette;
}

}  // namespace breezelook
