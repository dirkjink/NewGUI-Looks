// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libathenalook/athena_look.hpp>
#include <libathenalook/private/athena_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace athenalook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;

// The colors the X Toolkit exchanges with the option -rv, and what follows from
// them (docs/looks/athena-look.md, "Colors").
struct Colors {
  gfx::Color paper;
  gfx::Color ink;
  gfx::Color failure;  // Athena has none for errors
};
constexpr Colors light_colors{
    .paper = hex(0xFFFFFF), .ink = hex(0x000000), .failure = hex(0xA00000)};
constexpr Colors dark_colors{
    .paper = hex(0x000000), .ink = hex(0xFFFFFF), .failure = hex(0xFF6060)};

constexpr auto paper_roles = std::to_array<ColorRole>(
    {ColorRole::panel_background, ColorRole::document_background,
     ColorRole::control_background, ColorRole::menu_background,
     ColorRole::menu_selected_item_text, ColorRole::list_background,
     ColorRole::list_selected_item_text, ColorRole::tool_tip_background});
// the text of links too: Athena has none
constexpr auto ink_roles = std::to_array<ColorRole>(
    {ColorRole::panel_text, ColorRole::document_text, ColorRole::control_text,
     ColorRole::control_border, ColorRole::control_mark,
     ColorRole::keyboard_navigation, ColorRole::menu_item_text,
     ColorRole::menu_selected_background, ColorRole::menu_selected_border,
     ColorRole::list_item_text, ColorRole::list_selected_background,
     ColorRole::tool_tip_text, ColorRole::link_text, ColorRole::link_hover,
     ColorRole::link_active, ColorRole::link_visited});

}  // namespace

Palette athena_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Athena has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  const Colors& colors = dark ? dark_colors : light_colors;
  for (const ColorRole role : paper_roles) {
    palette.set(role, colors.paper);
  }
  for (const ColorRole role : ink_roles) {
    palette.set(role, colors.ink);
  }
  palette.set(ColorRole::failure, colors.failure);
  constexpr float half = 0.5F;
  const gfx::Color gray = details::mixed(colors.paper, colors.ink, half);
  palette.set(ColorRole::status_bar, gray);
  palette.set(ColorRole::scroll_bar_thumb, gray);
  // NewGUI fills the bars of a list with this color and writes text over them;
  // it lets the row through, so that the text of a selected row can be read too
  palette.set(ColorRole::control_highlight, gray.with_alpha(half));

  // the frame of twm, whose title bars have one color with and without the
  // focus
  const gfx::Color title =
      accent.has_value() && accent->is_valid() ? *accent : details::own_accent;
  for (const ColorRole role :
       {ColorRole::window_tab, ColorRole::window_inactive_tab}) {
    palette.set(role, title);
  }
  for (const ColorRole role :
       {ColorRole::window_text, ColorRole::window_inactive_text}) {
    palette.set(role, details::title_on(title));
  }
  palette.set(ColorRole::window_border, hex(0x708090));
  palette.set(ColorRole::window_inactive_border, hex(0x808080));
  return palette;
}

}  // namespace athenalook
