// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowsclassiclook/private/windows_classic_colors.hpp>
#include <libwindowsclassiclook/windows_classic_look.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace windowsclassiclook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;

// A role and its colors (docs/looks/windows-classic-look.md, "Colors"): the
// light ones of the scheme "Windows Standard", the dark ones the look's own.
struct Role {
  ColorRole which;
  gfx::Color light;
  gfx::Color dark;
};

constexpr gfx::Color face = hex(0xD4D0C8);
constexpr gfx::Color dark_face = hex(0x3C3A36);
constexpr gfx::Color shadow = hex(0x808080);
constexpr gfx::Color field = hex(0xFFFFFF);
constexpr gfx::Color dark_field = hex(0x24231F);
constexpr gfx::Color text = hex(0x000000);
constexpr gfx::Color dark_text = hex(0xE8E6E0);

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background, .light = face, .dark = dark_face},
    {.which = ColorRole::panel_text, .light = text, .dark = dark_text},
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
    // window frames, where the active one has the accent
    {.which = ColorRole::window_border, .light = face, .dark = dark_face},
    {.which = ColorRole::window_inactive_border,
     .light = face,
     .dark = dark_face},
    {.which = ColorRole::window_inactive_tab,
     .light = details::inactive_caption,
     .dark = hex(0x4E4C48)},
    {.which = ColorRole::window_inactive_text, .light = face, .dark = face},
    {.which = ColorRole::tool_tip_background,
     .light = hex(0xFFFFE1),
     .dark = hex(0xFFFFE1)},
    {.which = ColorRole::tool_tip_text, .light = text, .dark = text},
    // Windows has no color for errors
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

Palette windows_classic_palette(bool dark,
                                const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Windows has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.dark : role.light);
  }

  // the navy would hardly stand out from a dark window
  const gfx::Color own = dark ? hex(0x2F55A8) : details::own_accent;
  const gfx::Color base =
      accent.has_value() && accent->is_valid() ? *accent : own;
  const gfx::Color on_base = details::text_on(base);
  for (const ColorRole role :
       {ColorRole::window_tab, ColorRole::menu_selected_background,
        ColorRole::menu_selected_border, ColorRole::list_selected_background,
        ColorRole::status_bar}) {
    palette.set(role, base);
  }
  for (const ColorRole role :
       {ColorRole::window_text, ColorRole::menu_selected_item_text,
        ColorRole::list_selected_item_text}) {
    palette.set(role, on_base);
  }
  // NewGUI fills the bars of a list with this color and writes text over them;
  // it lets the row through, so that the text of a selected row can be read too
  constexpr float highlight = 0.5F;
  palette.set(ColorRole::control_highlight,
              base.with_alpha(base.a * highlight));
  return palette;
}

}  // namespace windowsclassiclook
