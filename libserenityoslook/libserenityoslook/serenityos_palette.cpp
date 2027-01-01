// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libserenityoslook/private/serenityos_colors.hpp>
#include <libserenityoslook/serenityos_look.hpp>

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <array>
#include <optional>

namespace serenityoslook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

namespace {

using details::hex;

// A role and its colors (docs/looks/serenityos-look.md, "Colors"): the light
// ones of the scheme "Default", the dark ones of "Dark".
struct Role {
  ColorRole which;
  gfx::Color light;
  gfx::Color dark;
};

constexpr gfx::Color window = hex(0xD4D0C8);
constexpr gfx::Color dark_window = hex(0x323232);
constexpr gfx::Color button = hex(0xD4D0C8);
constexpr gfx::Color dark_button = hex(0x555555);
constexpr gfx::Color field = hex(0xFFFFFF);
constexpr gfx::Color dark_field = hex(0x424242);
constexpr gfx::Color text = hex(0x000000);
constexpr gfx::Color dark_text = hex(0xFFFFFF);
constexpr gfx::Color inactive_text = hex(0xD5D0C7);

constexpr auto roles = std::to_array<Role>({
    {.which = ColorRole::panel_background,
     .light = window,
     .dark = dark_window},
    {.which = ColorRole::panel_text, .light = text, .dark = dark_text},
    {.which = ColorRole::document_background,
     .light = field,
     .dark = dark_field},
    {.which = ColorRole::document_text, .light = text, .dark = dark_text},
    {.which = ColorRole::control_background,
     .light = button,
     .dark = dark_button},
    {.which = ColorRole::control_text, .light = text, .dark = dark_text},
    {.which = ColorRole::control_border,
     .light = hex(0x404040),
     .dark = hex(0x2E2F30)},
    {.which = ColorRole::control_mark, .light = text, .dark = dark_text},
    {.which = ColorRole::keyboard_navigation,
     .light = hex(0x909090),
     .dark = hex(0x606060)},
    {.which = ColorRole::scroll_bar_thumb,
     .light = button,
     .dark = dark_button},
    {.which = ColorRole::menu_background,
     .light = field,
     .dark = hex(0x444444)},
    {.which = ColorRole::menu_item_text, .light = text, .dark = dark_text},
    {.which = ColorRole::list_background, .light = field, .dark = dark_field},
    {.which = ColorRole::list_item_text, .light = text, .dark = dark_text},
    // window frames, where the active one has the accent
    {.which = ColorRole::window_border, .light = button, .dark = dark_button},
    {.which = ColorRole::window_inactive_border,
     .light = button,
     .dark = dark_button},
    {.which = ColorRole::window_inactive_tab,
     .light = details::inactive_caption,
     .dark = details::dark_inactive_caption},
    {.which = ColorRole::window_inactive_text,
     .light = inactive_text,
     .dark = inactive_text},
    {.which = ColorRole::tool_tip_background,
     .light = hex(0xFFFFE1),
     .dark = hex(0x444444)},
    {.which = ColorRole::tool_tip_text, .light = text, .dark = dark_text},
    // SerenityOS has no color for errors
    {.which = ColorRole::failure,
     .light = hex(0xC00000),
     .dark = hex(0xFF8A8A)},
    {.which = ColorRole::link_text,
     .light = hex(0x0000FF),
     .dark = hex(0x8888CC)},
    {.which = ColorRole::link_hover,
     .light = hex(0x0000FF),
     .dark = hex(0x8888CC)},
    {.which = ColorRole::link_active,
     .light = hex(0xFF0000),
     .dark = hex(0xCC8888)},
    {.which = ColorRole::link_visited,
     .light = hex(0xFF00FF),
     .dark = hex(0xCC88CC)},
});

}  // namespace

Palette serenityos_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // NewGUI's colors for the roles SerenityOS has no counterpart for (the
  // desktop, shine and shadow, the pulse of a default button)
  Palette palette = dark ? Palette::dark() : Palette::light();
  for (const Role& role : roles) {
    palette.set(role.which, dark ? role.dark : role.light);
  }

  const bool given = accent.has_value() && accent->is_valid();
  const gfx::Color own = dark ? details::own_dark_accent : details::own_accent;
  const gfx::Color caption = given ? *accent : own;
  palette.set(ColorRole::window_tab, caption);
  palette.set(ColorRole::status_bar, caption);
  palette.set(ColorRole::window_text, details::text_on(caption));

  const gfx::Color own_selection = dark ? hex(0x14141A) : hex(0x84351A);
  const gfx::Color selection = given ? *accent : own_selection;
  palette.set(ColorRole::list_selected_background, selection);
  palette.set(ColorRole::list_selected_item_text, details::text_on(selection));

  // an item of a menu gets a third of it on white; in "Dark" it is gray
  constexpr float third = 0.33F;
  const gfx::Color light_item =
      given ? details::over(selection.with_alpha(third), field) : hex(0xD2C0B6);
  const gfx::Color item = dark ? hex(0x666666) : light_item;
  constexpr float line = 0.5F;
  palette.set(ColorRole::menu_selected_background, item);
  palette.set(ColorRole::menu_selected_border, details::toned(item, line));
  palette.set(ColorRole::menu_selected_item_text, dark ? dark_text : text);

  // NewGUI fills the bars of a list with this color and writes text over them;
  // it lets the row through, so that the text of a selected row can be read too
  constexpr float highlight = 0.5F;
  palette.set(ColorRole::control_highlight,
              caption.with_alpha(caption.a * highlight));
  return palette;
}

}  // namespace serenityoslook
