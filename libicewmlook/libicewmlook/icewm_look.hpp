// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look IceWM for NewGUI: its id, the look, its
/// registration and its palette.

#include <libicewmlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace icewmlook {

/// The id of the look IceWM in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view icewm_look_id = "icewm";

/// Makes the look IceWM: the controls and the window frame of the window
/// manager IceWM in its theme icedesert, the default one in Debian 3.1. It is
/// drawn from sizes and colors measured there (docs/looks/icewm-look.md), and
/// contains no
/// part of them.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBICEWMLOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_icewm_look();

/// Adds the look IceWM to \a registry under icewm_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBICEWMLOOK_EXPORT std::expected<void, ngui::Error> register_icewm_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look IceWM, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; IceWM itself has no
/// such colors.
/// \param accent The system's accent color, that of titles and of what is
/// chosen. std::nullopt gives IceWM's tan.
/// \return The palette.
[[nodiscard]] LIBICEWMLOOK_EXPORT ngui::look::Palette icewm_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace icewmlook
