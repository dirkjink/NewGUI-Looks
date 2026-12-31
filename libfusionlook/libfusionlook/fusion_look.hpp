// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Fusion for NewGUI: its id, the look, its
/// registration and its palette.

#include <libfusionlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace fusionlook {

/// The id of the look Fusion in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view fusion_look_id = "fusion";

/// Makes the look Fusion: the controls, menus, lists and window frames of
/// Qt's own style. It is drawn from sizes measured in Qt
/// (docs/looks/fusion-look.md) and contains no part of it.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBFUSIONLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_fusion_look();

/// Adds the look Fusion to \a registry under fusion_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBFUSIONLOOK_EXPORT std::expected<void, ngui::Error> register_fusion_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Fusion, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark.
/// \param accent The system's accent color, the color of everything chosen and
/// of the title bar. std::nullopt gives the blue of Fusion.
/// \return The palette.
[[nodiscard]] LIBFUSIONLOOK_EXPORT ngui::look::Palette fusion_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace fusionlook
