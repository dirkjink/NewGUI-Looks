// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>

namespace openboxlook::details {

using lookcommon::hex;
using lookcommon::mix;

/// \param color The color.
/// \param factor What its channels are multiplied by; they end at 1.
/// \return The shade, as opaque as \a color.
[[nodiscard]] ngui::gfx::Color shade(const ngui::gfx::Color& color,
                                     float factor);

/// \param color An opaque color.
/// \return Whether text on it has to be black.
[[nodiscard]] bool is_light(const ngui::gfx::Color& color);

/// The colors of windows and controls (docs/openbox-look.md, "Colors").
struct Theme {
  bool dark = false;          ///< Whether windows are dark.
  ngui::gfx::Color paper{};   ///< Windows.
  ngui::gfx::Color panel{};   ///< Buttons, handles and menus.
  ngui::gfx::Color high{};    ///< Their light edge, above and at the left.
  ngui::gfx::Color low{};     ///< Their dark edge, on the other sides.
  ngui::gfx::Color top{};     ///< The upper end of a title bar without focus.
  ngui::gfx::Color bottom{};  ///< Its lower end.
  ngui::gfx::Color slot{};    ///< The lower end of the handle below a window.
  ngui::gfx::Color line{};    ///< The line around everything.
  ngui::gfx::Color ink{};     ///< Text, arrows and marks.
  ngui::gfx::Color field{};   ///< Text fields and lists.
  ngui::gfx::Color gray{};    ///< Disabled text.
  ngui::gfx::Color rule{};    ///< Around groups, and between controls.
};

/// \param paper The color of windows.
/// \return The colors that go with it: dark ones if it is dark.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper);

/// \param top The upper end of an active surface.
/// \return Its lower end.
[[nodiscard]] ngui::gfx::Color lower_end(const ngui::gfx::Color& top);

}  // namespace openboxlook::details
