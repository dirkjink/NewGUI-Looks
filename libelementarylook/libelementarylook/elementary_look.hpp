// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The elementary look for NewGUI: its id, the look, its registration
/// and its palette.

#include <libelementarylook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace elementarylook {

/// The id of the elementary look in a look registry and in the setting that
/// names an application's look.
inline constexpr std::string_view elementary_look_id = "elementary";

/// Makes the elementary look: the controls, menus, lists and window frames of
/// elementary OS (stylesheet 8.2), light and dark. It is drawn from measured
/// sizes and colors (docs/looks/elementary-look.md) and contains no part of the
/// stylesheet itself.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBELEMENTARYLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_elementary_look();

/// Adds the elementary look to \a registry under elementary_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBELEMENTARYLOOK_EXPORT std::expected<void, ngui::Error>
register_elementary_look(ngui::look::LookRegistry& registry);

/// The colors of the elementary look, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark true for elementary's dark variant, false for the light one.
/// \param accent The system's accent color. std::nullopt gives elementary's
/// blueberry, \#58AEF9, in the dark variant \#50A3F3.
/// \return The palette.
[[nodiscard]] LIBELEMENTARYLOOK_EXPORT ngui::look::Palette elementary_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace elementarylook
