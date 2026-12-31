// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Xfce for NewGUI: its id, the look, its
/// registration and its palette.

#include <libxfcelook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace xfcelook {

/// The id of the look Xfce in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view xfce_look_id = "xfce";

/// Makes the look Xfce: the controls of the theme for GTK and the window frame
/// of the window manager that Xfce 4.0 came with. It is drawn from sizes and
/// colors measured in Debian 3.1 (docs/looks/xfce-look.md), and contains no
/// part of Xfce.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBXFCELOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_xfce_look();

/// Adds the look Xfce to \a registry under xfce_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBXFCELOOK_EXPORT std::expected<void, ngui::Error> register_xfce_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Xfce, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; Xfce itself has no
/// such colors.
/// \param accent The system's accent color, that of titles, of what is
/// chosen and of what the mouse is over. std::nullopt gives Xfce's blue.
/// \return The palette.
[[nodiscard]] LIBXFCELOOK_EXPORT ngui::look::Palette xfce_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace xfcelook
