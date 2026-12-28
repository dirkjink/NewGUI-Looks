// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <array>
#include <cstdint>

namespace keramiklook::details {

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

/// How a surface shines at one place. Everything in Keramik is a gray picture
/// colored by a rule: a part of the color and a part of white.
struct Tone {
  float color = 1;  ///< How much of the color.
  float white = 0;  ///< How much white is added.
};

/// What a surface is made of.
struct Glaze {
  ngui::gfx::Color color{};            ///< An opaque color.
  ngui::gfx::Color light{1, 1, 1, 1};  ///< Its "white".
};

/// \param glaze What a surface is made of.
/// \param tone How it shines.
/// \return The color of the surface there.
[[nodiscard]] ngui::gfx::Color toned(const Glaze& glaze, const Tone& tone);

/// \param color An opaque color.
/// \param tone How a surface of this color shines.
/// \return The color of the surface there.
[[nodiscard]] ngui::gfx::Color toned(const ngui::gfx::Color& color,
                                     const Tone& tone);

/// The colors everything is made from.
struct Theme {
  ngui::gfx::Color panel{};   ///< Windows.
  ngui::gfx::Color text{};    ///< Text and signs.
  ngui::gfx::Color base{};    ///< Lists and text fields.
  ngui::gfx::Color button{};  ///< What buttons are colored with.
  ngui::gfx::Color accent{};  ///< What is chosen, thumbs and progress.
};

/// A tone of a gradient.
struct Stop {
  float at = 0;  ///< Its place, from 0 to 1.
  Tone tone{};
};

/// The tones of a surface from its lit edge to the other one: two lines, a
/// gradient, two lines.
struct Shine {
  std::array<Tone, 2> first{};
  std::array<Stop, 4> middle{};
  std::array<Tone, 2> last{};
};

/// Buttons and drop-downs at rest, under the mouse, and pressed or on.
inline constexpr Shine button_shine{
    .first = {{{.color = 0.73F, .white = 0.31F},
               {.color = 0.86F, .white = 0.1F}}},
    .middle = {{{.at = 0, .tone = {.color = 0.755F, .white = 0.27F}},
                {.at = 0.13F, .tone = {.color = 0.71F, .white = 0.345F}},
                {.at = 0.66F, .tone = {.color = 0.925F, .white = 0.01F}},
                {.at = 1, .tone = {.color = 0.92F, .white = 0.01F}}}},
    .last = {
        {{.color = 0.89F, .white = 0.05F}, {.color = 0.91F, .white = 0.01F}}}};
inline constexpr Shine hovered_shine{
    .first = {{{.color = 0.75F, .white = 0.3F},
               {.color = 0.93F, .white = 0.01F}}},
    .middle = {{{.at = 0, .tone = {.color = 0.86F, .white = 0.12F}},
                {.at = 0.17F, .tone = {.color = 0.69F, .white = 0.39F}},
                {.at = 0.43F, .tone = {.color = 0.75F, .white = 0.28F}},
                {.at = 0.75F, .tone = {.color = 0.925F, .white = 0.01F}}}},
    .last = {
        {{.color = 0.9F, .white = 0.03F}, {.color = 0.91F, .white = 0.01F}}}};
inline constexpr Shine pressed_shine{
    .first = {{{.color = 0.71F, .white = 0.34F},
               {.color = 0.77F, .white = 0.24F}}},
    .middle = {{{.at = 0, .tone = {.color = 0.74F, .white = 0.31F}},
                {.at = 0.13F, .tone = {.color = 0.69F, .white = 0.37F}},
                {.at = 0.35F, .tone = {.color = 0.74F, .white = 0.29F}},
                {.at = 0.74F, .tone = {.color = 0.82F, .white = 0.17F}}}},
    .last = {
        {{.color = 0.81F, .white = 0.19F}, {.color = 0.81F, .white = 0.19F}}}};
/// The buttons of a spinner, which are flat below a few rows.
inline constexpr Shine spinner_shine{
    .first = {{{.color = 0.81F, .white = 0.155F},
               {.color = 0.73F, .white = 0.305F}}},
    .middle = {{{.at = 0, .tone = {.color = 0.73F, .white = 0.325F}},
                {.at = 0.11F, .tone = {.color = 0.755F, .white = 0.3F}},
                {.at = 0.18F, .tone = {.color = 1, .white = 0}},
                {.at = 1, .tone = {.color = 1, .white = 0}}}},
    .last = {{{.color = 0.865F, .white = 0.04F},
              {.color = 0.865F, .white = 0.03F}}}};
/// The title of a column, and a pressed one.
inline constexpr Shine title_shine{
    .first = {{{.color = 0.71F, .white = 0.28F},
               {.color = 0.69F, .white = 0.36F}}},
    .middle = {{{.at = 0, .tone = {.color = 0.67F, .white = 0.4F}},
                {.at = 0.22F, .tone = {.color = 0.69F, .white = 0.36F}},
                {.at = 0.66F, .tone = {.color = 0.765F, .white = 0.19F}},
                {.at = 0.9F, .tone = {.color = 0.73F, .white = 0.26F}}}},
    .last = {
        {{.color = 0.73F, .white = 0.26F}, {.color = 0.73F, .white = 0.23F}}}};
inline constexpr Shine pressed_title_shine{
    .first = {{{.color = 0.75F, .white = 0.15F},
               {.color = 0.7F, .white = 0.31F}}},
    .middle = {{{.at = 0, .tone = {.color = 0.68F, .white = 0.36F}},
                {.at = 0.28F, .tone = {.color = 0.72F, .white = 0.26F}},
                {.at = 0.66F, .tone = {.color = 0.81F, .white = 0.01F}},
                {.at = 0.97F, .tone = {.color = 0.79F, .white = 0.11F}}}},
    .last = {
        {{.color = 0.77F, .white = 0.11F}, {.color = 0.75F, .white = 0.07F}}}};
/// A tab that is not chosen, and on the window's color the chosen one.
inline constexpr Shine tab_shine{
    .first = {{{.color = 0.63F, .white = 0.28F},
               {.color = 0.61F, .white = 0.33F}}},
    .middle = {{{.at = 0, .tone = {.color = 0.61F, .white = 0.36F}},
                {.at = 0.42F, .tone = {.color = 0.63F, .white = 0.28F}},
                {.at = 0.69F, .tone = {.color = 0.68F, .white = 0.19F}},
                {.at = 1, .tone = {.color = 0.65F, .white = 0.24F}}}},
    .last = {
        {{.color = 0.65F, .white = 0.25F}, {.color = 0.63F, .white = 0.27F}}}};
inline constexpr Shine chosen_tab_shine{
    .first = {{{.color = 0.92F, .white = 0.09F},
               {.color = 0.79F, .white = 0.32F}}},
    .middle = {{{.at = 0, .tone = {.color = 0.78F, .white = 0.35F}},
                {.at = 0.28F, .tone = {.color = 0.84F, .white = 0.25F}},
                {.at = 0.7F, .tone = {.color = 0.98F, .white = 0.005F}},
                {.at = 1, .tone = {.color = 0.96F, .white = 0.03F}}}},
    .last = {
        {{.color = 0.95F, .white = 0.03F}, {.color = 0.945F, .white = 0.01F}}}};
/// The groove of a slider, and its thumb on the accent.
inline constexpr Shine groove_shine{
    .first = {{{.color = 0.76F, .white = 0.24F},
               {.color = 0.85F, .white = 0.09F}}},
    .middle = {{{.at = 0, .tone = {.color = 0.77F, .white = 0.24F}},
                {.at = 0.25F, .tone = {.color = 0.73F, .white = 0.3F}},
                {.at = 0.7F, .tone = {.color = 0.85F, .white = 0.1F}},
                {.at = 1, .tone = {.color = 0.88F, .white = 0.05F}}}},
    .last = {
        {{.color = 0.87F, .white = 0.05F}, {.color = 0.88F, .white = 0.01F}}}};
inline constexpr Shine thumb_shine{
    .first = {{{.color = 0.83F, .white = 0.01F},
               {.color = 0.68F, .white = 0.4F}}},
    .middle = {{{.at = 0, .tone = {.color = 0.71F, .white = 0.35F}},
                {.at = 0.27F, .tone = {.color = 0.79F, .white = 0.21F}},
                {.at = 0.52F, .tone = {.color = 0.89F, .white = 0.02F}},
                {.at = 1, .tone = {.color = 0.83F, .white = 0}}}},
    .last = {{{.color = 0.82F, .white = 0}, {.color = 0.8F, .white = 0.01F}}}};
/// The buttons of a scroll bar, and its thumb on the accent.
inline constexpr Shine bar_button_shine{
    .first = {{{.color = 0.77F, .white = 0.22F},
               {.color = 0.79F, .white = 0.19F}}},
    .middle = {{{.at = 0, .tone = {.color = 0.77F, .white = 0.24F}},
                {.at = 0.25F, .tone = {.color = 0.69F, .white = 0.37F}},
                {.at = 0.65F, .tone = {.color = 0.735F, .white = 0.3F}},
                {.at = 1, .tone = {.color = 0.84F, .white = 0.09F}}}},
    .last = {
        {{.color = 0.85F, .white = 0.09F}, {.color = 0.79F, .white = 0.19F}}}};
inline constexpr Shine bar_thumb_shine{
    .first = {{{.color = 0.68F, .white = 0.4F},
               {.color = 0.83F, .white = 0.04F}}},
    .middle = {{{.at = 0, .tone = {.color = 0.78F, .white = 0.14F}},
                {.at = 0.25F, .tone = {.color = 0.72F, .white = 0.31F}},
                {.at = 0.7F, .tone = {.color = 0.77F, .white = 0.21F}},
                {.at = 0.95F, .tone = {.color = 0.82F, .white = 0.08F}}}},
    .last = {{{.color = 0.82F, .white = 0}, {.color = 0.82F, .white = 0}}}};
/// What is done of a progress bar.
inline constexpr Shine done_shine{
    .first = {{{.color = 0.7F, .white = 0.28F},
               {.color = 0.68F, .white = 0.4F}}},
    .middle = {{{.at = 0, .tone = {.color = 0.68F, .white = 0.42F}},
                {.at = 0.18F, .tone = {.color = 0.695F, .white = 0.375F}},
                {.at = 0.66F, .tone = {.color = 0.82F, .white = 0.11F}},
                {.at = 0.97F, .tone = {.color = 0.75F, .white = 0.24F}}}},
    .last = {
        {{.color = 0.78F, .white = 0.15F}, {.color = 0.77F, .white = 0.02F}}}};
/// The chosen item of a menu.
inline constexpr Shine item_shine{
    .first = {{{.color = 0.74F, .white = 0.02F},
               {.color = 0.69F, .white = 0.37F}}},
    .middle = {{{.at = 0, .tone = {.color = 0.69F, .white = 0.37F}},
                {.at = 0.3F, .tone = {.color = 0.67F, .white = 0.33F}},
                {.at = 0.66F, .tone = {.color = 0.71F, .white = 0.19F}},
                {.at = 1, .tone = {.color = 0.7F, .white = 0.25F}}}},
    .last = {
        {{.color = 0.71F, .white = 0.22F}, {.color = 0.74F, .white = 0.02F}}}};

/// The line around frames, on the window's color.
inline constexpr float dark_line = 0.355F;

/// \param theme The colors.
/// \return The light line beside a dark one: the window's color, brighter, but
/// white only on what is nearly white.
[[nodiscard]] ngui::gfx::Color light_line(const Theme& theme);

/// \param theme The colors.
/// \return The line below and at the right of what lies deeper.
[[nodiscard]] ngui::gfx::Color lower_line(const Theme& theme);

/// \param theme The colors.
/// \return The line above and at the left of what lies deeper, and around
/// groups and pages.
[[nodiscard]] ngui::gfx::Color edge_color(const Theme& theme);

/// \param theme The colors.
/// \return The color of disabled text.
[[nodiscard]] ngui::gfx::Color disabled_color(const Theme& theme);

/// \param color A button's color.
/// \return What a disabled one is made of: less color in it, and gray in the
/// place of the white.
[[nodiscard]] Glaze dull(const ngui::gfx::Color& color);

/// \param color The color of a surface.
/// \return Black or white, whichever can be read on it.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& color);

}  // namespace keramiklook::details
