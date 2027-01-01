// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look ctwm for NewGUI: its id, the look, its registration and its
/// palette.

#include <libctwmlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace ctwmlook {

/// The id of the look ctwm in a look registry and in the setting that names an
/// application's look.
inline constexpr std::string_view ctwm_look_id = "ctwm";

/// Makes the look ctwm: the window frames of the window manager ctwm 4.1.0 as
/// NetBSD configures it, around the controls of the look Athena, which NetBSD's
/// own X11 programs have. The frame is drawn from measured sizes and colors
/// (docs/looks/ctwm-look.md) and contains no part of ctwm.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBCTWMLOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_ctwm_look();

/// Adds the look ctwm to \a registry under ctwm_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBCTWMLOOK_EXPORT std::expected<void, ngui::Error> register_ctwm_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look ctwm, which it also supplies as the application's
/// palette (ControlLook::colors()).
/// \param dark Whether to give the dark variant of the controls: white on
/// black. The frame is the same in both.
/// \param accent The system's accent color, for the edge of the active window
/// and that of a list with the focus. std::nullopt gives NetBSD's red,
/// \#B22222.
/// \return The palette.
[[nodiscard]] LIBCTWMLOOK_EXPORT ngui::look::Palette ctwm_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace ctwmlook
