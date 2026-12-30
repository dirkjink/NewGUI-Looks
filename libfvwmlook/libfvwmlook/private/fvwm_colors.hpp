// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/colors.hpp>
#include <libngui/gfx/color.hpp>

namespace fvwmlook::details {

using lookcommon::hex;

/// The color of the active window's frame unless the system has an accent
/// color.
inline constexpr ngui::gfx::Color own_accent = hex(0x0000FF);

/// The colors of a part of the frame.
struct Shades {
  ngui::gfx::Color surface{};
  ngui::gfx::Color light{};  ///< The lines above and at the left.
  ngui::gfx::Color dark{};   ///< Those below and at the right, and the gaps.
};

/// \param surface The color of a frame.
/// \return It with the light and dark lines fvwm draws beside it: lightness and
/// saturation times 1.4 and halved.
[[nodiscard]] Shades shades_of(const ngui::gfx::Color& surface);

/// \param surface The color of a frame.
/// \return The color of the title on it: OpenBSD's gray, or black where that
/// could not be read.
[[nodiscard]] ngui::gfx::Color title_on(const ngui::gfx::Color& surface);

}  // namespace fvwmlook::details
