// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Fluxbox for NewGUI: its id, the look, its
/// registration and its palette.

#include <libfluxboxlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace fluxboxlook {

/// The id of the look Fluxbox in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view fluxbox_look_id = "fluxbox";

/// Makes the look Fluxbox: the menus and the window frame of the window manager
/// Fluxbox in its style Meta, the one it starts with in Debian 3.1, and
/// controls made from the same parts. It is drawn from sizes and colors
/// measured there (docs/looks/fluxbox-look.md), and contains no part of them.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBFLUXBOXLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_fluxbox_look();

/// Adds the look Fluxbox to \a registry under fluxbox_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBFLUXBOXLOOK_EXPORT std::expected<void, ngui::Error> register_fluxbox_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Fluxbox, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; Fluxbox itself has
/// no such colors.
/// \param accent The system's accent color, that of what is active: title bars,
/// what is chosen or on, progress bars. std::nullopt gives Fluxbox's blue.
/// \return The palette.
[[nodiscard]] LIBFLUXBOXLOOK_EXPORT ngui::look::Palette fluxbox_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace fluxboxlook
