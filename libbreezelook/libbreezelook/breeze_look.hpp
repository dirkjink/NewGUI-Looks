// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The Breeze look for NewGUI: its id, the look, its registration and
/// its palette.

#include <libbreezelook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace breezelook {

/// The id of the Breeze look in a look registry and in the setting that names
/// an application's look.
inline constexpr std::string_view breeze_look_id = "breeze";

/// Makes the Breeze look: the controls, menus, lists and window frames of the
/// KDE Plasma desktop (Breeze 6.7), light and dark. It is drawn from
/// measured sizes and colors (docs/looks/breeze-look.md) and contains no part
/// of the theme itself.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBBREEZELOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_breeze_look();

/// Adds the Breeze look to \a registry under breeze_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBBREEZELOOK_EXPORT std::expected<void, ngui::Error> register_breeze_look(
    ngui::look::LookRegistry& registry);

/// The colors of the Breeze look, which it also supplies as the application's
/// palette (ControlLook::colors()).
/// \param dark true for Breeze's dark variant, false for the light one.
/// \param accent The system's accent color. std::nullopt gives Breeze's blue,
/// \#3DAEE9.
/// \return The palette.
[[nodiscard]] LIBBREEZELOOK_EXPORT ngui::look::Palette breeze_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace breezelook
