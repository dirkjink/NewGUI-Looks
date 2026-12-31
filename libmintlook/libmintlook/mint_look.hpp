// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The Mint look for NewGUI: its id, the look, its registration and
/// its palette.

#include <libmintlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace mintlook {

/// The id of the Mint look in a look registry and in the setting that names
/// an application's look.
inline constexpr std::string_view mint_look_id = "mint";

/// Makes the Mint look: the controls, menus, lists and window frames of the
/// Cinnamon desktop of Linux Mint (theme Mint-Y 2.2), light and dark. It is
/// drawn from measured sizes and colors (docs/looks/mint-look.md) and contains
/// no part of the theme itself.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBMINTLOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_mint_look();

/// Adds the Mint look to \a registry under mint_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBMINTLOOK_EXPORT std::expected<void, ngui::Error> register_mint_look(
    ngui::look::LookRegistry& registry);

/// The colors of the Mint look, which it also supplies as the application's
/// palette (ControlLook::colors()).
/// \param dark true for Mint's dark variant, false for the light one.
/// \param accent The system's accent color. std::nullopt gives Mint's aqua,
/// \#1F9EDE.
/// \return The palette.
[[nodiscard]] LIBMINTLOOK_EXPORT ngui::look::Palette mint_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace mintlook
