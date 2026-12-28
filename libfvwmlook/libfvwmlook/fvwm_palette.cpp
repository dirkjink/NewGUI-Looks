// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfvwmlook/fvwm_look.hpp>
#include <libfvwmlook/private/fvwm_colors.hpp>

#include <libathenalook/athena_look.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace fvwmlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette fvwm_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // the controls are Athena's
  Palette palette = athenalook::athena_palette(dark);
  const gfx::Color active =
      accent.has_value() && accent->is_valid() ? *accent : details::own_accent;
  const gfx::Color inactive = details::hex(0x8B0000);
  palette.set(ColorRole::window_tab, active);
  palette.set(ColorRole::window_border, active);
  palette.set(ColorRole::window_text, details::title_on(active));
  palette.set(ColorRole::window_inactive_tab, inactive);
  palette.set(ColorRole::window_inactive_border, inactive);
  palette.set(ColorRole::window_inactive_text, details::title_on(inactive));
  return palette;
}

}  // namespace fvwmlook
