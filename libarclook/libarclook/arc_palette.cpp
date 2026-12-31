// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libarclook/arc_look.hpp>
#include <libarclook/private/arc_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace arclook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;
using details::Shade;

// A role and its color (docs/looks/arc-look.md, "Colors").
struct Role {
  ColorRole which;
  Shade color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .color = {.light = hex(0xF5F6F7), .dark = hex(0x383C4A)}},
    {.which = ColorRole::panel_text,
     .color = {.light = hex(0x5C616C), .dark = hex(0xD3DAE3)}},
    {.which = ColorRole::document_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x404552)}},
    {.which = ColorRole::document_text,
     .color = {.light = hex(0x5C616C), .dark = hex(0xD3DAE3)}},
    {.which = ColorRole::control_background,
     .color = {.light = hex(0xFBFBFC), .dark = hex(0x444A58)}},
    {.which = ColorRole::control_text,
     .color = {.light = hex(0x5C616C), .dark = hex(0xD3DAE3)}},
    {.which = ColorRole::control_border,
     .color = {.light = hex(0xCFD6E6), .dark = hex(0x2B2E39)}},
    {.which = ColorRole::control_mark,
     .color = {.light = hex(0x5C616C), .dark = hex(0xD3DAE3)}},
    // menus and lists; their selection follows from the accent
    {.which = ColorRole::menu_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x383C4A)}},
    {.which = ColorRole::menu_item_text,
     .color = {.light = hex(0x5C616C), .dark = hex(0xD3DAE3)}},
    {.which = ColorRole::list_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x404552)}},
    {.which = ColorRole::list_item_text,
     .color = {.light = hex(0x5C616C), .dark = hex(0xD3DAE3)}},
    // window frames
    {.which = ColorRole::window_tab,
     .color = {.light = hex(0xE7E8EB), .dark = hex(0x2F343F)}},
    {.which = ColorRole::window_text,
     .color = {.light = hex(0x6F788D), .dark = hex(0xAFB9C6)}},
    {.which = ColorRole::window_border,
     .color = {.light = hex(0xDCDFE3), .dark = hex(0x21242B)}},
    {.which = ColorRole::window_inactive_tab,
     .color = {.light = hex(0xE7E8EB), .dark = hex(0x2F343F)}},
    {.which = ColorRole::window_inactive_text,
     .color = {.light = hex(0x9CA2B0), .dark = hex(0x7E8792)}},
    {.which = ColorRole::window_inactive_border,
     .color = {.light = hex(0xDCDFE3), .dark = hex(0x21242B)}},
    // the rest
    {.which = ColorRole::scroll_bar_thumb,
     .color = {.light = hex(0xB8BABF), .dark = hex(0x767B87)}},
    {.which = ColorRole::tool_tip_background,
     .color = {.light = hex(0x535969), .dark = hex(0x4A5060)}},
    {.which = ColorRole::tool_tip_text,
     .color = {.light = hex(0xBAC3CF), .dark = hex(0xBAC3CF)}},
    // the theme's green, 0x73D216, could hardly be read on its light window
    {.which = ColorRole::success,
     .color = {.light = hex(0x4E9A06), .dark = hex(0x73D216)}},
    {.which = ColorRole::failure,
     .color = {.light = hex(0xFC4138), .dark = hex(0xFC4138)}},
});

// Links: a tone of the accent, in the dark variant not paler than the theme's
constexpr float link_tone = 0.834F;
constexpr float dark_link_tone = 1.33F;
constexpr float lightest_link = 0.81F;

}  // namespace

Palette arc_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Arc has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.color.dark : role.color.light);
  }

  const gfx::Color base =
      accent.has_value() && accent->is_valid() ? *accent : details::blue;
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
  const gfx::Color link =
      details::toned(base, dark ? dark_link_tone : link_tone, lightest_link);
  for (const ColorRole role :
       {ColorRole::link_text, ColorRole::link_hover, ColorRole::link_active,
        ColorRole::link_visited}) {
    palette.set(role, link);
  }
  return palette;
}

}  // namespace arclook
