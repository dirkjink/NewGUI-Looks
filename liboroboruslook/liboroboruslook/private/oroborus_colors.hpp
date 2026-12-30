// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace oroboruslook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// \param color The color.
/// \param factor What its channels are multiplied by; they end at 1.
/// \return The shade, as opaque as \a color.
[[nodiscard]] ngui::gfx::Color shade(const ngui::gfx::Color& color,
                                     float factor);

/// \param from A color.
/// \param to Another one.
/// \param part How much of \a to there is, 0 to 1.
/// \return The mixture, as opaque as \a from.
[[nodiscard]] ngui::gfx::Color mix(const ngui::gfx::Color& from,
                                   const ngui::gfx::Color& to, float part);

/// \param color An opaque color.
/// \return Whether text on it has to be black.
[[nodiscard]] bool is_light(const ngui::gfx::Color& color);

/// The colors of windows and controls (docs/oroborus-look.md, "Colors").
struct Theme {
  bool dark = false;         ///< Whether windows are dark.
  ngui::gfx::Color paper{};  ///< Windows.
  ngui::gfx::Color ink{};    ///< Text and signs on them, and on silver.
  ngui::gfx::Color field{};  ///< Text fields and lists.
  ngui::gfx::Color gray{};   ///< Disabled text.
  ngui::gfx::Color rule{};   ///< Around groups, and between controls.
  ngui::gfx::Color line{};   ///< Around controls, and around the content.
  ngui::gfx::Color slot{};   ///< The lanes of scroll bars.
};

/// A surface, lit as if it were round: it gets from one color to a light one,
/// and from another place on to a dark one, downwards or to the right.
struct Face {
  ngui::gfx::Color from{};
  /// The light color, which it has from one place to another.
  ngui::gfx::Color high{};
  ngui::gfx::Color low{};
  ngui::gfx::Color to{};
  /// Where it has \ref high and \ref low, 0 to 1.
  float high_place = 0.25F;
  float low_place = 0.5F;
  /// Whether it changes from the left to the right instead of downwards.
  bool level = false;
};

/// pillage's blue, that of the title: a color near the middle of its surface.
inline constexpr ngui::gfx::Color blue = hex(0x56628D);
/// The title of windows without the focus.
inline constexpr ngui::gfx::Color pale = hex(0xC0C0C0);

/// \param paper The color of windows.
/// \return The colors that go with it: dark ones if it is dark.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper);

/// \param theme The colors of windows.
/// \return The silver of title bars, buttons and handles.
[[nodiscard]] Face silver_face(const Theme& theme);

/// \param theme The colors of windows.
/// \return The silver of the round buttons of a window.
[[nodiscard]] Face disk_face(const Theme& theme);

/// \param color A color.
/// \return A surface that has it everywhere.
[[nodiscard]] Face plain_face(const ngui::gfx::Color& color);

/// \param theme The colors of windows.
/// \return The edge of a window, from the outer line to the inner one.
[[nodiscard]] Face edge_face(const Theme& theme);

/// \param theme The colors of windows.
/// \return The gray behind the title of a window without the focus; also that
/// of grooves.
[[nodiscard]] Face gray_face(const Theme& theme);

/// \param color A color, such as pillage's blue.
/// \return The surface behind the title of the active window in it.
[[nodiscard]] Face accent_face(const ngui::gfx::Color& color);

/// \param color A color, such as pillage's blue.
/// \return The surface of a pressed button in it, lit from below.
[[nodiscard]] Face pressed_face(const ngui::gfx::Color& color);

/// \param face A surface.
/// \return The same lit from below.
[[nodiscard]] Face turned(const Face& face);

/// \param face A surface.
/// \param part Where in it, 0 to 1.
/// \return Its color there.
[[nodiscard]] ngui::gfx::Color color_at(const Face& face, float part);

/// \param theme The colors of windows.
/// \param accent The color of what is active.
/// \return That of the line around what has the focus: in dark colors a
/// lighter one.
[[nodiscard]] ngui::gfx::Color mark_on(const Theme& theme,
                                       const ngui::gfx::Color& accent);

/// \param accent The color of what is active.
/// \return Text on it: white, or black on a light one.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent);

}  // namespace oroboruslook::details
