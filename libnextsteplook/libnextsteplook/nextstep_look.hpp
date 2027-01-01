// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look NeXTSTEP for NewGUI: its id, the look, its registration
/// and its palette.

#include <libnextsteplook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace nextsteplook {

/// The id of the look NeXTSTEP in a look registry and in the setting that
/// names an application's look.
inline constexpr std::string_view nextstep_look_id = "nextstep";

/// Makes the look NeXTSTEP: the controls, menus, lists and window frames of
/// NeXTSTEP, as GNUstep and the window manager Window Maker carry them on. It
/// is drawn from measured sizes and colors (docs/looks/nextstep-look.md) and
/// contains no part of any of them.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBNEXTSTEPLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_nextstep_look();

/// Adds the look NeXTSTEP to \a registry under nextstep_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBNEXTSTEPLOOK_EXPORT std::expected<void, ngui::Error> register_nextstep_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look NeXTSTEP, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Without effect: NeXTSTEP has one variant.
/// \param accent The system's accent color, for the title bar of the active
/// window and the filled part of bars. std::nullopt gives NeXTSTEP's black.
/// \return The palette.
[[nodiscard]] LIBNEXTSTEPLOOK_EXPORT ngui::look::Palette nextstep_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace nextsteplook
