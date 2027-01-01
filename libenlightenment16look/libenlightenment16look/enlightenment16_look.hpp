// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Enlightenment 0.16 for NewGUI: its id, the look, its
/// registration and its palette.

#include <libenlightenment16look/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace enlightenment16look {

/// The id of the look Enlightenment 0.16 in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view enlightenment16_look_id = "enlightenment16";

/// Makes the look Enlightenment 0.16: the controls, the menus and the window
/// frame of the window manager Enlightenment 0.16 in its theme Winter, the one
/// it starts with in Debian 3.1. It is drawn from sizes and colors measured
/// there (docs/looks/enlightenment16-look.md), and contains no part of them.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBENLIGHTENMENT16LOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_enlightenment16_look();

/// Adds the look Enlightenment 0.16 to \a registry under
/// enlightenment16_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBENLIGHTENMENT16LOOK_EXPORT std::expected<void, ngui::Error>
register_enlightenment16_look(ngui::look::LookRegistry& registry);

/// The colors of the look Enlightenment 0.16, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; Enlightenment itself has
/// no such colors.
/// \param accent The system's accent color, that of what is active: title bars,
/// what is chosen or on, progress bars. std::nullopt gives Enlightenment's
/// blue.
/// \return The palette.
[[nodiscard]] LIBENLIGHTENMENT16LOOK_EXPORT ngui::look::Palette
enlightenment16_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace enlightenment16look
