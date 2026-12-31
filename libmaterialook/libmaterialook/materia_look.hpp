// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Materia for NewGUI: its id, the look, its registration
/// and its palette.

#include <libmaterialook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace materialook {

/// The id of the look Materia in a look registry and in the setting that
/// names an application's look.
inline constexpr std::string_view materia_look_id = "materia";

/// Makes the look Materia: the controls, menus, lists and window frames of
/// the theme Materia 20221218, light and dark. It is drawn from measured
/// sizes and colors (docs/looks/materia-look.md) and contains no part of the
/// theme itself.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBMATERIALOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_materia_look();

/// Adds the look Materia to \a registry under materia_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBMATERIALOOK_EXPORT std::expected<void, ngui::Error> register_materia_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Materia, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark true for Materia's dark variant, false for the light one.
/// \param accent The system's accent color. std::nullopt gives Materia's
/// blue, \#5294E2.
/// \return The palette.
[[nodiscard]] LIBMATERIALOOK_EXPORT ngui::look::Palette materia_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace materialook
