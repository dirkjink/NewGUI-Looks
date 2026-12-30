// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace sawfishlook::details {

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

/// The colors of windows and controls (docs/sawfish-look.md, "Colors").
struct Theme {
  bool dark = false;         ///< Whether windows are dark.
  ngui::gfx::Color paper{};  ///< Windows.
  ngui::gfx::Color ink{};    ///< Text and signs on them, and on silver.
  ngui::gfx::Color field{};  ///< Text fields and lists.
  ngui::gfx::Color gray{};   ///< Disabled text.
  ngui::gfx::Color rule{};   ///< Around groups, and between controls.
  ngui::gfx::Color line{};   ///< Around controls, and around the content.
};

/// A surface: it gets from one color through a second to a third, downwards or
/// to the right.
struct Face {
  ngui::gfx::Color from{};
  ngui::gfx::Color middle{};
  ngui::gfx::Color to{};
  /// The light line above it and at its left.
  ngui::gfx::Color high{};
  /// Whether it changes from the left to the right instead of downwards.
  bool level = false;
  /// Whether it has the light line.
  bool raised = true;
};

/// microGUI's blue, that of the title: the color in the middle of its surface.
inline constexpr ngui::gfx::Color blue = hex(0x4E71AD);
/// The signs in microGUI's round buttons.
inline constexpr ngui::gfx::Color yellow = hex(0xDCBE40);
/// Those buttons themselves.
inline constexpr ngui::gfx::Color pit = hex(0x4A4A4A);
/// Text on the gray of windows without the focus.
inline constexpr ngui::gfx::Color pale = hex(0xD9D9D9);

/// \param paper The color of windows.
/// \return The colors that go with it: dark ones if it is dark.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper);

/// \param theme The colors of windows.
/// \return The silver of title bars, buttons and handles.
[[nodiscard]] Face silver_face(const Theme& theme);

/// \param theme The colors of windows.
/// \return The gray behind the title of a window without the focus; also that
/// of grooves.
[[nodiscard]] Face gray_face(const Theme& theme);

/// \param color A color, such as microGUI's blue.
/// \return The surface behind the title of the active window in it.
[[nodiscard]] Face accent_face(const ngui::gfx::Color& color);

/// \param face A surface.
/// \return The same pressed in: lit from below.
[[nodiscard]] Face held(const Face& face);

/// \param face A surface.
/// \param part Where in it, 0 to 1.
/// \return Its color there.
[[nodiscard]] ngui::gfx::Color color_at(const Face& face, float part);

/// Where a surface has its second color, and where its third one begins.
inline constexpr float middle_place = 0.28F;
inline constexpr float end_place = 0.93F;

/// \param theme The colors of windows.
/// \param accent The color of what is active.
/// \return That of the line around what has the focus: in dark colors a
/// lighter one.
[[nodiscard]] ngui::gfx::Color mark_on(const Theme& theme,
                                       const ngui::gfx::Color& accent);

/// \param accent The color of what is active.
/// \return Text on it: white, or black on a light one.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent);

}  // namespace sawfishlook::details
