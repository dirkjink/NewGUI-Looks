// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look OS/2 Warp for NewGUI: its id, the look, its
/// registration and its palette.

#include <libos2warplook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace os2warplook {

/// The id of the look OS/2 Warp in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view os2_warp_look_id = "os2-warp";

/// Makes the look OS/2 Warp: the controls, menus, lists and window frames of
/// OS/2 Warp 4. It is drawn from sizes and colors measured there
/// (docs/looks/os2-warp-look.md) and contains no part of OS/2.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBOS2WARPLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_os2_warp_look();

/// Adds the look OS/2 Warp to \a registry under os2_warp_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBOS2WARPLOOK_EXPORT std::expected<void, ngui::Error> register_os2_warp_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look OS/2 Warp, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark. OS/2 has no such colors;
/// they are the look's own.
/// \param accent The system's accent color, for the title bar of the active
/// window, selected items of menus and progress bars. std::nullopt gives the
/// blue of OS/2, \#2B00AA.
/// \return The palette.
[[nodiscard]] LIBOS2WARPLOOK_EXPORT ngui::look::Palette os2_warp_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace os2warplook
