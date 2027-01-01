// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look RISC OS for NewGUI: its id, the look, its
/// registration and its palette.

#include <libriscoslook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace riscoslook {

/// The id of the look RISC OS in a look registry and in the setting
/// that names an application's look.
inline constexpr std::string_view risc_os_look_id = "risc-os";

/// Makes the look RISC OS: the controls, menus, lists and window frames of
/// RISC OS 5. It is drawn from sizes and colors measured there
/// (docs/looks/risc-os-look.md) and contains no part of it.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBRISCOSLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_risc_os_look();

/// Adds the look RISC OS to \a registry under risc_os_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBRISCOSLOOK_EXPORT std::expected<void, ngui::Error> register_risc_os_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look RISC OS, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether the application is shown dark. RISC OS has no such
/// colors; they are the look's own.
/// \param accent The system's accent color, which fills sliders, gauges and
/// switches. std::nullopt gives the black of RISC OS.
/// \return The palette.
[[nodiscard]] LIBRISCOSLOOK_EXPORT ngui::look::Palette risc_os_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace riscoslook
