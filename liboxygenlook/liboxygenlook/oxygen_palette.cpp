// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboxygenlook/oxygen_look.hpp>
#include <liboxygenlook/private/oxygen_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace oxygenlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;
using details::Shade;

// A role and its color (docs/looks/oxygen-look.md, "Colors").
struct Role {
  ColorRole which;
  Shade color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .color = {.light = hex(0xD6D2D0), .dark = hex(0x262423)}},
    {.which = ColorRole::panel_text,
     .color = {.light = hex(0x221F1E), .dark = hex(0xFFE8DF)}},
    {.which = ColorRole::document_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x1E1D1D)}},
    {.which = ColorRole::document_text,
     .color = {.light = hex(0x1F1C1B), .dark = hex(0xFFE6DE)}},
    {.which = ColorRole::control_background,
     .color = {.light = hex(0xDFDCD9), .dark = hex(0x393532)}},
    {.which = ColorRole::control_text,
     .color = {.light = hex(0x221F1E), .dark = hex(0xFFEAE1)}},
    {.which = ColorRole::control_border,
     .color = {.light = hex(0x908D8B), .dark = hex(0x1B1918)}},
    {.which = ColorRole::control_mark,
     .color = {.light = hex(0x221F1E), .dark = hex(0xFFEAE1)}},
    // menus and lists; their selection follows from the accent
    {.which = ColorRole::menu_background,
     .color = {.light = hex(0xD6D2D0), .dark = hex(0x262423)}},
    {.which = ColorRole::menu_item_text,
     .color = {.light = hex(0x221F1E), .dark = hex(0xFFE8DF)}},
    {.which = ColorRole::list_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x1E1D1D)}},
    {.which = ColorRole::list_item_text,
     .color = {.light = hex(0x1F1C1B), .dark = hex(0xFFE6DE)}},
    // window frames
    {.which = ColorRole::window_tab,
     .color = {.light = hex(0xE2DFDE), .dark = hex(0x33312F)}},
    {.which = ColorRole::window_text,
     .color = {.light = hex(0x221F1E), .dark = hex(0xFFE8DF)}},
    {.which = ColorRole::window_border,
     .color = {.light = hex(0xD6D2D0), .dark = hex(0x262423)}},
    {.which = ColorRole::window_inactive_tab,
     .color = {.light = hex(0xE4DFDC), .dark = hex(0x35302E)}},
    {.which = ColorRole::window_inactive_text,
     .color = {.light = hex(0x908C8B), .dark = hex(0x6D6460)}},
    {.which = ColorRole::window_inactive_border,
     .color = {.light = hex(0xD6D2D0), .dark = hex(0x262423)}},
    // the rest
    {.which = ColorRole::scroll_bar_thumb,
     .color = {.light = hex(0xD7D3D0), .dark = hex(0x393532)}},
    {.which = ColorRole::tool_tip_background,
     .color = {.light = hex(0x181513), .dark = hex(0x181513)}},
    {.which = ColorRole::tool_tip_text,
     .color = {.light = hex(0xE7FDFF), .dark = hex(0xFFF2E4)}},
    // the theme's own green and red could hardly be read on its dark window
    {.which = ColorRole::success,
     .color = {.light = hex(0x006E28), .dark = hex(0x3FA35E)}},
    {.which = ColorRole::failure,
     .color = {.light = hex(0xBF0303), .dark = hex(0xE25A50)}},
});

// What is chosen in a menu: sunk into it, without the accent
constexpr Shade menu_selection{.light = hex(0xC6C0BD), .dark = hex(0x262423)};
// Links; the theme's own could hardly be read on its dark window: the one it
// has on dark hints
constexpr details::Tint link_tint{
    .own = {.light = hex(0x0057AE), .dark = hex(0x58ACFF)},
    .light = {.lightness = 0.582F, .saturation = 1.279F},
    .dark = {.lightness = 1.043F, .saturation = 1.097F}};

}  // namespace

Palette oxygen_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Oxygen has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.color.dark : role.color.light);
  }

  const gfx::Color own = details::own_accent.for_palette(palette);
  const gfx::Color base =
      accent.has_value() && accent->is_valid() ? *accent : own;
  for (const ColorRole role :
       {ColorRole::status_bar, ColorRole::keyboard_navigation,
        ColorRole::list_selected_background}) {
    palette.set(role, base);
  }
  for (const ColorRole role :
       {ColorRole::menu_selected_background, ColorRole::menu_selected_border}) {
    palette.set(role, menu_selection.for_palette(palette));
  }
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which could not be read on the accent itself. It lets the row through, so
  // that the white text of a selected row can be read too.
  constexpr float highlight = 0.35F;
  palette.set(ColorRole::control_highlight,
              base.with_alpha(base.a * highlight));
  palette.set(ColorRole::menu_selected_item_text,
              palette.get(ColorRole::menu_item_text));
  palette.set(ColorRole::list_selected_item_text, details::text_on(base, dark));
  const gfx::Color link = link_tint.of(base, palette);
  for (const ColorRole role :
       {ColorRole::link_text, ColorRole::link_hover, ColorRole::link_active,
        ColorRole::link_visited}) {
    palette.set(role, link);
  }
  return palette;
}

}  // namespace oxygenlook
