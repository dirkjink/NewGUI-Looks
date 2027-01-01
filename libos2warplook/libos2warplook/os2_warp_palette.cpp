// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libos2warplook/os2_warp_look.hpp>
#include <libos2warplook/private/os2_warp_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace os2warplook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;

// A role and its colors (docs/looks/os2-warp-look.md, "Colors"): the light
// ones as OS/2 comes with them, the dark ones the look's own.
struct Role {
  ColorRole which;
  gfx::Color light;
  gfx::Color dark;
};

constexpr gfx::Color face = hex(0xCCCCCC);
constexpr gfx::Color dark_face = hex(0x3A3A3A);
constexpr gfx::Color shadow = hex(0x808080);
constexpr gfx::Color field = hex(0xFFFFFF);
constexpr gfx::Color dark_field = hex(0x202020);
constexpr gfx::Color text = hex(0x000000);
constexpr gfx::Color dark_text = hex(0xE6E6E6);

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background, .light = face, .dark = dark_face},
    // the labels that stand alone, and those of groups
    {.which = ColorRole::panel_text,
     .light = hex(0x0000AA),
     .dark = hex(0xA8B8FF)},
    {.which = ColorRole::document_background,
     .light = field,
     .dark = dark_field},
    {.which = ColorRole::document_text, .light = text, .dark = dark_text},
    {.which = ColorRole::control_background, .light = face, .dark = dark_face},
    {.which = ColorRole::control_text, .light = text, .dark = dark_text},
    {.which = ColorRole::control_border, .light = shadow, .dark = shadow},
    {.which = ColorRole::control_mark, .light = text, .dark = dark_text},
    // the dots of the focus
    {.which = ColorRole::keyboard_navigation, .light = text, .dark = dark_text},
    {.which = ColorRole::scroll_bar_thumb, .light = face, .dark = dark_face},
    {.which = ColorRole::menu_background, .light = face, .dark = dark_face},
    {.which = ColorRole::menu_item_text, .light = text, .dark = dark_text},
    {.which = ColorRole::list_background, .light = field, .dark = dark_field},
    {.which = ColorRole::list_item_text, .light = text, .dark = dark_text},
    // what is selected is gray, whatever the title bar's color
    {.which = ColorRole::list_selected_background,
     .light = shadow,
     .dark = hex(0x6E6E6E)},
    {.which = ColorRole::list_selected_item_text,
     .light = field,
     .dark = field},
    // window frames, where the active one has the accent
    {.which = ColorRole::window_border, .light = face, .dark = dark_face},
    {.which = ColorRole::window_inactive_border,
     .light = face,
     .dark = dark_face},
    {.which = ColorRole::window_inactive_tab,
     .light = shadow,
     .dark = hex(0x565656)},
    {.which = ColorRole::window_inactive_text, .light = face, .dark = face},
    {.which = ColorRole::tool_tip_background,
     .light = hex(0xFFFFCC),
     .dark = hex(0xFFFFCC)},
    {.which = ColorRole::tool_tip_text, .light = text, .dark = text},
    // OS/2 has no color for errors
    {.which = ColorRole::failure,
     .light = hex(0xC00000),
     .dark = hex(0xFF6B6B)},
    {.which = ColorRole::link_text,
     .light = hex(0x0000FF),
     .dark = hex(0x8AB4FF)},
    {.which = ColorRole::link_hover,
     .light = hex(0x0000FF),
     .dark = hex(0x8AB4FF)},
    {.which = ColorRole::link_active,
     .light = hex(0xFF0000),
     .dark = hex(0xFF6B6B)},
    {.which = ColorRole::link_visited,
     .light = hex(0x800080),
     .dark = hex(0xD0A0E0)},
});

}  // namespace

Palette os2_warp_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles OS/2 has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.dark : role.light);
  }

  // the blue would hardly stand out from a dark window
  const gfx::Color own = dark ? hex(0x4A34C8) : details::own_accent;
  const gfx::Color base =
      accent.has_value() && accent->is_valid() ? *accent : own;
  const gfx::Color on_base = details::text_on(base);
  for (const ColorRole role :
       {ColorRole::window_tab, ColorRole::menu_selected_background,
        ColorRole::menu_selected_border}) {
    palette.set(role, base);
  }
  for (const ColorRole role :
       {ColorRole::window_text, ColorRole::menu_selected_item_text}) {
    palette.set(role, on_base);
  }
  // a progress bar's blue is another one
  const gfx::Color bar = base == details::own_accent ? hex(0x0000AA) : base;
  palette.set(ColorRole::status_bar, bar);
  // NewGUI fills the bars of a list with this color and writes text over them;
  // it lets the row through, so that the text of a selected row can be read too
  constexpr float highlight = 0.5F;
  palette.set(ColorRole::control_highlight, bar.with_alpha(bar.a * highlight));
  return palette;
}

}  // namespace os2warplook
