// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace plastiklook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// \param color A color, possibly translucent.
/// \param under The opaque color below it.
/// \return What one sees: an opaque color.
[[nodiscard]] ngui::gfx::Color over(const ngui::gfx::Color& color,
                                    const ngui::gfx::Color& under);

/// \param color An opaque color.
/// \param factor How much brighter, or below 1 darker, each channel gets.
/// \return The color, whose channels end at 1.
[[nodiscard]] ngui::gfx::Color times(const ngui::gfx::Color& color,
                                     float factor);

/// \param color An opaque color.
/// \return The light line beside a dark one on it: brighter, but white only on
/// white.
[[nodiscard]] ngui::gfx::Color lit(const ngui::gfx::Color& color);

/// \param color An opaque color that is not gray.
/// \return The light line beside the focus's: 1.3 times as bright; a color too
/// bright for that gets paler instead.
[[nodiscard]] ngui::gfx::Color brighter(const ngui::gfx::Color& color);

/// The few colors everything is drawn in; the others follow from them.
struct Theme {
  ngui::gfx::Color panel{};   ///< Windows.
  ngui::gfx::Color text{};    ///< Text and signs.
  ngui::gfx::Color base{};    ///< Lists, text fields and check boxes.
  ngui::gfx::Color button{};  ///< The mean of a button's surface.
  ngui::gfx::Color line{};    ///< The lines around controls.
  ngui::gfx::Color accent{};  ///< What is chosen, and edges under the mouse.
  ngui::gfx::Color focus{};   ///< The line around a field with the focus.
};

/// The surface of a control inside its line: a gradient with a light line where
/// it begins and a darker one where it ends.
struct Bevel {
  ngui::gfx::Color light{};  ///< The line at its start.
  ngui::gfx::Color start{};  ///< Where the gradient begins.
  ngui::gfx::Color end{};    ///< Where it ends.
  ngui::gfx::Color shade{};  ///< The line at its end.
  float near = 1;  ///< How much brighter the line at the side before is.
  float far = 1;   ///< How much darker the one at the other side is.
};

/// \param theme The colors drawn with.
/// \return The surface of a button, a tab or a column's title.
[[nodiscard]] Bevel button_bevel(const Theme& theme);

/// \param theme The colors drawn with.
/// \return The surface of drop-downs, scroll bars and thumbs, which goes
/// further.
[[nodiscard]] Bevel strong_bevel(const Theme& theme);

/// \param theme The colors drawn with.
/// \return The surface of what is pressed or on, which gets lighter downwards.
[[nodiscard]] Bevel pressed_bevel(const Theme& theme);

/// \param theme The colors drawn with.
/// \return The surface of what is disabled, almost the window's.
[[nodiscard]] Bevel disabled_bevel(const Theme& theme);

/// \param color What is chosen.
/// \return The surface of a selected menu item.
[[nodiscard]] Bevel chosen_bevel(const ngui::gfx::Color& color);

/// \param color What is done.
/// \return The surface of a progress bar.
[[nodiscard]] Bevel done_bevel(const ngui::gfx::Color& color);

/// \param theme The colors drawn with.
/// \return The surface of a check box or radio button.
[[nodiscard]] Bevel mark_bevel(const Theme& theme);

/// \param bevel A surface.
/// \param theme The colors drawn with.
/// \return The surface under the mouse: its lines take the accent.
[[nodiscard]] Bevel tinted(const Bevel& bevel, const Theme& theme);

/// \param theme The colors drawn with.
/// \return The line around pages, groups and lists.
[[nodiscard]] ngui::gfx::Color edge_color(const Theme& theme);

/// \param theme The colors drawn with.
/// \return The line around disabled controls, and the grooves of sliders.
[[nodiscard]] ngui::gfx::Color disabled_line(const Theme& theme);

/// \param theme The colors drawn with.
/// \return The color of disabled text.
[[nodiscard]] ngui::gfx::Color disabled_color(const Theme& theme);

/// \param theme The colors drawn with.
/// \param color What is filled.
/// \return The line around it.
[[nodiscard]] ngui::gfx::Color done_line(const Theme& theme,
                                         const ngui::gfx::Color& color);

/// \param color An opaque color.
/// \return The color of text on it: white on the accent of Plastik and what is
/// as dark, or black.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& color);

}  // namespace plastiklook::details
