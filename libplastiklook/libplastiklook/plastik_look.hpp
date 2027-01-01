// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Plastik for NewGUI: its id, the look, its
/// registration and its palette.

#include <libplastiklook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace plastiklook {

/// The id of the look Plastik in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view plastik_look_id = "plastik";

/// Makes the look Plastik: the controls, menus, lists and window frames of
/// KDE 3's style of that name. It is drawn from sizes measured in KDE 3.5
/// (docs/looks/plastik-look.md) and contains no part of it.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBPLASTIKLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_plastik_look();

/// Adds the look Plastik to \a registry under plastik_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBPLASTIKLOOK_EXPORT std::expected<void, ngui::Error> register_plastik_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Plastik, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark.
/// \param accent The system's accent color, the color of everything chosen and
/// of the title bar. std::nullopt gives the blue of Plastik.
/// \return The palette.
[[nodiscard]] LIBPLASTIKLOOK_EXPORT ngui::look::Palette plastik_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace plastiklook
