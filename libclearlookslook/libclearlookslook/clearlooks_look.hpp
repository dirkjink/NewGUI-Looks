// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Clearlooks for NewGUI: its id, the look, its registration
/// and its palette.

#include <libclearlookslook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace clearlookslook {

/// The id of the look Clearlooks in a look registry and in the setting that
/// names an application's look.
inline constexpr std::string_view clearlooks_look_id = "clearlooks";

/// Makes the look Clearlooks: the controls, menus, lists and window frames of
/// Clearlooks, once the default theme of GNOME 2. It is drawn from measured
/// sizes and colors (docs/looks/clearlooks-look.md) and contains no part of the
/// theme itself.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBCLEARLOOKSLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_clearlooks_look();

/// Adds the look Clearlooks to \a registry under clearlooks_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBCLEARLOOKSLOOK_EXPORT std::expected<void, ngui::Error>
register_clearlooks_look(ngui::look::LookRegistry& registry);

/// The colors of the look Clearlooks, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Without effect: the theme has a light variant only.
/// \param accent The system's accent color. std::nullopt gives Clearlooks's
/// blue, \#86ABD9.
/// \return The palette.
[[nodiscard]] LIBCLEARLOOKSLOOK_EXPORT ngui::look::Palette clearlooks_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace clearlookslook
