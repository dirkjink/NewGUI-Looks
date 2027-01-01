// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Window Maker for NewGUI: its id, the look, its
/// registration and its palette.

#include <libwindowmakerlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace windowmakerlook {

/// The id of the look Window Maker in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view windowmaker_look_id = "windowmaker";

/// Makes the look Window Maker: the controls of the library WINGs and the
/// menus and the window frame of the window manager Window Maker, in the colors
/// of Debian 3.1. It is drawn from sizes and colors measured there
/// (docs/looks/windowmaker-look.md), and contains no part of them.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBWINDOWMAKERLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_windowmaker_look();

/// Adds the look Window Maker to \a registry under windowmaker_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBWINDOWMAKERLOOK_EXPORT std::expected<void, ngui::Error>
register_windowmaker_look(ngui::look::LookRegistry& registry);

/// The colors of the look Window Maker, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; Window Maker itself has
/// no such colors.
/// \param accent The system's accent color, that of title bars, progress bars
/// and switches. std::nullopt gives Window Maker's dark red, and the dark gray
/// of WINGs.
/// \return The palette.
[[nodiscard]] LIBWINDOWMAKERLOOK_EXPORT ngui::look::Palette windowmaker_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace windowmakerlook
