// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Metal for NewGUI: its id, the look, its
/// registration and its palette.

#include <libmetallook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace metallook {

/// The id of the look Metal in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view metal_look_id = "metal";

/// Makes the look Metal: the controls, menus, lists and window frames of
/// Java's own look with its theme Ocean. It is drawn from sizes measured in
/// OpenJDK (docs/looks/metal-look.md) and contains no part of it.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBMETALLOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_metal_look();

/// Adds the look Metal to \a registry under metal_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBMETALLOOK_EXPORT std::expected<void, ngui::Error> register_metal_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Metal, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark. Metal has no such
/// colors; they are the look's own.
/// \param accent The system's accent color, the color of selected rows,
/// progress bars and switches. std::nullopt gives the blue of Ocean.
/// \return The palette.
[[nodiscard]] LIBMETALLOOK_EXPORT ngui::look::Palette metal_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace metallook
