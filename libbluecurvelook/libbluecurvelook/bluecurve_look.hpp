// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Bluecurve for NewGUI: its id, the look, its
/// registration and its palette.

#include <libbluecurvelook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace bluecurvelook {

/// The id of the look Bluecurve in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view bluecurve_look_id = "bluecurve";

/// Makes the look Bluecurve: the controls of Red Hat's theme for GTK and the
/// window frames of the theme for its window manager. It is drawn from sizes
/// and colors measured in Fedora Core 3 (docs/looks/bluecurve-look.md), and
/// contains no part of it.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBBLUECURVELOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_bluecurve_look();

/// Adds the look Bluecurve to \a registry under bluecurve_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBBLUECURVELOOK_EXPORT std::expected<void, ngui::Error>
register_bluecurve_look(ngui::look::LookRegistry& registry);

/// The colors of the look Bluecurve, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; Bluecurve itself has no
/// such colors.
/// \param accent The system's accent color, that of title bars, of what is
/// chosen and of progress bars. std::nullopt gives Bluecurve's blue.
/// \return The palette.
[[nodiscard]] LIBBLUECURVELOOK_EXPORT ngui::look::Palette bluecurve_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace bluecurvelook
