// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Oxygen for NewGUI: its id, the look, its registration
/// and its palette.

#include <liboxygenlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace oxygenlook {

/// The id of the look Oxygen in a look registry and in the setting that
/// names an application's look.
inline constexpr std::string_view oxygen_look_id = "oxygen";

/// Makes the look Oxygen: the controls, menus, lists and window frames of
/// KDE's Oxygen 6.7, light and dark. It is drawn from measured
/// sizes and colors (docs/looks/oxygen-look.md) and contains no part of the
/// theme itself.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBOXYGENLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_oxygen_look();

/// Adds the look Oxygen to \a registry under oxygen_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBOXYGENLOOK_EXPORT std::expected<void, ngui::Error> register_oxygen_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Oxygen, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark true for Oxygen's dark variant, false for the light one.
/// \param accent The system's accent color. std::nullopt gives Oxygen's
/// blue, \#43ACE8, in the dark variant its orange, \#F79F52.
/// \return The palette.
[[nodiscard]] LIBOXYGENLOOK_EXPORT ngui::look::Palette oxygen_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace oxygenlook
