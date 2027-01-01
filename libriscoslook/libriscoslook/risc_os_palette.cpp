// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libriscoslook/private/risc_os_colors.hpp>
#include <libriscoslook/risc_os_look.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace riscoslook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;

// A role and its colors (docs/looks/risc-os-look.md, "Colors"): the light ones
// as RISC OS comes with them, the dark ones the look's own.
struct Role {
  ColorRole which;
  gfx::Color light;
  gfx::Color dark;
};

constexpr gfx::Color face = hex(0xDDDDDD);
constexpr gfx::Color dark_face = hex(0x3A3A3A);
constexpr gfx::Color paper = hex(0xFFFFFF);
constexpr gfx::Color dark_paper = hex(0x262626);
constexpr gfx::Color text = hex(0x000000);
constexpr gfx::Color dark_text = hex(0xE6E6E6);
// the frame of a window, without the focus and with it
constexpr gfx::Color frame = hex(0xBBBBBB);
constexpr gfx::Color dark_frame = hex(0x4A4A4A);
constexpr gfx::Color cream = hex(0xEEEEBB);
constexpr gfx::Color dark_cream = hex(0x56562E);

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background, .light = face, .dark = dark_face},
    {.which = ColorRole::panel_text, .light = text, .dark = dark_text},
    {.which = ColorRole::document_background,
     .light = paper,
     .dark = dark_paper},
    {.which = ColorRole::document_text, .light = text, .dark = dark_text},
    {.which = ColorRole::control_background, .light = face, .dark = dark_face},
    {.which = ColorRole::control_text, .light = text, .dark = dark_text},
    // the line around what one can write in
    {.which = ColorRole::control_border, .light = text, .dark = dark_text},
    {.which = ColorRole::control_mark, .light = text, .dark = dark_text},
    {.which = ColorRole::keyboard_navigation, .light = text, .dark = dark_text},
    {.which = ColorRole::scroll_bar_thumb,
     .light = hex(0xD8D8D8),
     .dark = hex(0x565656)},
    {.which = ColorRole::menu_background, .light = paper, .dark = dark_paper},
    {.which = ColorRole::menu_item_text, .light = text, .dark = dark_text},
    // what is chosen exchanges the colors of text and background
    {.which = ColorRole::menu_selected_background,
     .light = text,
     .dark = dark_text},
    {.which = ColorRole::menu_selected_border,
     .light = text,
     .dark = dark_text},
    {.which = ColorRole::menu_selected_item_text,
     .light = paper,
     .dark = dark_paper},
    {.which = ColorRole::list_background, .light = paper, .dark = dark_paper},
    {.which = ColorRole::list_item_text, .light = text, .dark = dark_text},
    {.which = ColorRole::list_selected_background,
     .light = text,
     .dark = dark_text},
    {.which = ColorRole::list_selected_item_text,
     .light = paper,
     .dark = dark_paper},
    // window frames: black lines, and the title bar cream with the focus
    {.which = ColorRole::window_border, .light = text, .dark = text},
    {.which = ColorRole::window_inactive_border, .light = text, .dark = text},
    {.which = ColorRole::window_tab, .light = cream, .dark = dark_cream},
    {.which = ColorRole::window_text, .light = text, .dark = dark_text},
    {.which = ColorRole::window_inactive_tab,
     .light = frame,
     .dark = dark_frame},
    {.which = ColorRole::window_inactive_text,
     .light = text,
     .dark = dark_text},
    {.which = ColorRole::tool_tip_background, .light = face, .dark = dark_face},
    {.which = ColorRole::tool_tip_text, .light = text, .dark = dark_text},
    // RISC OS has no color for errors
    {.which = ColorRole::failure,
     .light = hex(0xC00000),
     .dark = hex(0xFF8A8A)},
    {.which = ColorRole::link_text,
     .light = hex(0x0000C0),
     .dark = hex(0x8AB4FF)},
    {.which = ColorRole::link_hover,
     .light = hex(0x0000C0),
     .dark = hex(0x8AB4FF)},
    {.which = ColorRole::link_active,
     .light = hex(0xC00000),
     .dark = hex(0xFF8A8A)},
    {.which = ColorRole::link_visited,
     .light = hex(0x800080),
     .dark = hex(0xD0A0E0)},
});

}  // namespace

Palette risc_os_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles RISC OS has no counterpart for (the
  // desktop, shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.dark : role.light);
  }

  // the gray would hardly stand out from a dark window
  const gfx::Color own = dark ? hex(0xA0A0A0) : details::own_accent;
  const gfx::Color fill =
      accent.has_value() && accent->is_valid() ? *accent : own;
  palette.set(ColorRole::status_bar, fill);
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.3F;
  palette.set(ColorRole::control_highlight,
              fill.with_alpha(fill.a * highlight));
  return palette;
}

}  // namespace riscoslook
