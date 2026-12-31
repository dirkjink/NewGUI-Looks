// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libdeepinlook/deepin_look.hpp>
#include <libdeepinlook/private/deepin_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace deepinlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;
using details::Shade;

// A role and its color (docs/looks/deepin-look.md, "Colors").
struct Role {
  ColorRole which;
  Shade color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .color = {.light = hex(0xF8F8F8), .dark = hex(0x252525)}},
    {.which = ColorRole::panel_text,
     .color = {.light = hex(0x4A4A4A), .dark = hex(0xBEBEBE)}},
    {.which = ColorRole::document_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x282828)}},
    {.which = ColorRole::document_text,
     .color = {.light = hex(0x4D4D4D), .dark = hex(0xBFBFBF)}},
    {.which = ColorRole::control_background,
     .color = {.light = hex(0xE5E5E5), .dark = hex(0x444444)}},
    {.which = ColorRole::control_text,
     .color = {.light = hex(0x454545), .dark = hex(0xC7C7C7)}},
    {.which = ColorRole::control_border,
     .color = {.light = hex(0xDBDBDB), .dark = hex(0x5A5A5A)}},
    {.which = ColorRole::control_mark,
     .color = {.light = hex(0x4A4A4A), .dark = hex(0xBEBEBE)}},
    // menus and lists; their selection follows from the accent
    {.which = ColorRole::menu_background,
     .color = {.light = hex(0xF8F8F8), .dark = hex(0x252525)}},
    {.which = ColorRole::menu_item_text,
     .color = {.light = hex(0x000000), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::list_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x282828)}},
    {.which = ColorRole::list_item_text,
     .color = {.light = hex(0x4D4D4D), .dark = hex(0xBFBFBF)}},
    // window frames; the line around them is only seen in the light variant
    {.which = ColorRole::window_tab,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x282828)}},
    {.which = ColorRole::window_text,
     .color = {.light = hex(0x4D4D4D), .dark = hex(0xBEBEBE)}},
    {.which = ColorRole::window_border,
     .color = {.light = hex(0x000000, 0.098F), .dark = hex(0x000000, 0)}},
    {.which = ColorRole::window_inactive_tab,
     .color = {.light = hex(0xFCFCFC), .dark = hex(0x262626)}},
    {.which = ColorRole::window_inactive_text,
     .color = {.light = hex(0x919191), .dark = hex(0x626262)}},
    {.which = ColorRole::window_inactive_border,
     .color = {.light = hex(0x000000, 0.098F), .dark = hex(0x000000, 0)}},
    // the rest; the theme has no color for success
    {.which = ColorRole::scroll_bar_thumb,
     .color = {.light = hex(0x7C7C7C), .dark = hex(0x595959)}},
    {.which = ColorRole::tool_tip_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x2D2D2D)}},
    {.which = ColorRole::tool_tip_text,
     .color = {.light = hex(0x272727), .dark = hex(0xDFDFDF)}},
    {.which = ColorRole::failure,
     .color = {.light = hex(0xFF5736), .dark = hex(0xE43F2E)}},
});

// Links have a blue of their own in the theme, whatever its variant. With
// another accent they follow it, in the dark variant paler, to be read there.
constexpr gfx::Color link_blue = hex(0x0082FA);
constexpr details::Tone link_tone{.light = -0.02F, .dark = 0.15F};

}  // namespace

Palette deepin_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Deepin has no counterpart for (the desktop,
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
  const gfx::Color link = base == own ? link_blue : link_tone.of(base, palette);
  for (const ColorRole role :
       {ColorRole::link_text, ColorRole::link_hover, ColorRole::link_active,
        ColorRole::link_visited}) {
    palette.set(role, link);
  }
  return palette;
}

}  // namespace deepinlook
