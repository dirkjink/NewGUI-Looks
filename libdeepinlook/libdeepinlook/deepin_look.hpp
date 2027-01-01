// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Deepin for NewGUI: its id, the look, its registration
/// and its palette.

#include <libdeepinlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace deepinlook {

/// The id of the look Deepin in a look registry and in the setting that
/// names an application's look.
inline constexpr std::string_view deepin_look_id = "deepin";

/// Makes the look Deepin: the controls, menus, lists and window frames of
/// the Deepin desktop, light and dark. It is drawn from measured
/// sizes and colors (docs/looks/deepin-look.md) and contains no part of the
/// theme itself.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBDEEPINLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_deepin_look();

/// Adds the look Deepin to \a registry under deepin_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBDEEPINLOOK_EXPORT std::expected<void, ngui::Error> register_deepin_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Deepin, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark true for Deepin's dark variant, false for the light one.
/// \param accent The system's accent color. std::nullopt gives Deepin's
/// blue, \#0081FF, in the dark variant \#024CCA.
/// \return The palette.
[[nodiscard]] LIBDEEPINLOOK_EXPORT ngui::look::Palette deepin_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace deepinlook
