// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Esco for NewGUI: its id, the look, its
/// registration and its palette.

#include <libescolook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace escolook {

/// The id of the look Esco in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view esco_look_id = "esco";

/// Makes the look Esco: the window frame that the window manager Metacity draws
/// in its theme Esco, in Debian 3.1, and controls and menus designed from the
/// same surfaces, lines and signs. It is drawn from sizes and colors measured
/// there (docs/looks/esco-look.md), and contains no part of the theme.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBESCOLOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_esco_look();

/// Adds the look Esco to \a registry under esco_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBESCOLOOK_EXPORT std::expected<void, ngui::Error> register_esco_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Esco, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; Esco itself
/// takes its colors from GTK.
/// \param accent The system's accent color, that of what is active: title bars,
/// what is chosen or on, progress bars. std::nullopt gives GTK's blue.
/// \return The palette.
[[nodiscard]] LIBESCOLOOK_EXPORT ngui::look::Palette esco_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace escolook
