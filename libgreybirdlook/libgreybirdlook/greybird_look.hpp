// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Greybird for NewGUI: its id, the look, its registration
/// and its palette.

#include <libgreybirdlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace greybirdlook {

/// The id of the look Greybird in a look registry and in the setting that
/// names an application's look.
inline constexpr std::string_view greybird_look_id = "greybird";

/// Makes the look Greybird: the controls, menus, lists and window frames of
/// the theme Greybird 3.23 for Xfce, light and dark. It is drawn from measured
/// sizes and colors (docs/looks/greybird-look.md) and contains no part of the
/// theme itself.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBGREYBIRDLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_greybird_look();

/// Adds the look Greybird to \a registry under greybird_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBGREYBIRDLOOK_EXPORT std::expected<void, ngui::Error> register_greybird_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Greybird, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark true for Greybird's dark variant, false for the light one.
/// \param accent The system's accent color. std::nullopt gives Greybird's
/// blue, \#398EE7, in the dark variant \#145BA6.
/// \return The palette.
[[nodiscard]] LIBGREYBIRDLOOK_EXPORT ngui::look::Palette greybird_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace greybirdlook
