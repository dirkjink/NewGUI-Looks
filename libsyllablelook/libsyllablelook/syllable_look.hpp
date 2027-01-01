// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Syllable for NewGUI: its id, the look, its registration
/// and its palette.

#include <libsyllablelook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace syllablelook {

/// The id of the look Syllable in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view syllable_look_id = "syllable";

/// Makes the look Syllable: controls, menus and window frames of Syllable
/// Desktop 0.6.7. It is drawn from sizes and colors measured there
/// (docs/looks/syllable-look.md), and contains no part of that system.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBSYLLABLELOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_syllable_look();

/// Adds the look Syllable to \a registry under syllable_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBSYLLABLELOOK_EXPORT std::expected<void, ngui::Error> register_syllable_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Syllable, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; the original itself has
/// only light colors.
/// \param accent The system's accent color, which progress bars, what is
/// chosen and the window frame follow. std::nullopt gives the original's
/// blues. The line of the focus stays green.
/// \return The palette.
[[nodiscard]] LIBSYLLABLELOOK_EXPORT ngui::look::Palette syllable_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace syllablelook
