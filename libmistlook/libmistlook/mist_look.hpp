// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Mist for NewGUI: its id, the look, its
/// registration and its palette.

#include <libmistlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace mistlook {

/// The id of the look Mist in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view mist_look_id = "mist";

/// Makes the look Mist: the controls and the window frame of Ximian's theme
/// Mist for GTK 2 and the window manager Metacity. It is drawn from sizes and
/// colors measured in Debian 3.1 (docs/looks/mist-look.md), and contains no
/// part of the theme.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBMISTLOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_mist_look();

/// Adds the look Mist to \a registry under mist_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBMISTLOOK_EXPORT std::expected<void, ngui::Error> register_mist_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Mist, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; Mist itself has no
/// such colors.
/// \param accent The system's accent color, that of titles and of what is
/// chosen. std::nullopt gives Mist's blue.
/// \return The palette.
[[nodiscard]] LIBMISTLOOK_EXPORT ngui::look::Palette mist_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace mistlook
