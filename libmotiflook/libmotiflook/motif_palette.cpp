// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmotiflook/motif_look.hpp>
#include <libmotiflook/private/motif_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace motiflook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;

// A role and its color (docs/looks/motif-look.md, "Colors").
struct Role {
  ColorRole which;
  gfx::Color color;
};

// The surfaces of CDE's default palette, and what follows from them
constexpr gfx::Color window = hex(0xC6B2A8);
constexpr gfx::Color window_pressed = hex(0xA8978F);
constexpr gfx::Color window_dark = hex(0x6B605B);
constexpr gfx::Color menu = hex(0x4992A7);
constexpr gfx::Color menu_pressed = hex(0x3E7C8E);
constexpr gfx::Color field = hex(0x686F82);
constexpr gfx::Color black = hex(0x000000);
constexpr gfx::Color white = hex(0xFFFFFF);

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background, .color = window},
    {.which = ColorRole::panel_text, .color = black},
    {.which = ColorRole::document_background, .color = field},
    {.which = ColorRole::document_text, .color = white},
    {.which = ColorRole::control_background, .color = window},
    {.which = ColorRole::control_text, .color = black},
    {.which = ColorRole::control_border, .color = window_dark},
    {.which = ColorRole::control_mark, .color = black},
    {.which = ColorRole::status_bar, .color = window_pressed},
    {.which = ColorRole::scroll_bar_thumb, .color = window},
    {.which = ColorRole::menu_background, .color = menu},
    {.which = ColorRole::menu_item_text, .color = white},
    {.which = ColorRole::menu_selected_background, .color = menu_pressed},
    {.which = ColorRole::menu_selected_border, .color = menu_pressed},
    {.which = ColorRole::menu_selected_item_text, .color = white},
    // a selected row has the colors of the others the other way round
    {.which = ColorRole::list_background, .color = field},
    {.which = ColorRole::list_item_text, .color = white},
    {.which = ColorRole::list_selected_background, .color = white},
    {.which = ColorRole::list_selected_item_text, .color = field},
    // window frames, where the active one has the accent
    {.which = ColorRole::window_inactive_tab, .color = hex(0x999999)},
    {.which = ColorRole::window_inactive_text, .color = white},
    {.which = ColorRole::window_inactive_border, .color = hex(0x4F4F4F)},
    {.which = ColorRole::tool_tip_background, .color = window},
    {.which = ColorRole::tool_tip_text, .color = black},
    // Motif has no colors for errors and links: a dark red, and the text's
    {.which = ColorRole::failure, .color = hex(0xA00000)},
    {.which = ColorRole::link_text, .color = black},
    {.which = ColorRole::link_hover, .color = black},
    {.which = ColorRole::link_active, .color = black},
    {.which = ColorRole::link_visited, .color = black},
});

}  // namespace

Palette motif_palette(bool /*dark*/, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Motif has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button). CDE's default palette has
  // one variant only.
  Palette palette = Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, role.color);
  }

  const gfx::Color base =
      accent.has_value() && accent->is_valid() ? *accent : details::own_accent;
  palette.set(ColorRole::window_tab, base);
  palette.set(ColorRole::keyboard_navigation, base);
  palette.set(ColorRole::window_border, details::shades_of(base).dark);
  palette.set(ColorRole::window_text, details::text_on(base));
  // NewGUI fills the bars of a list with this color and writes text over them;
  // it lets the row through, so that the text of a selected row can be read too
  constexpr float highlight = 0.5F;
  palette.set(ColorRole::control_highlight,
              base.with_alpha(base.a * highlight));
  return palette;
}

}  // namespace motiflook
