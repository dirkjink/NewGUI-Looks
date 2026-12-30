// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <cstdint>

namespace waimealook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// \param from A color.
/// \param to Another one.
/// \param part How much of \a to there is, 0 to 1.
/// \return The mixture, as opaque as \a from.
[[nodiscard]] ngui::gfx::Color mix(const ngui::gfx::Color& from,
                                   const ngui::gfx::Color& to, float part);

/// \param color An opaque color.
/// \return Whether text on it has to be black.
[[nodiscard]] bool is_light(const ngui::gfx::Color& color);

/// The colors of windows and controls (docs/waimea-look.md, "Colors").
struct Theme {
  bool dark = false;         ///< Whether windows are dark.
  ngui::gfx::Color paper{};  ///< Windows.
  ngui::gfx::Color ink{};    ///< Text and signs on them, and on buttons.
  ngui::gfx::Color field{};  ///< Text fields and lists.
  ngui::gfx::Color gray{};   ///< Disabled text.
  ngui::gfx::Color rule{};   ///< Around groups, and between controls.
  ngui::gfx::Color line{};   ///< Around controls, and around the content.
  ngui::gfx::Color slot{};   ///< The lanes of scroll bars.
};

/// A surface that gets from one color at its right upper corner to another at
/// its left lower one, as Waimea's gradient "crossdiagonal" does.
struct Face {
  ngui::gfx::Color from{};
  ngui::gfx::Color to{};
  /// Whether it changes from the right to the left only.
  bool level = false;
};

/// The blue of the default style's title bars.
inline constexpr ngui::gfx::Color blue = hex(0x5060A0);
/// The color in the middle of the edge below a window.
inline constexpr ngui::gfx::Color green = hex(0x708878);
/// How much of what lies behind them shows through menus and the title bars of
/// windows without the focus.
inline constexpr float see_through = 0.396F;
/// The same for the edge below windows without the focus.
inline constexpr float edge_see_through = 0.494F;
/// Text on a gray surface: that of what is on but disabled.
inline constexpr ngui::gfx::Color pale = hex(0xDFDFDF);

/// \param paper The color of windows.
/// \return The colors that go with it: dark ones if it is dark.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper);

/// \param theme The colors of windows.
/// \return Buttons, menu bars and the titles of columns.
[[nodiscard]] Face button_face(const Theme& theme);

/// \param theme The colors of windows.
/// \return What is on but disabled, and grooves.
[[nodiscard]] Face gray_face(const Theme& theme);

/// \param color A color.
/// \return A surface that has it everywhere.
[[nodiscard]] Face plain_face(const ngui::gfx::Color& color);

/// \param color A color, such as the blue of the default style.
/// \return The title of a menu in it: what is on, and the chosen tab.
[[nodiscard]] Face accent_face(const ngui::gfx::Color& color);

/// \param color A color, such as the green of the default style.
/// \return The edge below a window in it; also progress bars.
[[nodiscard]] Face edge_face(const ngui::gfx::Color& color);

/// \return The golden grips at the ends of that edge; also the handles of
/// scroll bars, sliders and switches.
[[nodiscard]] Face grip_face();

/// \param theme The colors of windows.
/// \param accent The color of what is active.
/// \param focus Whether the window has the focus.
/// \return Its title bar.
[[nodiscard]] Face title_face(const Theme& theme,
                              const ngui::gfx::Color& accent, bool focus);

/// \param accent The color of what is active.
/// \return What is chosen in menus and lists. Waimea's gets lighter to the
/// left, where NewGUI writes the labels: here it is the other way round.
[[nodiscard]] Face chosen_face(const ngui::gfx::Color& accent);

/// \param accent The color of what is active.
/// \return What is assumed to lie behind translucent surfaces that NewGUI
/// cannot draw as such: near the blue of Waimea's desktop.
[[nodiscard]] ngui::gfx::Color behind(const ngui::gfx::Color& accent);

/// \param theme The colors of windows.
/// \return The color of menus, through which some of what lies behind them
/// shows.
[[nodiscard]] ngui::gfx::Color menu_tint(const Theme& theme);

/// \param face A surface.
/// \return The same with its colors exchanged.
[[nodiscard]] Face turned(const Face& face);

/// \param face A surface.
/// \param x Where in it from the left, 0 to 1.
/// \param y Where in it from above, 0 to 1.
/// \return Its color there.
[[nodiscard]] ngui::gfx::Color color_at(const Face& face, float x, float y);

/// \param theme The colors of windows.
/// \param accent The color of what is active.
/// \return That of the line around what has the focus: in dark colors a
/// lighter one.
[[nodiscard]] ngui::gfx::Color mark_on(const Theme& theme,
                                       const ngui::gfx::Color& accent);

/// \param accent The color of what is active.
/// \return Text on it: white, or black on a light one.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent);

}  // namespace waimealook::details
