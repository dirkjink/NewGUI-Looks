// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libqtcurvelook/private/qtcurve_colors.hpp>
#include <libqtcurvelook/qtcurve_look.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace qtcurvelook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;

// A role and its colors (docs/looks/qtcurve-look.md, "Colors").
struct Role {
  ColorRole which;
  gfx::Color light;
  gfx::Color dark;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .light = hex(0xD6D2D0),
     .dark = hex(0x3C3C3C)},
    {.which = ColorRole::panel_text,
     .light = hex(0x221F1E),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::document_background,
     .light = hex(0xFFFFFF),
     .dark = hex(0x262626)},
    {.which = ColorRole::document_text,
     .light = hex(0x1F1C1B),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::control_background,
     .light = hex(0xDFDCD9),
     .dark = hex(0x3C3C3C)},
    {.which = ColorRole::control_text,
     .light = hex(0x221F1E),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::control_border,
     .light = hex(0xA39C99),
     .dark = hex(0x2C2C2C)},
    {.which = ColorRole::control_mark,
     .light = hex(0x221F1E),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::shine, .light = hex(0xF5F4F3), .dark = hex(0x454545)},
    {.which = ColorRole::shadow, .light = hex(0xA39C99), .dark = hex(0x2C2C2C)},
    {.which = ColorRole::scroll_bar_thumb,
     .light = hex(0xDFDCD9),
     .dark = hex(0x3C3C3C)},
    {.which = ColorRole::menu_background,
     .light = hex(0xD9D6D4),
     .dark = hex(0x3D3D3D)},
    {.which = ColorRole::menu_item_text,
     .light = hex(0x221F1E),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::menu_selected_background,
     .light = hex(0xB8B3B0),
     .dark = hex(0x333333)},
    {.which = ColorRole::menu_selected_border,
     .light = hex(0xB8B3B0),
     .dark = hex(0x333333)},
    {.which = ColorRole::menu_selected_item_text,
     .light = hex(0x221F1E),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::list_background,
     .light = hex(0xFFFFFF),
     .dark = hex(0x262626)},
    {.which = ColorRole::list_item_text,
     .light = hex(0x1F1C1B),
     .dark = hex(0xE6E6E6)},
    {.which = ColorRole::window_inactive_border,
     .light = hex(0xD6D2D0),
     .dark = hex(0x3C3C3C)},
    {.which = ColorRole::window_inactive_tab,
     .light = hex(0xD6D2D0),
     .dark = hex(0x3C3C3C)},
    {.which = ColorRole::window_inactive_text,
     .light = hex(0x8B8987),
     .dark = hex(0xABABAB)},
    {.which = ColorRole::tool_tip_background,
     .light = hex(0x181513),
     .dark = hex(0x181513)},
    {.which = ColorRole::tool_tip_text,
     .light = hex(0xE7FDFF),
     .dark = hex(0xE7FDFF)},
    // QtCurve has no invalid fields: the red of KDE's colors for a mistake.
    {.which = ColorRole::failure,
     .light = hex(0xBF0303),
     .dark = hex(0xFF8A8A)},
    {.which = ColorRole::link_text,
     .light = hex(0x0057AE),
     .dark = hex(0x7FB8F0)},
    {.which = ColorRole::link_hover,
     .light = hex(0x0057AE),
     .dark = hex(0x7FB8F0)},
    {.which = ColorRole::link_active,
     .light = hex(0xBF0303),
     .dark = hex(0xFF8A8A)},
    {.which = ColorRole::link_visited,
     .light = hex(0x644A9B),
     .dark = hex(0xC0A8E8)},
});

}  // namespace

Palette qtcurve_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles QtCurve has no counterpart for (the desktop,
  // the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.dark : role.light);
  }

  // Everything chosen has one color, and so has the active window. A
  // translucent one is seen as it would look on a window.
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  const gfx::Color chosen = accent.has_value() && accent->is_valid()
                                ? details::over(*accent, panel)
                                : details::own_accent;
  for (const ColorRole role :
       {ColorRole::list_selected_background, ColorRole::status_bar,
        ColorRole::window_tab, ColorRole::window_border}) {
    palette.set(role, chosen);
  }
  for (const ColorRole role :
       {ColorRole::list_selected_item_text, ColorRole::window_text}) {
    palette.set(role, details::text_on(chosen));
  }
  // the line of what has the focus or is under the mouse
  palette.set(ColorRole::keyboard_navigation,
              details::shade(chosen, details::factor::line));
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.35F;
  palette.set(ColorRole::control_highlight, chosen.with_alpha(highlight));
  return palette;
}

}  // namespace qtcurvelook
