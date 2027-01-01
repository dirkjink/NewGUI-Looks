// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnextsteplook/nextstep_look.hpp>
#include <libnextsteplook/private/nextstep_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace nextsteplook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::black;
using details::dark_gray;
using details::hex;
using details::light_gray;
using details::white;

// A role and its color (docs/looks/nextstep-look.md, "Colors").
struct Role {
  ColorRole which;
  gfx::Color color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background, .color = light_gray},
    {.which = ColorRole::panel_text, .color = black},
    {.which = ColorRole::document_background, .color = white},
    {.which = ColorRole::document_text, .color = black},
    {.which = ColorRole::control_background, .color = light_gray},
    {.which = ColorRole::control_text, .color = black},
    {.which = ColorRole::control_border, .color = dark_gray},
    {.which = ColorRole::control_mark, .color = black},
    {.which = ColorRole::scroll_bar_thumb, .color = light_gray},
    // what is selected is white, in menus and lists
    {.which = ColorRole::menu_background, .color = light_gray},
    {.which = ColorRole::menu_item_text, .color = black},
    {.which = ColorRole::menu_selected_background, .color = white},
    {.which = ColorRole::menu_selected_border, .color = dark_gray},
    {.which = ColorRole::menu_selected_item_text, .color = black},
    {.which = ColorRole::list_background, .color = light_gray},
    {.which = ColorRole::list_item_text, .color = black},
    {.which = ColorRole::list_selected_background, .color = white},
    {.which = ColorRole::list_selected_item_text, .color = black},
    // window frames, where the active one has the accent
    {.which = ColorRole::window_border, .color = black},
    {.which = ColorRole::window_inactive_tab, .color = light_gray},
    {.which = ColorRole::window_inactive_text, .color = black},
    {.which = ColorRole::window_inactive_border, .color = black},
    {.which = ColorRole::tool_tip_background, .color = hex(0xFFFFE6)},
    {.which = ColorRole::tool_tip_text, .color = black},
    // the dotted line of the focus
    {.which = ColorRole::keyboard_navigation, .color = black},
    // NeXTSTEP has no colors for errors and links: a dark red, and the text's
    {.which = ColorRole::failure, .color = hex(0xA00000)},
    {.which = ColorRole::link_text, .color = black},
    {.which = ColorRole::link_hover, .color = black},
    {.which = ColorRole::link_active, .color = black},
    {.which = ColorRole::link_visited, .color = black},
});

}  // namespace

Palette nextstep_palette(bool /*dark*/,
                         const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles NeXTSTEP has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button). NeXTSTEP has one variant.
  Palette palette = Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, role.color);
  }

  const gfx::Color base =
      accent.has_value() && accent->is_valid() ? *accent : details::own_accent;
  const gfx::Color bar = details::bar_color_of(base);
  palette.set(ColorRole::window_tab, base);
  palette.set(ColorRole::window_text, details::text_on(base));
  palette.set(ColorRole::status_bar, bar);
  // NewGUI fills the bars of a list with this color and writes text over them;
  // it lets the row through, so that the text can be read
  constexpr float highlight = 0.5F;
  palette.set(ColorRole::control_highlight, bar.with_alpha(highlight));
  return palette;
}

}  // namespace nextsteplook
