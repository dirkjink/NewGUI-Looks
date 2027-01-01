// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Waimea for NewGUI: its id, the look, its
/// registration and its palette.

#include <libwaimealook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace waimealook {

/// The id of the look Waimea in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view waimea_look_id = "waimea";

/// Makes the look Waimea: the window frame of the window manager Waimea in
/// its default style, in Debian 3.1, and controls and
/// menus designed from the same surfaces, lines and signs. It is drawn from
/// sizes and colors measured there (docs/looks/waimea-look.md), and contains no
/// part of the theme.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBWAIMEALOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_waimea_look();

/// Adds the look Waimea to \a registry under waimea_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBWAIMEALOOK_EXPORT std::expected<void, ngui::Error> register_waimea_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Waimea, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; Waimea itself has
/// no such colors.
/// \param accent The system's accent color, that of what is active: title bars,
/// what is chosen or on, progress bars. std::nullopt gives the style's blue.
/// \return The palette.
[[nodiscard]] LIBWAIMEALOOK_EXPORT ngui::look::Palette waimea_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace waimealook
