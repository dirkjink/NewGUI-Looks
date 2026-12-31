// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Windows Classic for NewGUI: its id, the look, its
/// registration and its palette.

#include <libwindowsclassiclook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace windowsclassiclook {

/// The id of the look Windows Classic in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view windows_classic_look_id = "windows-classic";

/// Makes the look Windows Classic: the controls, menus, lists and window frames
/// Windows had from Windows 95 to Windows 2000, in the colors of the latter. It
/// is drawn from sizes and colors measured in Wine
/// (docs/looks/windows-classic-look.md) and contains no part of Windows or
/// Wine.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBWINDOWSCLASSICLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_windows_classic_look();

/// Adds the look Windows Classic to \a registry under windows_classic_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBWINDOWSCLASSICLOOK_EXPORT std::expected<void, ngui::Error>
register_windows_classic_look(ngui::look::LookRegistry& registry);

/// The colors of the look Windows Classic, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark. Windows had no such
/// colors; they are the look's own.
/// \param accent The system's accent color, for the title bar of the active
/// window and for what is selected. std::nullopt gives the navy of Windows,
/// \#0A246A.
/// \return The palette.
[[nodiscard]] LIBWINDOWSCLASSICLOOK_EXPORT ngui::look::Palette
windows_classic_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace windowsclassiclook
