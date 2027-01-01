// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Menta for NewGUI: its id, the look, its registration
/// and its palette.

#include <libmentalook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace mentalook {

/// The id of the look Menta in a look registry and in the setting that
/// names an application's look.
inline constexpr std::string_view menta_look_id = "menta";

/// Makes the look Menta: the controls, menus, lists and window frames of
/// the theme Menta 3.22 for MATE. It is drawn from measured
/// sizes and colors (docs/looks/menta-look.md) and contains no part of the
/// theme itself.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBMENTALOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_menta_look();

/// Adds the look Menta to \a registry under menta_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBMENTALOOK_EXPORT std::expected<void, ngui::Error> register_menta_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Menta, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Without effect: the theme has a light variant only.
/// \param accent The system's accent color. std::nullopt gives Menta's green,
/// \#ACCD8A.
/// \return The palette.
[[nodiscard]] LIBMENTALOOK_EXPORT ngui::look::Palette menta_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace mentalook
