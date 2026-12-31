// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmaterialook/materia_look.hpp>
#include <libmaterialook/private/materia_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace materialook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;
using details::Shade;

// A role and its color (docs/looks/materia-look.md, "Colors").
struct Role {
  ColorRole which;
  Shade color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .color = {.light = hex(0xF9F9F9), .dark = hex(0x121212)}},
    {.which = ColorRole::panel_text,
     .color = {.light = hex(0x212121), .dark = hex(0xE2E2E2)}},
    {.which = ColorRole::document_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x1E1E1E)}},
    {.which = ColorRole::document_text,
     .color = {.light = hex(0x212121), .dark = hex(0xE2E2E2)}},
    {.which = ColorRole::control_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x2E2E2E)}},
    {.which = ColorRole::control_text,
     .color = {.light = hex(0x212121), .dark = hex(0xE2E2E2)}},
    {.which = ColorRole::control_border,
     .color = {.light = hex(0xDCDCDC), .dark = hex(0x2E2E2E)}},
    {.which = ColorRole::control_mark,
     .color = {.light = hex(0x646464), .dark = hex(0xA0A0A0)}},
    // menus and lists
    {.which = ColorRole::menu_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x2E2E2E)}},
    {.which = ColorRole::menu_item_text,
     .color = {.light = hex(0x212121), .dark = hex(0xE2E2E2)}},
    {.which = ColorRole::menu_selected_background,
     .color = {.light = hex(0xEBEBEB), .dark = hex(0x3E3E3E)}},
    {.which = ColorRole::menu_selected_border,
     .color = {.light = hex(0xEBEBEB), .dark = hex(0x3E3E3E)}},
    {.which = ColorRole::menu_selected_item_text,
     .color = {.light = hex(0x212121), .dark = hex(0xE2E2E2)}},
    {.which = ColorRole::list_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x1E1E1E)}},
    {.which = ColorRole::list_item_text,
     .color = {.light = hex(0x212121), .dark = hex(0xE2E2E2)}},
    {.which = ColorRole::list_selected_item_text,
     .color = {.light = hex(0x212121), .dark = hex(0xE2E2E2)}},
    // window frames
    {.which = ColorRole::window_tab,
     .color = {.light = hex(0xF0F0F0), .dark = hex(0x272727)}},
    {.which = ColorRole::window_text,
     .color = {.light = hex(0x1F1F1F), .dark = hex(0xE3E3E3)}},
    {.which = ColorRole::window_border,
     .color = {.light = hex(0xF0F0F0), .dark = hex(0x272727)}},
    {.which = ColorRole::window_inactive_tab,
     .color = {.light = hex(0xEBEBEB), .dark = hex(0x1E1E1E)}},
    {.which = ColorRole::window_inactive_text,
     .color = {.light = hex(0x5E5E5E), .dark = hex(0xA5A5A5)}},
    {.which = ColorRole::window_inactive_border,
     .color = {.light = hex(0xEBEBEB), .dark = hex(0x1E1E1E)}},
    // the rest
    {.which = ColorRole::scroll_bar_thumb,
     .color = {.light = hex(0x9E9E9E), .dark = hex(0x747474)}},
    {.which = ColorRole::tool_tip_background,
     .color = {.light = hex(0x6F6F6F), .dark = hex(0x595959)}},
    {.which = ColorRole::tool_tip_text,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::success,
     .color = {.light = hex(0x1E8E3E), .dark = hex(0x81C995)}},
    {.which = ColorRole::failure,
     .color = {.light = hex(0xD93025), .dark = hex(0xF28B82)}},
});

// How much lighter an accent is in the dark variant, and the lightness it gets
// at most: what makes of the theme's one blue nearly its other one
constexpr float paler = 1.64F;
constexpr float palest = 0.757F;
constexpr Shade visited{.light = hex(0x9334E6), .dark = hex(0xC58AF9)};

}  // namespace

Palette materia_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Materia has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.color.dark : role.color.light);
  }

  gfx::Color base = dark ? details::pale_blue : details::blue;
  if (accent.has_value() && accent->is_valid()) {
    base = *accent;
    if (dark) {
      base = *accent == details::blue ? details::pale_blue
                                      : details::toned(*accent, paler, palest);
    }
  }
  for (const ColorRole role :
       {ColorRole::status_bar, ColorRole::keyboard_navigation,
        ColorRole::link_text, ColorRole::link_hover, ColorRole::link_active}) {
    palette.set(role, base);
  }
  palette.set(ColorRole::link_visited, dark ? visited.dark : visited.light);
  palette.set(
      ColorRole::list_selected_background,
      details::over(base.with_alpha(base.a * details::selection_opacity),
                    palette.get(ColorRole::list_background)));
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which could not be read on the accent itself.
  constexpr float highlight = 0.35F;
  palette.set(ColorRole::control_highlight,
              base.with_alpha(base.a * highlight));
  return palette;
}

}  // namespace materialook
