// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace grandcanyonlook::details {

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

/// \param color A color.
/// \return How bright it is to the eye, 0 to 1.
[[nodiscard]] float brightness(const ngui::gfx::Color& color);

/// \param color An opaque color.
/// \return Whether text on it has to be black.
[[nodiscard]] bool is_light(const ngui::gfx::Color& color);

/// The dusty rose of the original: its chosen rows.
inline constexpr ngui::gfx::Color dust = hex(0xD8C2AD);
inline constexpr ngui::gfx::Color white = hex(0xFFFFFF);
inline constexpr ngui::gfx::Color black = hex(0x000000);

/// The colors of windows and controls (docs/grand-canyon-look.md, "Colors").
struct Theme {
  bool dark = false;             ///< Whether windows are dark.
  ngui::gfx::Color accent{};     ///< What takes the place of #dust.
  ngui::gfx::Color paper{};      ///< Windows.
  ngui::gfx::Color ink{};        ///< Text and signs.
  ngui::gfx::Color gray{};       ///< Disabled text.
  ngui::gfx::Color field{};      ///< Text fields and lists.
  ngui::gfx::Color light{};      ///< The light edge of a relief.
  ngui::gfx::Color shade{};      ///< The dark edge of a relief, and rules.
  ngui::gfx::Color edge{};       ///< The darkest line of a relief.
  ngui::gfx::Color moss{};       ///< The shadow in a lane.
  ngui::gfx::Color gleam{};      ///< The light at the end of a lane.
  ngui::gfx::Color rim{};        ///< Around tab pages and what is disabled.
  ngui::gfx::Color rim_light{};  ///< Inside it, below and at the right.
};

/// The surface of what one can press, a shell: rings around a middle in one
/// color. The rings above and at the left differ from those below and at the
/// right.
struct Shell {
  ngui::gfx::Color line{};                  ///< The line above.
  ngui::gfx::Color last{};                  ///< The line below.
  std::array<ngui::gfx::Color, 3> upper{};  ///< From the line above inwards.
  std::array<ngui::gfx::Color, 4> lower{};  ///< From the line below inwards.
  ngui::gfx::Color middle{};
  ngui::gfx::Color glint{};  ///< The spot of light in the upper left corner.
  ngui::gfx::Color glow{};   ///< Around it.
};

/// A part of the title bar: colors that follow each other from the top down.
struct Face {
  static constexpr std::size_t count = 4;  ///< How many colors there are.
  std::array<ngui::gfx::Color, count> colors{};
  std::array<float, count> offsets{};  ///< Where they are, 0 to 1.
};

/// \param paper The color of windows.
/// \param accent The color that takes the place of the original's rose.
/// \return The colors that go with it: dark ones if it is dark.
[[nodiscard]] Theme make_theme(const ngui::gfx::Color& paper,
                               const ngui::gfx::Color& accent);

/// \param original A color of the original with a trace of its rose.
/// \param accent The color that takes the place of #dust.
/// \return The color in the tone of \a accent, as bright as \a original; with
/// #dust itself \a original.
[[nodiscard]] ngui::gfx::Color tinted(const ngui::gfx::Color& original,
                                      const ngui::gfx::Color& accent);

/// \param theme The colors of windows.
/// \return Buttons, handles and marks at rest: sand.
[[nodiscard]] Shell sand_shell(const Theme& theme);

/// \param theme The colors of windows.
/// \return Those under the mouse, pressed or on, and what is chosen: rose.
[[nodiscard]] Shell rose_shell(const Theme& theme);

/// \param theme The colors of windows.
/// \return The line around windows and what has the color of the title bar.
[[nodiscard]] ngui::gfx::Color frame_line(const Theme& theme);

/// The upper, light part of the title bar and the lower one, from which the
/// first is parted by an edge.
struct TitleFaces {
  Face upper{};
  Face lower{};
};

/// \param theme The colors of windows.
/// \return The title bar.
[[nodiscard]] TitleFaces title_faces(const Theme& theme);

/// \param accent A color that fills a row.
/// \return The text on it: black as in the original, or white on a dark one.
[[nodiscard]] ngui::gfx::Color text_on(const ngui::gfx::Color& accent);

}  // namespace grandcanyonlook::details
