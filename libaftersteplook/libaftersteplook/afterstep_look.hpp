// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look AfterStep for NewGUI: its id, the look, its
/// registration and its palette.

#include <libaftersteplook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace aftersteplook {

/// The id of the look AfterStep in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view afterstep_look_id = "afterstep";

/// Makes the look AfterStep: the menus and the window frame of the window
/// manager AfterStep in the look it starts with in Debian 3.1, and controls
/// made from the same parts. It is drawn from sizes and colors measured there
/// (docs/looks/afterstep-look.md), and contains no part of them.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBAFTERSTEPLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_afterstep_look();

/// Adds the look AfterStep to \a registry under afterstep_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBAFTERSTEPLOOK_EXPORT std::expected<void, ngui::Error>
register_afterstep_look(ngui::look::LookRegistry& registry);

/// The colors of the look AfterStep, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; AfterStep itself has
/// no such colors.
/// \param accent The system's accent color, that of what is active: title bars,
/// what is chosen or on, progress bars. std::nullopt gives AfterStep's brown.
/// \return The palette.
[[nodiscard]] LIBAFTERSTEPLOOK_EXPORT ngui::look::Palette afterstep_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace aftersteplook
