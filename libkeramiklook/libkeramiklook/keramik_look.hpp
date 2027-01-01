// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Keramik for NewGUI: its id, the look, its
/// registration and its palette.

#include <libkeramiklook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace keramiklook {

/// The id of the look Keramik in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view keramik_look_id = "keramik";

/// Makes the look Keramik: the controls, menus, lists and window frames of
/// KDE 3's style of that name. It is drawn from sizes measured in KDE 3.5
/// (docs/looks/keramik-look.md) and contains no part of it.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBKERAMIKLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_keramik_look();

/// Adds the look Keramik to \a registry under keramik_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBKERAMIKLOOK_EXPORT std::expected<void, ngui::Error> register_keramik_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Keramik, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark.
/// \param accent The system's accent color, the color of everything chosen and
/// of the title bar. std::nullopt gives the blue of Keramik.
/// \return The palette.
[[nodiscard]] LIBKERAMIKLOOK_EXPORT ngui::look::Palette keramik_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace keramiklook
