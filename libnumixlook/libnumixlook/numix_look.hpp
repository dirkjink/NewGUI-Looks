// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Numix for NewGUI: its id, the look, its registration
/// and its palette.

#include <libnumixlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace numixlook {

/// The id of the look Numix in a look registry and in the setting that
/// names an application's look.
inline constexpr std::string_view numix_look_id = "numix";

/// Makes the look Numix: the controls, menus, lists and window frames of
/// the theme Numix 20221218, light and dark. It is drawn from measured
/// sizes and colors (docs/looks/numix-look.md) and contains no part of the
/// theme itself.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBNUMIXLOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_numix_look();

/// Adds the look Numix to \a registry under numix_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBNUMIXLOOK_EXPORT std::expected<void, ngui::Error> register_numix_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Numix, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark true for Numix's dark variant, false for the light one.
/// \param accent The system's accent color. std::nullopt gives Numix's
/// blue, \#5294E2.
/// \return The palette.
[[nodiscard]] LIBNUMIXLOOK_EXPORT ngui::look::Palette numix_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace numixlook
