// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The Yaru look for NewGUI: its id, the look, its registration and its
/// palette.

#include <libyarulook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace yarulook {

/// The id of the Yaru look in a look registry and in the setting that names
/// an application's look.
inline constexpr std::string_view yaru_look_id = "yaru";

/// Makes the Yaru look: the controls, menus, lists and window frames of the
/// Ubuntu desktop (GNOME with the theme Yaru of Ubuntu 24.04), light and dark.
/// It is drawn from measured sizes and colors (docs/yaru-measurements.md) and
/// contains no part of the theme itself.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBYARULOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_yaru_look();

/// Adds the Yaru look to \a registry under yaru_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBYARULOOK_EXPORT std::expected<void, ngui::Error> register_yaru_look(
    ngui::look::LookRegistry& registry);

/// The colors of the Yaru look, which it also supplies as the application's
/// palette (ControlLook::colors()).
/// \param dark true for Yaru's dark variant, false for the light one.
/// \param accent The system's accent color. std::nullopt or Yaru's orange,
/// \#E95420, gives the theme's own colors; from any other color the look
/// derives its tones (check marks, focus ring, links) as the theme does from
/// its orange.
/// \return The palette.
[[nodiscard]] LIBYARULOOK_EXPORT ngui::look::Palette yaru_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace yarulook
