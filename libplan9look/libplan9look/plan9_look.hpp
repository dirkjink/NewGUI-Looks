// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Plan 9 for NewGUI: its id, the look, its
/// registration and its palette.

#include <libplan9look/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace plan9look {

/// The id of the look Plan 9 in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view plan9_look_id = "plan9";

/// Makes the look Plan 9: the frames and menus of the window system rio, the
/// colors of the editor Acme and the controls of the libraries libpanel and
/// libcontrol. It is drawn from sizes measured in 9front, today's Plan 9
/// (docs/looks/plan9-look.md), and contains no part of it.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBPLAN9LOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_plan9_look();

/// Adds the look Plan 9 to \a registry under plan9_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBPLAN9LOOK_EXPORT std::expected<void, ngui::Error> register_plan9_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Plan 9, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark: the colors of rio with
/// its option -b.
/// \param accent The system's accent color, the color of window frames, the
/// focus and progress bars. std::nullopt gives those of rio.
/// \return The palette.
[[nodiscard]] LIBPLAN9LOOK_EXPORT ngui::look::Palette plan9_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace plan9look
