// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Ocean Dream for NewGUI: its id, the look, its registration
/// and its palette.

#include <liboceandreamlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace oceandreamlook {

/// The id of the look Ocean Dream in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view ocean_dream_look_id = "ocean-dream";

/// Makes the look Ocean Dream: controls, menus and window frames of GNOME's
/// theme Ocean Dream in Debian 3.1. It is drawn from sizes and colors measured
/// there (docs/looks/ocean-dream-look.md), and contains no part of the theme.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBOCEANDREAMLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_ocean_dream_look();

/// Adds the look Ocean Dream to \a registry under ocean_dream_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBOCEANDREAMLOOK_EXPORT std::expected<void, ngui::Error>
register_ocean_dream_look(ngui::look::LookRegistry& registry);

/// The colors of the look Ocean Dream, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; the theme itself has
/// only light colors.
/// \param accent The system's accent color, which marks, progress bars and what
/// is chosen follow, but not the window frame. std::nullopt gives the
/// original's blue.
/// \return The palette.
[[nodiscard]] LIBOCEANDREAMLOOK_EXPORT ngui::look::Palette ocean_dream_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace oceandreamlook
