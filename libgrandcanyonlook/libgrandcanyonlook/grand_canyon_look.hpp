// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Grand Canyon for NewGUI: its id, the look, its registration
/// and its palette.

#include <libgrandcanyonlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace grandcanyonlook {

/// The id of the look Grand Canyon in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view grand_canyon_look_id = "grand-canyon";

/// Makes the look Grand Canyon: controls, menus and window frames of GNOME's
/// theme Grand Canyon in Debian 3.1. It is drawn from sizes and colors
/// measured there (docs/looks/grand-canyon-look.md), and contains no part of
/// the theme.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBGRANDCANYONLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_grand_canyon_look();

/// Adds the look Grand Canyon to \a registry under grand_canyon_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBGRANDCANYONLOOK_EXPORT std::expected<void, ngui::Error>
register_grand_canyon_look(ngui::look::LookRegistry& registry);

/// The colors of the look Grand Canyon, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; the theme itself has
/// only light colors.
/// \param accent The system's accent color, which all rose surfaces and the
/// title bar follow. std::nullopt gives the original's rose.
/// \return The palette.
[[nodiscard]] LIBGRANDCANYONLOOK_EXPORT ngui::look::Palette
grand_canyon_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace grandcanyonlook
