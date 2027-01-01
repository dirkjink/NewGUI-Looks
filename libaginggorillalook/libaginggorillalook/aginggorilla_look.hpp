// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look AgingGorilla for NewGUI: its id, the look, its
/// registration and its palette.

#include <libaginggorillalook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace aginggorillalook {

/// The id of the look AgingGorilla in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view aginggorilla_look_id = "aginggorilla";

/// Makes the look AgingGorilla: the window frame that the window manager
/// Metacity draws in its theme AgingGorilla, in Debian 3.1, and controls and
/// menus designed from the same surfaces, lines and signs. It is drawn from
/// sizes and colors measured there (docs/looks/aginggorilla-look.md), and
/// contains no part of the theme.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBAGINGGORILLALOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_aginggorilla_look();

/// Adds the look AgingGorilla to \a registry under aginggorilla_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBAGINGGORILLALOOK_EXPORT std::expected<void, ngui::Error>
register_aginggorilla_look(ngui::look::LookRegistry& registry);

/// The colors of the look AgingGorilla, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; AgingGorilla itself takes
/// only the color of windows from GTK.
/// \param accent The system's accent color, that of the round buttons, of
/// progress bars and handles. std::nullopt gives the original's gold.
/// \return The palette.
[[nodiscard]] LIBAGINGGORILLALOOK_EXPORT ngui::look::Palette
aginggorilla_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace aginggorillalook
