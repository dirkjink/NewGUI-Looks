// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgreybirdlook/greybird_look.hpp>
#include <libgreybirdlook/private/greybird_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace greybirdlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;
using details::Shade;

// A role and its color (docs/looks/greybird-look.md, "Colors").
struct Role {
  ColorRole which;
  Shade color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .color = {.light = hex(0xCECECE), .dark = hex(0x3B3E3F)}},
    {.which = ColorRole::panel_text,
     .color = {.light = hex(0x3C3C3C), .dark = hex(0xEEEEEC)}},
    {.which = ColorRole::document_background,
     .color = {.light = hex(0xFCFCFC), .dark = hex(0x2D2E30)}},
    {.which = ColorRole::document_text,
     .color = {.light = hex(0x212121), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::control_background,
     .color = {.light = hex(0xDCDCDC), .dark = hex(0x36393A)}},
    {.which = ColorRole::control_text,
     .color = {.light = hex(0x3C3C3C), .dark = hex(0xEEEEEC)}},
    {.which = ColorRole::control_border,
     .color = {.light = hex(0x828282), .dark = hex(0x1D1F1F)}},
    {.which = ColorRole::control_mark,
     .color = {.light = hex(0x3C3C3C), .dark = hex(0xEEEEEC)}},
    // menus and lists; their selection follows from the accent
    {.which = ColorRole::menu_background,
     .color = {.light = hex(0xFCFCFC), .dark = hex(0x303133)}},
    {.which = ColorRole::menu_item_text,
     .color = {.light = hex(0x3C3C3C), .dark = hex(0xEEEEEC)}},
    {.which = ColorRole::list_background,
     .color = {.light = hex(0xFCFCFC), .dark = hex(0x2D2E30)}},
    {.which = ColorRole::list_item_text,
     .color = {.light = hex(0x212121), .dark = hex(0xFFFFFF)}},
    // window frames
    {.which = ColorRole::window_tab,
     .color = {.light = hex(0xCECECE), .dark = hex(0x3B3E3F)}},
    {.which = ColorRole::window_text,
     .color = {.light = hex(0x686868), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::window_border,
     .color = {.light = hex(0x939393), .dark = hex(0x1D1F1F)}},
    {.which = ColorRole::window_inactive_tab,
     .color = {.light = hex(0xCECECE), .dark = hex(0x3B3E3F)}},
    {.which = ColorRole::window_inactive_text,
     .color = {.light = hex(0xBBBBBB), .dark = hex(0xBBBBBB)}},
    {.which = ColorRole::window_inactive_border,
     .color = {.light = hex(0x939393), .dark = hex(0x1D1F1F)}},
    // the rest
    {.which = ColorRole::scroll_bar_thumb,
     .color = {.light = hex(0xD6D6D6), .dark = hex(0x414546)}},
    {.which = ColorRole::tool_tip_background,
     .color = {.light = hex(0x292929), .dark = hex(0x0C0C0D)}},
    {.which = ColorRole::tool_tip_text,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0xFFFFFF)}},
    // the dark theme's green could hardly be read on its window
    {.which = ColorRole::success,
     .color = {.light = hex(0x4E9A06), .dark = hex(0x4E9A06)}},
    {.which = ColorRole::failure,
     .color = {.light = hex(0xCC0000), .dark = hex(0xCC0000)}},
});

// Links: a tone of the accent, in the dark variant never paler than the theme's
constexpr details::ToneShade link_tone{
    .light = {.lightness = 0.795F, .saturation = 0.775F},
    .dark = {.lightness = 1.78F, .saturation = 0.775F}};
constexpr float lightest_link = 0.65F;

}  // namespace

Palette greybird_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Greybird has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.color.dark : role.color.light);
  }

  const gfx::Color own = details::blue.for_palette(palette);
  const gfx::Color base =
      accent.has_value() && accent->is_valid() ? *accent : own;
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
  const gfx::Color link = details::toned(
      base, dark ? link_tone.dark : link_tone.light, lightest_link);
  for (const ColorRole role :
       {ColorRole::link_text, ColorRole::link_hover, ColorRole::link_active,
        ColorRole::link_visited}) {
    palette.set(role, link);
  }
  return palette;
}

}  // namespace greybirdlook
