// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libctwmlook/ctwm_look.hpp>
#include <libctwmlook/private/ctwm_colors.hpp>

#include <libathenalook/athena_look.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/palette.hpp>

#include <optional>

namespace ctwmlook {

namespace gfx = ngui::gfx;
using ngui::look::ColorRole;
using ngui::look::Palette;

Palette ctwm_palette(bool dark, const std::optional<gfx::Color>& accent) {
  // the controls are Athena's
  Palette palette = athenalook::athena_palette(dark);
  const gfx::Color active =
      accent.has_value() && accent->is_valid() ? *accent : details::own_accent;
  // the edges; the title bar between them has one color for all windows
  palette.set(ColorRole::window_tab, active);
  palette.set(ColorRole::window_border, active);
  palette.set(ColorRole::window_text, details::title_text);
  palette.set(ColorRole::window_inactive_tab, details::inactive_edge);
  palette.set(ColorRole::window_inactive_border, details::inactive_edge);
  palette.set(ColorRole::window_inactive_text, details::title_text);
  return palette;
}

}  // namespace ctwmlook
