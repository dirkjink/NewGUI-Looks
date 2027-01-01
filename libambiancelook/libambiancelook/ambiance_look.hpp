// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Ambiance for NewGUI: its id, the look, its registration
/// and its palette.

#include <libambiancelook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace ambiancelook {

/// The id of the look Ambiance in a look registry and in the setting that
/// names an application's look.
inline constexpr std::string_view ambiance_look_id = "ambiance";

/// Makes the look Ambiance: the controls, menus, lists and window frames of
/// Ubuntu's former theme Ambiance 24.04. It is drawn from measured sizes
/// and colors (docs/looks/ambiance-look.md) and contains no part of the theme
/// itself.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBAMBIANCELOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_ambiance_look();

/// Adds the look Ambiance to \a registry under ambiance_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBAMBIANCELOOK_EXPORT std::expected<void, ngui::Error> register_ambiance_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Ambiance, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Without effect: the theme has a light variant only.
/// \param accent The system's accent color. std::nullopt gives Ambiance's
/// orange, \#F07746.
/// \return The palette.
[[nodiscard]] LIBAMBIANCELOOK_EXPORT ngui::look::Palette ambiance_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace ambiancelook
