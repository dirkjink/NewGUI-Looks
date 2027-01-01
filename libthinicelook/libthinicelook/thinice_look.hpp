// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look ThinIce for NewGUI: its id, the look, its
/// registration and its palette.

#include <libthinicelook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace thinicelook {

/// The id of the look ThinIce in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view thinice_look_id = "thinice";

/// Makes the look ThinIce: the controls of the theme ThinIce for GTK 2 and the
/// frame Simple of the window manager Metacity. It is drawn from sizes
/// and colors measured in Debian 3.1 (docs/looks/thinice-look.md), and contains
/// no part of them.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBTHINICELOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_thinice_look();

/// Adds the look ThinIce to \a registry under thinice_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBTHINICELOOK_EXPORT std::expected<void, ngui::Error> register_thinice_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look ThinIce, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; ThinIce itself has no
/// such colors.
/// \param accent The system's accent color, that of titles and of what is
/// chosen. std::nullopt gives ThinIce's blue.
/// \return The palette.
[[nodiscard]] LIBTHINICELOOK_EXPORT ngui::look::Palette thinice_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace thinicelook
