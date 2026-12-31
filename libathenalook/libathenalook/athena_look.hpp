// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief The look Athena for NewGUI: its id, the look, its registration
/// and its palette.

#include <libathenalook/export.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <expected>
#include <memory>
#include <optional>
#include <string_view>

namespace athenalook {

/// The id of the look Athena in a look registry and in the setting that
/// names an application's look.
inline constexpr std::string_view athena_look_id = "athena";

/// Makes the look Athena: the controls, menus and lists of the Athena widgets,
/// X11's own, black on white, and the window frames of the window manager twm.
/// It is drawn from measured sizes and colors (docs/looks/athena-look.md) and
/// contains no part of either.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBATHENALOOK_EXPORT
    std::shared_ptr<const ngui::look::ControlLook>
    create_athena_look();

/// Adds the look Athena to \a registry under athena_look_id.
/// \param registry The registry, usually the application's.
/// \return Nothing, or the registry's error: ErrorCode::already_exists if it
/// has a look with that id.
LIBATHENALOOK_EXPORT std::expected<void, ngui::Error> register_athena_look(
    ngui::look::LookRegistry& registry);

/// The colors of the look Athena, which it also supplies as the
/// application's palette (ControlLook::colors()).
/// \param dark Whether to give the dark variant: white on black, as X's option
/// -rv does.
/// \param accent The system's accent color, for the title bars and for the edge
/// of a list with the focus. std::nullopt gives the green blue of twm's own
/// configuration, \#22AA99.
/// \return The palette.
[[nodiscard]] LIBATHENALOOK_EXPORT ngui::look::Palette athena_palette(
    bool dark, const std::optional<ngui::gfx::Color>& accent = std::nullopt);

/// What another look brings along that shares the controls of Athena, such as
/// the look of a system whose programs are drawn by the Athena widgets but
/// whose windows are framed by another window manager.
struct AthenaVariant {
  /// The look's id in a look registry; must outlive the look.
  std::string_view id;
  /// The look's name for people; must outlive the look.
  std::string_view display_name;
  /// Its palette for a dark or light variant and the system's accent color; not
  /// null. The controls keep black and white only if it begins with
  /// athena_palette() and leaves the roles of the controls as they are.
  ngui::look::Palette (*palette)(bool dark,
                                 const std::optional<ngui::gfx::Color>& accent);
  /// Makes its window frame; not null.
  std::unique_ptr<ngui::look::WindowDecorator> (*create_window_decorator)(
      const ngui::text::TextSystem& text);
};

/// Makes a look with the controls of Athena and the palette and window frame of
/// \a variant.
/// \param variant What differs from the look Athena.
/// \return The look; without state, so that it can be shared between windows.
[[nodiscard]] LIBATHENALOOK_EXPORT std::unique_ptr<ngui::look::ControlLook>
create_athena_variant(const AthenaVariant& variant);

}  // namespace athenalook
