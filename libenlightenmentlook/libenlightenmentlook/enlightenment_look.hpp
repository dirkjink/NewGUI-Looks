// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Enlightenment for NewGUI: its id, the look, its registration
/// and its palette.

#include <libenlightenmentlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace enlightenmentlook {

/// The id of the look Enlightenment in a look registry and in the setting that
/// names an application's look.
inline constexpr std::string_view enlightenment_look_id = "enlightenment";

/// Makes the look Enlightenment: the controls, menus, lists and window frames
/// of the Enlightenment desktop, light and dark. It is drawn from measured
/// sizes and colors (docs/looks/enlightenment-look.md) and contains no part of
/// the theme itself.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBENLIGHTENMENTLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_enlightenment_look();

/// Adds the look Enlightenment to \a registry under enlightenment_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBENLIGHTENMENTLOOK_EXPORT std::expected<void, ngui::Error>
register_enlightenment_look(ngui::look::LookRegistry& registry);

/// The colors of the look Enlightenment, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark true for Enlightenment's dark variant, false for the light one.
/// \param accent The system's accent color. std::nullopt gives Enlightenment's
/// gray, \#778899, in the dark variant its blue, \#3399FF.
/// \return The palette.
[[nodiscard]] LIBENLIGHTENMENTLOOK_EXPORT ngui::look::Palette
enlightenment_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace enlightenmentlook
