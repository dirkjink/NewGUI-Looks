// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Workbench for NewGUI: its id, the look, its
/// registration and its palette.

#include <libworkbenchlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace workbenchlook {

/// The id of the look Workbench in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view workbench_look_id = "workbench";

/// Makes the look Workbench: the controls, menus, lists and window frames of
/// the Amiga's desktop since AmigaOS 2. It is drawn from sizes and colors
/// measured in its free rebuild AROS (docs/looks/workbench-look.md) and
/// contains no part of either.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBWORKBENCHLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_workbench_look();

/// Adds the look Workbench to \a registry under workbench_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBWORKBENCHLOOK_EXPORT std::expected<void, ngui::Error>
register_workbench_look(ngui::look::LookRegistry& registry);

/// The colors of the look Workbench, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark. Workbench has no such
/// colors; they are the look's own.
/// \param accent The system's accent color, the color of title bars with
/// the focus, selected rows, progress bars and switches. std::nullopt gives the
/// blue of Workbench.
/// \return The palette.
[[nodiscard]] LIBWORKBENCHLOOK_EXPORT ngui::look::Palette workbench_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace workbenchlook
