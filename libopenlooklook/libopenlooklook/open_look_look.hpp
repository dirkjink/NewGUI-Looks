// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look OPEN LOOK for NewGUI: its id, the look, its
/// registration and its palette.

#include <libopenlooklook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace openlooklook {

/// The id of the look OPEN LOOK in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view open_look_look_id = "open-look";

/// Makes the look OPEN LOOK: the controls, menus, lists and window frames of
/// the OPEN LOOK interface as XView and olwm draw it. It is drawn from sizes
/// and colors measured there (docs/looks/open-look-look.md) and contains no
/// part of them.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBOPENLOOKLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_open_look_look();

/// Adds the look OPEN LOOK to \a registry under open_look_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBOPENLOOKLOOK_EXPORT std::expected<void, ngui::Error> register_open_look_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look OPEN LOOK, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark. OPEN LOOK has no such
/// colors; they are the look's own.
/// \param accent The system's accent color, which fills sliders, gauges and
/// switches. std::nullopt gives the black of OPEN LOOK.
/// \return The palette.
[[nodiscard]] LIBOPENLOOKLOOK_EXPORT ngui::look::Palette open_look_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace openlooklook
