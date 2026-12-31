// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The COSMIC look for NewGUI: its id, the look, its registration
/// and its palette.

#include <libcosmiclook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace cosmiclook {

/// The id of the COSMIC look in a look registry and in the setting that
/// names an application's look.
inline constexpr std::string_view cosmic_look_id = "cosmic";

/// Makes the COSMIC look: the controls, menus, lists and window frames of
/// COSMIC, light and dark. It is drawn from sizes and colors measured with
/// COSMIC 1.11 (docs/looks/cosmic-look.md) and contains no part of its toolkit.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBCOSMICLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_cosmic_look();

/// Adds the COSMIC look to \a registry under cosmic_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBCOSMICLOOK_EXPORT std::expected<void, ngui::Error> register_cosmic_look(
    ngui::look::LookRegistry& registry);

/// The colors of the COSMIC look, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark true for COSMIC's dark variant, false for the light one.
/// \param accent The system's accent color. std::nullopt gives COSMIC's own,
/// \#00525A, in the dark variant \#63D0DF.
/// \return The palette.
[[nodiscard]] LIBCOSMICLOOK_EXPORT ngui::look::Palette cosmic_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace cosmiclook
