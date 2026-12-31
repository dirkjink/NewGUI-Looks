// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfusionlook/fusion_look.hpp>
#include <libfusionlook/private/fusion_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace fusionlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;

// A role and its colors (docs/looks/fusion-look.md, "Colors").
struct Role {
  ColorRole which;
  gfx::Color light;
  gfx::Color dark;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .light = hex(0xEFEFEF),
     .dark = hex(0x323232)},
    {.which = ColorRole::panel_text,
     .light = hex(0x000000),
     .dark = hex(0xF0F0F0)},
    {.which = ColorRole::document_background,
     .light = hex(0xFFFFFF),
     .dark = hex(0x242424)},
    {.which = ColorRole::document_text,
     .light = hex(0x000000),
     .dark = hex(0xF0F0F0)},
    {.which = ColorRole::control_background,
     .light = hex(0xFBFBFB),
     .dark = hex(0x3E3E3E)},
    {.which = ColorRole::control_text,
     .light = hex(0x000000),
     .dark = hex(0xF0F0F0)},
    {.which = ColorRole::control_border,
     .light = hex(0xABABAB),
     .dark = hex(0x242424)},
    {.which = ColorRole::control_mark,
     .light = hex(0x000000),
     .dark = hex(0xC8C8C8)},
    {.which = ColorRole::shine, .light = hex(0xFDFDFD), .dark = hex(0x464646)},
    {.which = ColorRole::shadow, .light = hex(0xEDEDED), .dark = hex(0x3B3B3B)},
    {.which = ColorRole::scroll_bar_thumb,
     .light = hex(0xFBFBFB),
     .dark = hex(0x3E3E3E)},
    {.which = ColorRole::menu_background,
     .light = hex(0xFFFFFF),
     .dark = hex(0x272727)},
    {.which = ColorRole::menu_item_text,
     .light = hex(0x000000),
     .dark = hex(0xF0F0F0)},
    {.which = ColorRole::list_background,
     .light = hex(0xFFFFFF),
     .dark = hex(0x242424)},
    {.which = ColorRole::list_item_text,
     .light = hex(0x000000),
     .dark = hex(0xF0F0F0)},
    {.which = ColorRole::window_inactive_border,
     .light = hex(0x989898),
     .dark = hex(0x202020)},
    {.which = ColorRole::window_inactive_tab,
     .light = hex(0xEFEFEF),
     .dark = hex(0x323232)},
    {.which = ColorRole::window_inactive_text,
     .light = hex(0x000000),
     .dark = hex(0xF0F0F0)},
    {.which = ColorRole::tool_tip_background,
     .light = hex(0xFFFFDC),
     .dark = hex(0xFFFFDC)},
    {.which = ColorRole::tool_tip_text,
     .light = hex(0x000000),
     .dark = hex(0x000000)},
    // Fusion has no invalid fields.
    {.which = ColorRole::failure,
     .light = hex(0xB00020),
     .dark = hex(0xFF8A8A)},
    {.which = ColorRole::link_text,
     .light = hex(0x0000FF),
     .dark = hex(0x308CC6)},
    {.which = ColorRole::link_hover,
     .light = hex(0x0000FF),
     .dark = hex(0x308CC6)},
    {.which = ColorRole::link_active,
     .light = hex(0xB00020),
     .dark = hex(0xFF8A8A)},
    {.which = ColorRole::link_visited,
     .light = hex(0xFF00FF),
     .dark = hex(0xFF00FF)},
});

// What is chosen. Lines around it are darker.
constexpr gfx::Color own_accent = hex(0x308CC6);
constexpr float focus_line = 0.8F;
constexpr float window_line = 0.556F;

}  // namespace

Palette fusion_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Fusion has no counterpart for (the desktop,
  // the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.dark : role.light);
  }

  // Everything chosen has one color, the title bar of the active window too.
  // A translucent one is seen as it would look on a window.
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  const gfx::Color chosen = accent.has_value() && accent->is_valid()
                                ? details::over(*accent, panel)
                                : own_accent;
  const gfx::Color text = details::text_on(chosen);
  for (const ColorRole role : {ColorRole::menu_selected_background,
                               ColorRole::list_selected_background,
                               ColorRole::window_tab, ColorRole::status_bar}) {
    palette.set(role, chosen);
  }
  for (const ColorRole role :
       {ColorRole::menu_selected_item_text, ColorRole::list_selected_item_text,
        ColorRole::window_text}) {
    palette.set(role, text);
  }
  const gfx::Color line = details::times(chosen, focus_line);
  palette.set(ColorRole::menu_selected_border, line);
  palette.set(ColorRole::keyboard_navigation, line);
  palette.set(ColorRole::window_border, details::times(chosen, window_line));
  // NewGUI fills the bars of a list with this color and writes text over them,
  // which has to stay readable
  constexpr float highlight = 0.35F;
  palette.set(ColorRole::control_highlight, chosen.with_alpha(highlight));
  return palette;
}

}  // namespace fusionlook
