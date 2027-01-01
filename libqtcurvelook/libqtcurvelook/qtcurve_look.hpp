// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look QtCurve for NewGUI: its id, the look, its
/// registration and its palette.

#include <libqtcurvelook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace qtcurvelook {

/// The id of the look QtCurve in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view qtcurve_look_id = "qtcurve";

/// Makes the look QtCurve: the controls, menus, lists and window frames of
/// the style QtCurve for KDE. It is drawn from sizes measured in KDE 4
/// (docs/looks/qtcurve-look.md) and contains no part of it.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBQTCURVELOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_qtcurve_look();

/// Adds the look QtCurve to \a registry under qtcurve_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBQTCURVELOOK_EXPORT std::expected<void, ngui::Error> register_qtcurve_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look QtCurve, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark.
/// \param accent The system's accent color, the color of everything chosen; the
/// blue of controls follows it. std::nullopt gives the blue of QtCurve.
/// \return The palette.
[[nodiscard]] LIBQTCURVELOOK_EXPORT ngui::look::Palette qtcurve_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace qtcurvelook
