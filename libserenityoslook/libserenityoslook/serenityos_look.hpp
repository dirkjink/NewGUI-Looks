// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look SerenityOS for NewGUI: its id, the look, its
/// registration and its palette.

#include <libserenityoslook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace serenityoslook {

/// The id of the look SerenityOS in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view serenityos_look_id = "serenityos";

/// Makes the look SerenityOS: the controls, menus, lists and window frames
/// of the operating system SerenityOS, in the colors of its schemes "Default"
/// and "Dark". It is drawn from sizes and colors measured in it
/// (docs/looks/serenityos-look.md) and contains no part of SerenityOS.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBSERENITYOSLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_serenityos_look();

/// Adds the look SerenityOS to \a registry under serenityos_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBSERENITYOSLOOK_EXPORT std::expected<void, ngui::Error>
register_serenityos_look(ngui::look::LookRegistry& registry);

/// The colors of the look SerenityOS, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark: the colors of the scheme
/// "Dark" instead of "Default".
/// \param accent The system's accent color, for the title bar of the active
/// window and for what is selected. std::nullopt gives those of SerenityOS,
/// a reddish brown, or a grayish blue in dark colors.
/// \return The palette.
[[nodiscard]] LIBSERENITYOSLOOK_EXPORT ngui::look::Palette serenityos_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace serenityoslook
