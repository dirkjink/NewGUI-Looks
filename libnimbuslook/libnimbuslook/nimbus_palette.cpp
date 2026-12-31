// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnimbuslook/nimbus_look.hpp>
#include <libnimbuslook/private/nimbus_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace nimbuslook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;

// A role and its colors (docs/looks/nimbus-look.md, "Colors").
struct Role {
  ColorRole which;
  gfx::Color light;
  gfx::Color dark;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .light = hex(0xD6D9DF),
     .dark = hex(0x3C3F41)},
    {.which = ColorRole::panel_text,
     .light = hex(0x000000),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::document_background,
     .light = hex(0xFFFFFF),
     .dark = hex(0x2B2B2B)},
    {.which = ColorRole::document_text,
     .light = hex(0x000000),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::control_background,
     .light = hex(0xE9ECF2),
     .dark = hex(0x4B5057)},
    {.which = ColorRole::control_text,
     .light = hex(0x000000),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::control_border,
     .light = hex(0x9297A1),
     .dark = hex(0x5A5F66)},
    {.which = ColorRole::control_mark,
     .light = hex(0x000000),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::shine, .light = hex(0xF7F8FA), .dark = hex(0x6B7078)},
    {.which = ColorRole::shadow, .light = hex(0xA9B0BE), .dark = hex(0x343940)},
    {.which = ColorRole::scroll_bar_thumb,
     .light = hex(0xA3B8CB),
     .dark = hex(0x3A4C60)},
    {.which = ColorRole::menu_background,
     .light = hex(0xEDEFF2),
     .dark = hex(0x33363A)},
    {.which = ColorRole::menu_item_text,
     .light = hex(0x232323),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::list_background,
     .light = hex(0xFFFFFF),
     .dark = hex(0x2B2B2B)},
    {.which = ColorRole::list_item_text,
     .light = hex(0x000000),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::window_tab,
     .light = hex(0xC6C9D0),
     .dark = hex(0x4A4F57)},
    {.which = ColorRole::window_text,
     .light = hex(0x000000),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::window_border,
     .light = hex(0x2B2E33),
     .dark = hex(0x000000)},
    {.which = ColorRole::window_inactive_border,
     .light = hex(0x888D97),
     .dark = hex(0x1B1D21)},
    {.which = ColorRole::window_inactive_tab,
     .light = hex(0xC0C4CB),
     .dark = hex(0x45484C)},
    {.which = ColorRole::window_inactive_text,
     .light = hex(0x8E8F91),
     .dark = hex(0xC4C6C9)},
    {.which = ColorRole::tool_tip_background,
     .light = hex(0xF2F2BD),
     .dark = hex(0x4B4B3A)},
    {.which = ColorRole::tool_tip_text,
     .light = hex(0x000000),
     .dark = hex(0xE6E6E6)},
    // The orange of what is done stays with any accent, as in Nimbus.
    {.which = ColorRole::status_bar,
     .light = details::own_orange,
     .dark = details::own_orange},
    // Nimbus has no invalid fields: its red.
    {.which = ColorRole::failure,
     .light = hex(0xA92E22),
     .dark = hex(0xFF8A8A)},
    {.which = ColorRole::link_text,
     .light = hex(0x2F5CB4),
     .dark = hex(0x8AB4F0)},
    {.which = ColorRole::link_hover,
     .light = hex(0x2F5CB4),
     .dark = hex(0x8AB4F0)},
    {.which = ColorRole::link_active,
     .light = hex(0xA92E22),
     .dark = hex(0xFF8A8A)},
    {.which = ColorRole::link_visited,
     .light = hex(0x6B3FA0),
     .dark = hex(0xC0A0E8)},
});

// The ring of the focus belongs to Nimbus' blue.
constexpr gfx::Color own_focus = hex(0x73A4D1);

}  // namespace

Palette nimbus_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Nimbus has no counterpart for (the desktop,
  // the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.dark : role.light);
  }

  // Everything chosen has one color. A translucent one is seen as it would look
  // on a window.
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  const gfx::Color chosen = accent.has_value() && accent->is_valid()
                                ? details::over(*accent, panel)
                                : details::own_accent;
  const gfx::Color text = details::text_on(chosen);
  for (const ColorRole role :
       {ColorRole::menu_selected_background, ColorRole::menu_selected_border,
        ColorRole::list_selected_background}) {
    palette.set(role, chosen);
  }
  for (const ColorRole role : {ColorRole::menu_selected_item_text,
                               ColorRole::list_selected_item_text}) {
    palette.set(role, text);
  }
  palette.set(ColorRole::keyboard_navigation,
              details::shifted(own_focus, details::own_accent, chosen));
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.35F;
  palette.set(ColorRole::control_highlight, chosen.with_alpha(highlight));
  return palette;
}

}  // namespace nimbuslook
