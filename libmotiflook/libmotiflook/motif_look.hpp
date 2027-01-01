// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Motif for NewGUI: its id, the look, its registration
/// and its palette.

#include <libmotiflook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace motiflook {

/// The id of the look Motif in a look registry and in the setting that
/// names an application's look.
inline constexpr std::string_view motif_look_id = "motif";

/// Makes the look Motif: the controls, menus, lists and window frames of
/// Motif 2.3 in the colors of the Common Desktop Environment (CDE). It is drawn
/// from measured sizes and colors (docs/looks/motif-look.md) and contains no
/// part of Motif itself.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBMOTIFLOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_motif_look();

/// Adds the look Motif to \a registry under motif_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBMOTIFLOOK_EXPORT std::expected<void, ngui::Error> register_motif_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Motif, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Without effect: CDE's default palette has one variant.
/// \param accent The system's accent color, for the focus and the frame of the
/// active window. std::nullopt gives CDE's orange, \#EDA870.
/// \return The palette.
[[nodiscard]] LIBMOTIFLOOK_EXPORT ngui::look::Palette motif_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace motiflook
