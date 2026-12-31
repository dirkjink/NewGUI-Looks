// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look KDE 1 for NewGUI: its id, the look, its
/// registration and its palette.

#include <libkde1look/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace kde1look {

/// The id of the look KDE 1 in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view kde1_look_id = "kde1";

/// Makes the look KDE 1: the controls of KDE 1 in its default style and the
/// window frame its window manager kwm draws by default. It is drawn from sizes
/// and colors measured in Red Hat Linux 6.2 (docs/looks/kde1-look.md), and
/// contains no part of KDE or Qt.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBKDE1LOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_kde1_look();

/// Adds the look KDE 1 to \a registry under kde1_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBKDE1LOOK_EXPORT std::expected<void, ngui::Error> register_kde1_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look KDE 1, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; KDE 1 itself has no
/// such colors.
/// \param accent The system's accent color, that of titles and of what is
/// chosen. std::nullopt gives KDE's navy.
/// \return The palette.
[[nodiscard]] LIBKDE1LOOK_EXPORT ngui::look::Palette kde1_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace kde1look
