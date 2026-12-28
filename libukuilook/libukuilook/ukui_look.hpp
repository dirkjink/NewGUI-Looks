// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look UKUI for NewGUI: its id, the look, its registration
/// and its palette.

#include <libukuilook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace ukuilook {

/// The id of the look UKUI in a look registry and in the setting that
/// names an application's look.
inline constexpr std::string_view ukui_look_id = "ukui";

/// Makes the look UKUI: the controls, menus, lists and window frames of
/// the UKUI desktop, light and dark. It is drawn from measured
/// sizes and colors (docs/ukui-look.md) and contains no part of the theme
/// itself.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBUKUILOOK_EXPORT std::shared_ptr<const ngui::look::ControlLook>
create_ukui_look();

/// Adds the look UKUI to \a registry under ukui_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBUKUILOOK_EXPORT std::expected<void, ngui::Error> register_ukui_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look UKUI, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark true for UKUI's dark variant, false for the light one.
/// \param accent The system's accent color. std::nullopt gives UKUI's
/// blue, \#0081FF, in the dark variant \#024CCA.
/// \return The palette.
[[nodiscard]] LIBUKUILOOK_EXPORT ngui::look::Palette ukui_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace ukuilook
