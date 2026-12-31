// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplastiklook/plastik_look.hpp>
#include <libplastiklook/private/plastik_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace plastiklook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;

// A role and its colors (docs/looks/plastik-look.md, "Colors").
struct Role {
  ColorRole which;
  gfx::Color light;
  gfx::Color dark;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .light = hex(0xEFEFEF),
     .dark = hex(0x426794)},
    {.which = ColorRole::panel_text,
     .light = hex(0x000000),
     .dark = hex(0xFFFFFF)},
    {.which = ColorRole::document_background,
     .light = hex(0xFFFFFF),
     .dark = hex(0x002A4E)},
    {.which = ColorRole::document_text,
     .light = hex(0x000000),
     .dark = hex(0xDCDCDC)},
    {.which = ColorRole::control_background,
     .light = hex(0xDDDFE4),
     .dark = hex(0x426794)},
    {.which = ColorRole::control_text,
     .light = hex(0x000000),
     .dark = hex(0xFFFFFF)},
    {.which = ColorRole::control_border,
     .light = hex(0x919294),
     .dark = hex(0x29425F)},
    {.which = ColorRole::control_mark,
     .light = hex(0x323232),
     .dark = hex(0x889097)},
    {.which = ColorRole::shine, .light = hex(0xEEEFF6), .dark = hex(0x466E9E)},
    {.which = ColorRole::shadow, .light = hex(0xCCCCD2), .dark = hex(0x3B5E87)},
    {.which = ColorRole::scroll_bar_thumb,
     .light = hex(0xDDDFE4),
     .dark = hex(0x426794)},
    {.which = ColorRole::menu_background,
     .light = hex(0xFAFAFA),
     .dark = hex(0x456C9B)},
    {.which = ColorRole::menu_item_text,
     .light = hex(0x000000),
     .dark = hex(0xFFFFFF)},
    {.which = ColorRole::list_background,
     .light = hex(0xFFFFFF),
     .dark = hex(0x002A4E)},
    {.which = ColorRole::list_item_text,
     .light = hex(0x000000),
     .dark = hex(0xDCDCDC)},
    {.which = ColorRole::window_inactive_border,
     .light = hex(0x4E555D),
     .dark = hex(0x21334A)},
    {.which = ColorRole::window_inactive_tab,
     .light = hex(0x9DAABA),
     .dark = hex(0x426794)},
    {.which = ColorRole::window_inactive_text,
     .light = hex(0xDDDDDD),
     .dark = hex(0x002A4E)},
    {.which = ColorRole::tool_tip_background,
     .light = hex(0xFFFFDC),
     .dark = hex(0xFFFFDC)},
    {.which = ColorRole::tool_tip_text,
     .light = hex(0x000000),
     .dark = hex(0x000000)},
    // Plastik has no invalid fields.
    {.which = ColorRole::failure,
     .light = hex(0xB00020),
     .dark = hex(0xFF8A8A)},
    {.which = ColorRole::link_text,
     .light = hex(0x0000EE),
     .dark = hex(0x00FFFF)},
    {.which = ColorRole::link_hover,
     .light = hex(0x0000EE),
     .dark = hex(0x00FFFF)},
    {.which = ColorRole::link_active,
     .light = hex(0xB00020),
     .dark = hex(0xFF8A8A)},
    {.which = ColorRole::link_visited,
     .light = hex(0x52188B),
     .dark = hex(0xC0C0FF)},
});

// What is chosen, and the title bar of the active window, in KDE's color
// schemes "Plastik" and "Dark Blue".
constexpr gfx::Color own_accent = hex(0x678DB2);
constexpr gfx::Color own_dark_accent = hex(0x5CB3FF);
constexpr gfx::Color own_title = hex(0x418EDC);
constexpr gfx::Color own_dark_title = hex(0x416594);
constexpr float window_line = 0.5F;

}  // namespace

Palette plastik_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Plastik has no counterpart for (the desktop,
  // the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.dark : role.light);
  }

  // Everything chosen has one color. An accent colors the title bar of the
  // active window too, which has a tone of its own without one. A translucent
  // accent is seen as it would look on a window.
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  gfx::Color chosen = dark ? own_dark_accent : own_accent;
  gfx::Color title = dark ? own_dark_title : own_title;
  if (accent.has_value() && accent->is_valid()) {
    chosen = details::over(*accent, panel);
    title = chosen;
  }
  for (const ColorRole role :
       {ColorRole::menu_selected_background,
        ColorRole::list_selected_background, ColorRole::status_bar}) {
    palette.set(role, chosen);
  }
  for (const ColorRole role : {ColorRole::menu_selected_item_text,
                               ColorRole::list_selected_item_text}) {
    palette.set(role, details::text_on(chosen));
  }
  palette.set(ColorRole::menu_selected_border, chosen);
  palette.set(ColorRole::window_tab, title);
  palette.set(ColorRole::window_text, details::text_on(title));
  palette.set(ColorRole::window_border, details::times(title, window_line));
  // the line around a field with the focus: a little of the field's color in it
  constexpr float base_part = 0.15F;
  palette.set(
      ColorRole::keyboard_navigation,
      details::over(
          palette.get(ColorRole::document_background).with_alpha(base_part),
          chosen));
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.35F;
  palette.set(ColorRole::control_highlight, chosen.with_alpha(highlight));
  return palette;
}

}  // namespace plastiklook
