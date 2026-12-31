// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look KDE 2 for NewGUI: its id, the look, its
/// registration and its palette.

#include <libkde2look/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace kde2look {

/// The id of the look KDE 2 in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view kde2_look_id = "kde2";

/// Makes the look KDE 2: the controls of KDE 2 in its default style and the
/// window frame its window manager KWin draws by default. It is drawn from
/// sizes and colors measured in Debian 3.0 (docs/looks/kde2-look.md), and
/// contains no part of KDE or Qt.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBKDE2LOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_kde2_look();

/// Adds the look KDE 2 to \a registry under kde2_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBKDE2LOOK_EXPORT std::expected<void, ngui::Error> register_kde2_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look KDE 2, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; KDE 2 itself has no
/// such colors.
/// \param accent The system's accent color, that of titles and of what is
/// chosen. std::nullopt gives KDE's blue.
/// \return The palette.
[[nodiscard]] LIBKDE2LOOK_EXPORT ngui::look::Palette kde2_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace kde2look
