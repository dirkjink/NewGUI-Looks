// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Industrial for NewGUI: its id, the look, its
/// registration and its palette.

#include <libindustriallook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace industriallook {

/// The id of the look Industrial in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view industrial_look_id = "industrial";

/// Makes the look Industrial: the controls of Ximian's theme for GTK and the
/// window frames of the theme for its window manager. It is drawn from sizes
/// and colors measured in Debian 3.1 (docs/looks/industrial-look.md), and
/// contains no part of it.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBINDUSTRIALLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_industrial_look();

/// Adds the look Industrial to \a registry under industrial_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBINDUSTRIALLOOK_EXPORT std::expected<void, ngui::Error>
register_industrial_look(ngui::look::LookRegistry& registry);

/// The colors of the look Industrial, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; Industrial itself has no
/// such colors.
/// \param accent The system's accent color, that of title bars and of what
/// is chosen. std::nullopt gives Industrial's blue.
/// \return The palette.
[[nodiscard]] LIBINDUSTRIALLOOK_EXPORT ngui::look::Palette industrial_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace industriallook
