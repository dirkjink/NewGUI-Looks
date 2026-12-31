// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Openbox for NewGUI: its id, the look, its
/// registration and its palette.

#include <libopenboxlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace openboxlook {

/// The id of the look Openbox in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view openbox_look_id = "openbox";

/// Makes the look Openbox: the menus and the window frame of the window manager
/// Openbox in its theme TheBear, the one it starts with in Debian 3.1, and
/// controls made from the same parts. It is drawn from sizes and colors
/// measured there (docs/looks/openbox-look.md), and contains no part of them.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBOPENBOXLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_openbox_look();

/// Adds the look Openbox to \a registry under openbox_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBOPENBOXLOOK_EXPORT std::expected<void, ngui::Error> register_openbox_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Openbox, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; Openbox itself has
/// no such colors.
/// \param accent The system's accent color, that of what is active: title bars,
/// what is chosen or on, progress bars. std::nullopt gives Openbox's blue.
/// \return The palette.
[[nodiscard]] LIBOPENBOXLOOK_EXPORT ngui::look::Palette openbox_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace openboxlook
