// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>

#include <cstdint>

namespace serenityoslook::details {

/// \param rgb The color as 0xRRGGBB.
/// \param alpha Its opacity, 0 to 1.
/// \return The color.
constexpr ngui::gfx::Color hex(std::uint32_t rgb, float alpha = 1.0F) {
  return ngui::gfx::Color::from_rgba8(static_cast<std::uint8_t>(rgb >> 16U),
                                      static_cast<std::uint8_t>(rgb >> 8U),
                                      static_cast<std::uint8_t>(rgb), 255)
      .with_alpha(alpha);
}

/// Where the title bar of the active window begins in the scheme "Default"
/// unless the system has an accent color, and the same in the scheme "Dark".
inline constexpr ngui::gfx::Color own_accent = hex(0x6E2209);
inline constexpr ngui::gfx::Color own_dark_accent = hex(0x3D3D4F);
/// Where that of the other windows begins, in both schemes.
inline constexpr ngui::gfx::Color inactive_caption = hex(0x808080);
inline constexpr ngui::gfx::Color dark_inactive_caption = hex(0x606060);

/// \param color A color, possibly translucent.
/// \param under The opaque color below it.
/// \return What one sees: an opaque color.
[[nodiscard]] ngui::gfx::Color over(const ngui::gfx::Color& color,
                                    const ngui::gfx::Color& under);

/// \param color A color.
/// \param factor What its channels are multiplied by.
/// \return The darker or lighter color.
[[nodiscard]] ngui::gfx::Color toned(const ngui::gfx::Color& color,
                                     float factor);

/// The colors of a surface, its edges and what is disabled on it.
struct Shades {
  ngui::gfx::Color surface{};   ///< The surface.
  ngui::gfx::Color light{};     ///< Where light falls on its edges.
  ngui::gfx::Color dark{};      ///< The edges in the shade.
  ngui::gfx::Color darkest{};   ///< The outer edges in the shade.
  ngui::gfx::Color groove{};    ///< Scroll bars, and buttons that are on.
  ngui::gfx::Color hover{};     ///< The surface under the mouse.
  ngui::gfx::Color disabled{};  ///< Signs and text that are disabled.
  /// What disabled signs and text are embossed with, a pixel to the lower
  /// right.
  ngui::gfx::Color emboss{};
};

/// \param color An opaque color.
/// \param is_dark Whether the application is shown dark: every scheme has its
/// own edges, whatever they are drawn on.
/// \return The shades of a surface of that color.
[[nodiscard]] Shades shades_of(const ngui::gfx::Color& color, bool is_dark);

/// \param color The color a title bar or a progress bar begins with.
/// \return The one it ends with.
[[nodiscard]] ngui::gfx::Color caption_end(const ngui::gfx::Color& color);

/// \param color The color the title bar begins with.
/// \return The accent the chosen tab is marked with: the scheme's own with the
/// colors of the schemes, else \a color itself.
[[nodiscard]] ngui::gfx::Color tab_accent(const ngui::gfx::Color& color);

/// \param color A color to write on.
/// \return White or black, whichever can be read on it.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& color);

/// How far the shadow of windows and menus reaches.
inline constexpr float shadow_reach = 12;

/// Draws the soft shadow of a window or menu, as rings of falling opacity.
/// \param canvas The canvas to draw on.
/// \param shape What throws the shadow; the caller draws it over the shadow.
void draw_shadow(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& shape);

}  // namespace serenityoslook::details
