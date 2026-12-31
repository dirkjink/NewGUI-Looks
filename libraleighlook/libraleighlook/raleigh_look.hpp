// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Raleigh for NewGUI: its id, the look, its
/// registration and its palette.

#include <libraleighlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace raleighlook {

/// The id of the look Raleigh in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view raleigh_look_id = "raleigh";

/// Makes the look Raleigh: the controls of GTK 2 without any theme and the
/// window frame of the default theme of the window manager Metacity. It is
/// drawn from sizes and colors measured in Debian 3.1
/// (docs/looks/raleigh-look.md), and contains no part of GTK or Metacity.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBRALEIGHLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_raleigh_look();

/// Adds the look Raleigh to \a registry under raleigh_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBRALEIGHLOOK_EXPORT std::expected<void, ngui::Error> register_raleigh_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Raleigh, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; Raleigh itself has no
/// such colors.
/// \param accent The system's accent color, that of titles and of what is
/// chosen. std::nullopt gives Raleigh's blue.
/// \return The palette.
[[nodiscard]] LIBRALEIGHLOOK_EXPORT ngui::look::Palette raleigh_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace raleighlook
