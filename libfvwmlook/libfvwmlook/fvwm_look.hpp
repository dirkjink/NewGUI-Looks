// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look fvwm for NewGUI: its id, the look, its registration and its
/// palette.

#include <libfvwmlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace fvwmlook {

/// The id of the look fvwm in a look registry and in the setting that names an
/// application's look.
inline constexpr std::string_view fvwm_look_id = "fvwm";

/// Makes the look fvwm: the window frames of the window manager fvwm 2.2.5 as
/// OpenBSD configures it, around the controls of the look Athena, which
/// OpenBSD's own X11 programs have. The frame is drawn from measured sizes and
/// colors (docs/looks/fvwm-look.md) and contains no part of fvwm.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBFVWMLOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_fvwm_look();

/// Adds the look fvwm to \a registry under fvwm_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBFVWMLOOK_EXPORT std::expected<void, ngui::Error> register_fvwm_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look fvwm, which it also supplies as the application's
/// palette (ControlLook::colors()).
/// \param dark Whether to give the dark variant of the controls: white on
/// black. The frame is the same in both.
/// \param accent The system's accent color, for the frame of the active window
/// and the edge of a list with the focus. std::nullopt gives OpenBSD's blue,
/// \#0000FF.
/// \return The palette.
[[nodiscard]] LIBFVWMLOOK_EXPORT ngui::look::Palette fvwm_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace fvwmlook
