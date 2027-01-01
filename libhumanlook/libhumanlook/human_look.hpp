// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Human for NewGUI: its id, the look, its
/// registration and its palette.

#include <libhumanlook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace humanlook {

/// The id of the look Human in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view human_look_id = "human";

/// Makes the look Human: the controls of Ubuntu's theme for GTK and the window
/// frames of its theme for Metacity. It is drawn from sizes and colors measured
/// in Ubuntu 8.04 (docs/looks/human-look.md), and contains no part of it.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBHUMANLOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_human_look();

/// Adds the look Human to \a registry under human_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBHUMANLOOK_EXPORT std::expected<void, ngui::Error> register_human_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Human, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark; Human itself has no
/// such colors.
/// \param accent The system's accent color, that of title bars, marks and
/// progress bars; what is chosen gets a pale tone of it. std::nullopt gives
/// Human's orange and brown.
/// \return The palette.
[[nodiscard]] LIBHUMANLOOK_EXPORT ngui::look::Palette human_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace humanlook
