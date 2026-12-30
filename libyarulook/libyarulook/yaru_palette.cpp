// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libyarulook/private/yaru_colors.hpp>
#include <libyarulook/yaru_look.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace yarulook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;
using details::Shade;

// A role and its color (docs/yaru-measurements.md, "Palette"). Colors the
// theme gives as translucent are what one sees on the window's background,
// since NewGUI's drawing code takes the palette's colors as opaque.
struct Role {
  ColorRole which;
  Shade color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .color = {.light = hex(0xFAFAFA), .dark = hex(0x2C2C2C)}},
    {.which = ColorRole::panel_text,
     .color = {.light = hex(0x3D3D3D), .dark = hex(0xF7F7F7)}},
    {.which = ColorRole::document_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x272727)}},
    {.which = ColorRole::document_text,
     .color = {.light = hex(0x000000), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::control_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x3C3C3C)}},
    {.which = ColorRole::control_text,
     .color = {.light = hex(0x3D3D3D), .dark = hex(0xF7F7F7)}},
    {.which = ColorRole::control_border,
     .color = {.light = hex(0xCCCCCC), .dark = hex(0x131313)}},
    // menus
    {.which = ColorRole::menu_background,
     .color = {.light = hex(0xFAFAFA), .dark = hex(0x1D1D1D)}},
    {.which = ColorRole::menu_item_text,
     .color = {.light = hex(0x3D3D3D), .dark = hex(0xF7F7F7)}},
    {.which = ColorRole::menu_selected_background,
     .color = {.light = hex(0xEBEBEB), .dark = hex(0x3C3C3C)}},
    {.which = ColorRole::menu_selected_border,
     .color = {.light = hex(0xEBEBEB), .dark = hex(0x3C3C3C)}},
    {.which = ColorRole::menu_selected_item_text,
     .color = {.light = hex(0x000000), .dark = hex(0xFFFFFF)}},
    // lists; the selection is the accent
    {.which = ColorRole::list_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x272727)}},
    {.which = ColorRole::list_item_text,
     .color = {.light = hex(0x000000), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::list_selected_item_text,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0xFFFFFF)}},
    // window frames
    {.which = ColorRole::window_tab,
     .color = {.light = hex(0xEBEBEB), .dark = hex(0x222222)}},
    {.which = ColorRole::window_text,
     .color = {.light = hex(0x3D3D3D), .dark = hex(0xF7F7F7)}},
    {.which = ColorRole::window_border,
     .color = {.light = hex(0xBDBDBD), .dark = hex(0x000000)}},
    {.which = ColorRole::window_inactive_tab,
     .color = {.light = hex(0xFAFAFA), .dark = hex(0x2C2C2C)}},
    {.which = ColorRole::window_inactive_text,
     .color = {.light = hex(0x636363), .dark = hex(0xB5B5B5)}},
    {.which = ColorRole::window_inactive_border,
     .color = {.light = hex(0xD5D5D5), .dark = hex(0x181818)}},
    // the rest
    {.which = ColorRole::scroll_bar_thumb,
     .color = {.light = hex(0x898989), .dark = hex(0xA6A6A6)}},
    {.which = ColorRole::tool_tip_background,
     .color = {.light = hex(0x323232), .dark = hex(0x090909)}},
    {.which = ColorRole::tool_tip_text,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::link_hover,
     .color = {.light = hex(0xDA4816), .dark = hex(0xF4AA91)}},
    {.which = ColorRole::link_visited,
     .color = {.light = hex(0x7E2A0C), .dark = hex(0xEC6D40)}},
    {.which = ColorRole::success,
     .color = {.light = hex(0x109B26), .dark = hex(0x109B26)}},
    {.which = ColorRole::failure,
     .color = {.light = hex(0xC7162B), .dark = hex(0xC7162B)}},
});

}  // namespace

Palette yaru_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Yaru has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.color.dark : role.color.light);
  }

  const gfx::Color base =
      accent.has_value() && accent->is_valid() ? *accent : details::yaru_accent;
  palette.set(ColorRole::control_highlight, base);
  palette.set(ColorRole::status_bar, base);
  palette.set(ColorRole::list_selected_background, base);
  palette.set(ColorRole::control_mark, details::mark_tone.of(base, dark));
  const gfx::Color link = details::link_tone.of(base, dark);
  palette.set(ColorRole::link_text, link);
  palette.set(ColorRole::link_active, link);
  if (base != details::yaru_accent) {
    // measured for Yaru's orange only; another accent's links keep one tone
    palette.set(ColorRole::link_hover, link);
    palette.set(ColorRole::link_visited, link);
  }
  palette.set(
      ColorRole::keyboard_navigation,
      details::over(
          details::focus_tone.of(base, dark).with_alpha(details::focus_opacity),
          palette.get(ColorRole::panel_background)));
  return palette;
}

}  // namespace yarulook
