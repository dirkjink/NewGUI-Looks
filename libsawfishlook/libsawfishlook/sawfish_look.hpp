// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Sawfish for NewGUI: its id, the look, its
/// registration and its palette.

#include <libsawfishlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace sawfishlook {

/// The id of the look Sawfish in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view sawfish_look_id = "sawfish";

/// Makes the look Sawfish: the window frame of the window manager Sawfish in
/// its theme microGUI, and controls and menus designed from the same surfaces,
/// lines and signs. It is drawn from sizes and colors measured in Debian 3.1
/// (docs/looks/sawfish-look.md), and contains no part of the theme.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBSAWFISHLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_sawfish_look();

/// Adds the look Sawfish to \a registry under sawfish_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBSAWFISHLOOK_EXPORT std::expected<void, ngui::Error> register_sawfish_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Sawfish, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; Sawfish itself has
/// no such colors.
/// \param accent The system's accent color, that of what is active: title bars,
/// what is chosen or on, progress bars. std::nullopt gives the theme's blue.
/// \return The palette.
[[nodiscard]] LIBSAWFISHLOOK_EXPORT ngui::look::Palette sawfish_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace sawfishlook
