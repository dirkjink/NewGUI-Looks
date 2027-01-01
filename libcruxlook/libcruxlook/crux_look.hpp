// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Crux for NewGUI: its id, the look, its
/// registration and its palette.

#include <libcruxlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace cruxlook {

/// The id of the look Crux in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view crux_look_id = "crux";

/// Makes the look Crux: the controls of Eazel's theme for GTK and the window
/// frames of its theme for Metacity. It is drawn from sizes and colors measured
/// in Debian 3.1 (docs/looks/crux-look.md), and contains no part of it.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBCRUXLOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_crux_look();

/// Adds the look Crux to \a registry under crux_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBCRUXLOOK_EXPORT std::expected<void, ngui::Error> register_crux_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Crux, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; Crux itself has no
/// such colors.
/// \param accent The system's accent color, that of title bars, thumbs,
/// progress bars and what is chosen. std::nullopt gives Crux's blue-green.
/// \return The palette.
[[nodiscard]] LIBCRUXLOOK_EXPORT ngui::look::Palette crux_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace cruxlook
