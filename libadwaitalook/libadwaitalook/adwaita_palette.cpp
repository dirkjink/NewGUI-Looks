// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libadwaitalook/adwaita_look.hpp>
#include <libadwaitalook/private/adwaita_colors.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace adwaitalook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;
using details::Shade;

// A role and its color (docs/looks/adwaita-look.md, "Palette"). Colors the
// theme gives as translucent are what one sees on the window's background,
// since NewGUI's drawing code takes the palette's colors as opaque.
struct Role {
  ColorRole which;
  Shade color;
};

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .color = {.light = hex(0xFAFAFB), .dark = hex(0x222226)}},
    {.which = ColorRole::panel_text,
     .color = {.light = hex(0x323236), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::document_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x1D1D20)}},
    {.which = ColorRole::document_text,
     .color = {.light = hex(0x333337), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::control_background,
     .color = {.light = hex(0xE6E6E7), .dark = hex(0x38383B)}},
    {.which = ColorRole::control_text,
     .color = {.light = hex(0x323236), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::control_border,
     .color = {.light = hex(0xDDDDDD), .dark = hex(0x434346)}},
    // menus
    {.which = ColorRole::menu_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x36363A)}},
    {.which = ColorRole::menu_item_text,
     .color = {.light = hex(0x333337), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::menu_selected_background,
     .color = {.light = hex(0xEBEBEB), .dark = hex(0x4A4A4D)}},
    {.which = ColorRole::menu_selected_border,
     .color = {.light = hex(0xEBEBEB), .dark = hex(0x4A4A4D)}},
    {.which = ColorRole::menu_selected_item_text,
     .color = {.light = hex(0x333337), .dark = hex(0xFFFFFF)}},
    // lists; the selection is a tint of the accent
    {.which = ColorRole::list_background,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x1D1D20)}},
    {.which = ColorRole::list_item_text,
     .color = {.light = hex(0x333337), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::list_selected_item_text,
     .color = {.light = hex(0x333337), .dark = hex(0xFFFFFF)}},
    // window frames
    {.which = ColorRole::window_tab,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0x2E2E32)}},
    {.which = ColorRole::window_text,
     .color = {.light = hex(0x333337), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::window_border,
     .color = {.light = hex(0xDFDFE0), .dark = hex(0x18181C)}},
    {.which = ColorRole::window_inactive_tab,
     .color = {.light = hex(0xFAFAFB), .dark = hex(0x222226)}},
    {.which = ColorRole::window_inactive_text,
     .color = {.light = hex(0x969699), .dark = hex(0x919193)}},
    {.which = ColorRole::window_inactive_border,
     .color = {.light = hex(0xDFDFE0), .dark = hex(0x18181C)}},
    // the rest
    {.which = ColorRole::scroll_bar_thumb,
     .color = {.light = hex(0xD3D3D4), .dark = hex(0x4E4E51)}},
    {.which = ColorRole::tool_tip_background,
     .color = {.light = hex(0x323236), .dark = hex(0x07070C)}},
    {.which = ColorRole::tool_tip_text,
     .color = {.light = hex(0xFFFFFF), .dark = hex(0xFFFFFF)}},
    {.which = ColorRole::success,
     .color = {.light = hex(0x007C3D), .dark = hex(0x78E9AB)}},
    {.which = ColorRole::failure,
     .color = {.light = hex(0xC30000), .dark = hex(0xFF938C)}},
});

}  // namespace

Palette adwaita_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles Adwaita has no counterpart for (the desktop,
  // shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.color.dark : role.color.light);
  }

  const gfx::Color base = accent.has_value() && accent->is_valid()
                              ? *accent
                              : details::adwaita_accent;
  palette.set(ColorRole::control_highlight, base);
  palette.set(ColorRole::status_bar, base);
  palette.set(ColorRole::control_mark, base);
  constexpr float selection_opacity = 0.25F;
  palette.set(ColorRole::list_selected_background,
              details::over(base.with_alpha(selection_opacity),
                            palette.get(ColorRole::list_background)));
  const gfx::Color readable = details::standalone_accent(base, dark);
  palette.set(ColorRole::link_text, readable);
  palette.set(ColorRole::link_active, readable);
  // measured for the theme's blue only; another accent's links keep one tone
  constexpr details::Shade hovered{.light = hex(0x006ADB),
                                   .dark = hex(0xCCEDFF)};
  palette.set(ColorRole::link_hover, base == details::adwaita_accent
                                         ? hovered.for_palette(palette)
                                         : readable);
  constexpr details::Shade visited_tint{.light = hex(0x000006, 1.0F / 6),
                                        .dark = hex(0xFFFFFF, 0.2F)};
  palette.set(ColorRole::link_visited,
              details::over(visited_tint.for_palette(palette), readable));
  palette.set(ColorRole::keyboard_navigation,
              details::over(readable.with_alpha(details::focus_opacity),
                            palette.get(ColorRole::panel_background)));
  return palette;
}

}  // namespace adwaitalook
