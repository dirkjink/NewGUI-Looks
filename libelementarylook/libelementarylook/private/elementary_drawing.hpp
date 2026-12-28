// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libelementarylook/private/elementary_colors.hpp>
#include <libelementarylook/private/elementary_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <optional>

namespace elementarylook::details {

/// The width of the theme's borders and separators.
inline constexpr float line_width = 1;
/// The radius of the corners of buttons, fields and tabs.
inline constexpr float corner_radius = 3;
/// The width of the ring of the keyboard focus, which lies outside the border.
inline constexpr float focus_width = 2;

// Colors several controls share (docs/elementary-look.md)
inline constexpr Shade border_shade{.light = hex(0xC8C8C8),
                                    .dark = hex(0x242424)};
/// The border of what is not a control: groups, pages of tabs, menus.
inline constexpr Shade frame_shade{.light = hex(0xC8C8C8),
                                   .dark = hex(0x0D0D0D)};
inline constexpr Shade pressed_border{.light = hex(0xBEBEBE),
                                      .dark = hex(0x1E1E1E)};
inline constexpr Shade disabled_border{.light = hex(0xDEDEDE),
                                       .dark = hex(0x2B2B2B)};
inline constexpr Shade disabled_text{.light = hex(0x979797),
                                     .dark = hex(0x999999)};

/// A surface as the theme shades it: a vertical gradient, with a first row of
/// pixels and perhaps an edge of their own.
struct Face {
  gfx::Color first{};                             ///< The first row.
  gfx::Color from{};                              ///< Below it.
  gfx::Color to{};                                ///< At the bottom.
  std::optional<gfx::Color> edge = std::nullopt;  ///< The pixel at the sides
                                                  ///< and the bottom.
};

/// A Face in elementary's light and dark variant.
struct FaceShade {
  Shade first{};                             ///< Face::first.
  Shade from{};                              ///< Face::from.
  Shade to{};                                ///< Face::to.
  std::optional<Shade> edge = std::nullopt;  ///< Face::edge.

  /// \param palette The palette drawn with.
  /// \return The surface of the variant \a palette belongs to.
  [[nodiscard]] Face for_palette(const Palette& palette) const;
};

/// The surface of buttons, column titles and the like.
inline constexpr FaceShade button_face{
    .first = {.light = hex(0xFCFCFC), .dark = hex(0x525252)},
    .from = {.light = hex(0xFAFAFA), .dark = hex(0x474747)},
    .to = {.light = hex(0xFAFAFA), .dark = hex(0x414141)}};

/// \param color A color.
/// \return A surface of that color alone.
[[nodiscard]] constexpr Face plain_face(const gfx::Color& color) {
  return {.first = color, .from = color, .to = color};
}

/// \param rect The area the gradient is for.
/// \param from The color at its top.
/// \param to The color at its bottom.
/// \return A paint that goes from one to the other.
[[nodiscard]] gfx::Paint falling_paint(const gfx::Rect& rect,
                                       const gfx::Color& from,
                                       const gfx::Color& to);

/// Draws a surface.
/// \param canvas The canvas to draw on.
/// \param shape The surface's outline.
/// \param face Its colors.
void draw_face(gfx::Canvas& canvas, const gfx::RRect& shape, const Face& face);

/// \param length A length at the theme's font size.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param rect A rectangle.
/// \return Whether there is anything to draw in \a rect: it is finite and not
/// empty. Views hand over whatever their layout gave.
[[nodiscard]] bool has_area(const gfx::Rect& rect);

/// \param palette The palette drawn with.
/// \return The accent color.
[[nodiscard]] gfx::Color accent_of(const Palette& palette);

/// \param rect A rectangle.
/// \return \a rect rounded by half its smaller side.
[[nodiscard]] gfx::RRect capsule_of(const gfx::Rect& rect);

/// \param rect A rectangle.
/// \param thickness How thick the band is, at most as \a rect.
/// \param orientation The direction the band runs in.
/// \return A band in the middle of \a rect, from end to end.
[[nodiscard]] gfx::Rect band_of(const gfx::Rect& rect, float thickness,
                                layout::Orientation orientation);

/// \param rect A rectangle.
/// \param side The side of the square, at most as \a rect has room for.
/// \return A square in the middle of \a rect.
[[nodiscard]] gfx::Rect square_in(const gfx::Rect& rect, float side);

/// \param rect A rectangle.
/// \param by How far to move the sides in \a borders inwards.
/// \param borders The sides to move.
/// \return The smaller rectangle.
[[nodiscard]] gfx::Rect inset_sides(const gfx::Rect& rect, float by,
                                    BorderFlags borders);

/// \param radii The radii of a rounded rectangle.
/// \param by How far inside it the wanted one lies.
/// \return The radii there; a square corner stays square.
[[nodiscard]] gfx::Radii inner_radii(const gfx::Radii& radii, float by);

/// Draws a line on each side of \a rect in \a borders.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle; on return the area inside the lines.
/// \param color The lines' color.
/// \param borders The sides to draw.
void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders);

/// \param flags The state of a control.
/// \return Whether it shows the keyboard focus.
[[nodiscard]] bool shows_focus(ControlStateFlags flags);

/// Draws a surface with the theme's border. Where a side is not in \a borders
/// it continues in what lies beside it.
/// \param canvas The canvas to draw on.
/// \param shape The outline.
/// \param face The surface; std::nullopt for none.
/// \param line The border's color.
/// \param borders The sides with a border.
void draw_box(gfx::Canvas& canvas, const gfx::RRect& shape,
              const std::optional<Face>& face, const gfx::Color& line,
              BorderFlags borders = ngui::look::all_borders);

/// The radii of a box: \a radius, but square at both ends of a side that is
/// not in \a borders.
/// \param radius The radius of the round corners.
/// \param borders The sides with a border.
/// \return The radii.
[[nodiscard]] gfx::Radii radii_of(float radius, BorderFlags borders);

/// Draws the ring of the keyboard focus around a shape.
/// \param canvas The canvas to draw on.
/// \param palette The palette drawn with.
/// \param inner What the ring goes around.
/// \param width The ring's width.
void draw_focus_ring(gfx::Canvas& canvas, const Palette& palette,
                     const gfx::RRect& inner, float width = focus_width);

/// \param palette The palette drawn with.
/// \param usual The color of a border without the focus.
/// \return The border's color with the focus: the accent, but the usual one in
/// the dark variant.
[[nodiscard]] gfx::Color focused_line(const Palette& palette,
                                      const gfx::Color& usual);

/// \param palette The palette drawn with.
/// \param under The color below.
/// \return The pale accent of selected text and of a flat button with the
/// focus.
[[nodiscard]] gfx::Color pale_accent(const Palette& palette,
                                     const gfx::Color& under);

/// \param palette The palette drawn with.
/// \return The color of text on the pale accent.
[[nodiscard]] gfx::Color accent_text(const Palette& palette);

/// Draws elementary's arrow, a filled triangle, in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's opaque color.
/// \param half Half the length of the arrow's base.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half);

/// The \a half of draw_arrow() in the theme's controls.
inline constexpr float arrow_half = 5.5F;

/// Draws elementary's check mark, also that of a radio button.
/// \param canvas The canvas to draw on.
/// \param box The check box, 15 wide in the theme.
/// \param color The mark's opaque color.
void draw_check_mark(gfx::Canvas& canvas, const gfx::Rect& box,
                     const gfx::Color& color);

}  // namespace elementarylook::details
