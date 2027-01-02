// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Jugendstil for NewGUI: its id, the look, its registration
/// and its palette.

#include <libjugendstillook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace jugendstillook {

/// The id of the look Jugendstil in a look registry and in the setting that
/// names an application's look.
inline constexpr std::string_view jugendstil_look_id = "jugendstil";

/// Creates the Jugendstil controls and window decorator.
/// \return A stateless look that can be shared between windows.
[[nodiscard]] LIBJUGENDSTILLOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_jugendstil_look();

/// Adds the look Jugendstil to \a registry under jugendstil_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBJUGENDSTILLOOK_EXPORT std::expected<void, ngui::Error>
register_jugendstil_look(ngui::look::LookRegistry& registry);

/// Selects Federo for the plain role and Federant for the bold role while
/// Jugendstil is active. This covers menus, lists and editable text drawn by
/// NewGUI itself. The plugin also draws its own labels in Federo and window
/// titles in Federant when used without this helper.
/// Install the result with ngui::text::TextSystem::set_default() at startup.
/// \param system The application's text system. Ownership passes to the result.
/// \return The adapted system, or nullptr if given nullptr.
[[nodiscard]] LIBJUGENDSTILLOOK_EXPORT std::unique_ptr<ngui::text::TextSystem>
with_jugendstil_fonts(std::unique_ptr<ngui::text::TextSystem> system);

/// The colors of the look Jugendstil, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Choose the dark green scheme instead of ivory.
/// \param accent Optional system accent for selections and indicators.
/// \return The palette.
[[nodiscard]] LIBJUGENDSTILLOOK_EXPORT ngui::look::Palette jugendstil_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

}  // namespace jugendstillook
