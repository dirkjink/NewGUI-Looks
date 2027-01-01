// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Nimbus for NewGUI: its id, the look, its
/// registration and its palette.

#include <libnimbuslook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace nimbuslook {

/// The id of the look Nimbus in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view nimbus_look_id = "nimbus";

/// Makes the look Nimbus: the controls, menus, lists and window frames of
/// Java's look of this name. It is drawn from sizes measured in OpenJDK
/// (docs/looks/nimbus-look.md) and contains no part of it.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBNIMBUSLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_nimbus_look();

/// Adds the look Nimbus to \a registry under nimbus_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBNIMBUSLOOK_EXPORT std::expected<void, ngui::Error> register_nimbus_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Nimbus, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark.
/// \param accent The system's accent color, the color of everything chosen; the
/// blue of controls follows it. std::nullopt gives the blue of Nimbus.
/// \return The palette.
[[nodiscard]] LIBNIMBUSLOOK_EXPORT ngui::look::Palette nimbus_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace nimbuslook
