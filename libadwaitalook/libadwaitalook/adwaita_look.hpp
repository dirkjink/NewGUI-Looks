// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The Adwaita look for NewGUI: its id, the look, its registration and
/// its palette.

#include <libadwaitalook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace adwaitalook {

/// The id of the Adwaita look in a look registry and in the setting that names
/// an application's look.
inline constexpr std::string_view adwaita_look_id = "adwaita";

/// Makes the Adwaita look: the controls, menus, lists and window frames of the
/// GNOME desktop (GTK 4 with libadwaita 1.8), light and dark. It is drawn from
/// measured sizes and colors (docs/looks/adwaita-look.md) and contains no part
/// of the theme itself.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBADWAITALOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_adwaita_look();

/// Adds the Adwaita look to \a registry under adwaita_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBADWAITALOOK_EXPORT std::expected<void, ngui::Error> register_adwaita_look(
    ngui::look::LookRegistry& registry);

/// The colors of the Adwaita look, which it also supplies as the application's
/// palette (ControlLook::colors()).
/// \param dark true for Adwaita's dark variant, false for the light one.
/// \param accent The system's accent color. std::nullopt gives Adwaita's blue,
/// \#3584E4. From any color the look derives the tone of links and of the focus
/// ring as libadwaita does.
/// \return The palette.
[[nodiscard]] LIBADWAITALOOK_EXPORT ngui::look::Palette adwaita_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace adwaitalook
