// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look GEM for NewGUI: its id, the look, its
/// registration and its palette.

#include <libgemlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace gemlook {

/// The id of the look GEM in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view gem_look_id = "gem";

/// Makes the look GEM: the controls, menus, lists and window frames of
/// GEM on the Atari ST. It is drawn from sizes measured in EmuTOS, the free
/// rebuild of Atari's system (docs/looks/gem-look.md), and contains no part of
/// either.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBGEMLOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_gem_look();

/// Adds the look GEM to \a registry under gem_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBGEMLOOK_EXPORT std::expected<void, ngui::Error> register_gem_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look GEM, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark. GEM has no such
/// colors; they are the look's own.
/// \param accent The system's accent color, the color of selected rows,
/// progress bars and switches. std::nullopt gives the black of GEM.
/// \return The palette.
[[nodiscard]] LIBGEMLOOK_EXPORT ngui::look::Palette gem_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace gemlook
