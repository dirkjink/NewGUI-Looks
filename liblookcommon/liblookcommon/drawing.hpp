// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief What the looks draw with: rectangles and their parts, the states of
/// controls, lines, triangles and patterns.

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/text/text_system.hpp>

#include <array>
#include <span>
#include <string_view>

namespace lookcommon {

/// Whether there is anything to draw in a rectangle. Views hand over whatever
/// their layout gave.
/// \param rect A rectangle.
/// \return Whether \a rect is finite and not empty.
[[nodiscard]] bool has_area(const ngui::gfx::Rect& rect);

/// A band in the middle of a rectangle, from end to end, on whole pixels.
/// \param rect A rectangle.
/// \param thickness How thick the band is, at most as \a rect.
/// \param orientation The direction the band runs in.
/// \return The band.
[[nodiscard]] ngui::gfx::Rect band_of(const ngui::gfx::Rect& rect,
                                      float thickness,
                                      ngui::layout::Orientation orientation);

/// A box in the middle of a rectangle.
/// \param rect A rectangle.
/// \param size The size of the box, at most as \a rect has room for.
/// \param whole Whether it begins on whole pixels.
/// \return The box.
[[nodiscard]] ngui::gfx::Rect box_in(const ngui::gfx::Rect& rect,
                                     ngui::gfx::Size size, bool whole = true);

/// A square in the middle of a rectangle.
/// \param rect A rectangle.
/// \param side The side of the square, at most as \a rect has room for.
/// \return The square.
[[nodiscard]] ngui::gfx::Rect square_in(const ngui::gfx::Rect& rect,
                                        float side);

/// A rectangle with some of its sides moved inwards.
/// \param rect A rectangle.
/// \param by How far to move the sides in \a borders.
/// \param borders The sides to move.
/// \return The smaller rectangle.
[[nodiscard]] ngui::gfx::Rect inset_sides(const ngui::gfx::Rect& rect, float by,
                                          ngui::look::BorderFlags borders);

/// The strip along a side of a rectangle.
/// \param rect A rectangle.
/// \param side One of its sides.
/// \param thickness How thick the strip is, at most as \a rect.
/// \return The strip.
[[nodiscard]] ngui::gfx::Rect strip_of(const ngui::gfx::Rect& rect,
                                       ngui::look::Border side,
                                       float thickness);

/// A strip along a side of a rectangle, at a distance from it.
/// \param rect A rectangle.
/// \param side One of its sides.
/// \param from The distance from \a side at which the strip begins.
/// \param to The one at which it ends, at most at the other side.
/// \return The strip.
[[nodiscard]] ngui::gfx::Rect strip_of(const ngui::gfx::Rect& rect,
                                       ngui::look::Border side, float from,
                                       float to);

/// The radii of a rounded rectangle inside another one.
/// \param radii The radii of the outer one.
/// \param by How far inside it the wanted one lies.
/// \return The radii there; a square corner stays square.
[[nodiscard]] ngui::gfx::Radii inner_radii(const ngui::gfx::Radii& radii,
                                           float by);

/// The radii of a box that is square at both ends of a side without a border.
/// \param radius The radius of the round corners.
/// \param borders The sides with a border.
/// \return The radii.
[[nodiscard]] ngui::gfx::Radii radii_of(float radius,
                                        ngui::look::BorderFlags borders);

/// The side of a tab at which its page lies.
/// \param side The side of the page at which the tab is.
/// \return The opposite side.
[[nodiscard]] ngui::look::Border page_side(ngui::look::Border side);

/// Whether a control is on, also in part.
/// \param flags The state of a control.
/// \return Whether it is.
[[nodiscard]] bool is_on(ngui::look::ControlStateFlags flags);

/// Whether the mouse holds a control down.
/// \param flags The state of a control.
/// \return Whether it does; never for a disabled one.
[[nodiscard]] bool is_pressed(ngui::look::ControlStateFlags flags);

/// Whether a control shows the keyboard focus.
/// \param flags The state of a control.
/// \return Whether it does; never for a disabled one.
[[nodiscard]] bool shows_focus(ngui::look::ControlStateFlags flags);

/// The height of a line of text.
/// \param text The text system with the plain font in use.
/// \return The height for that font, whole pixels.
[[nodiscard]] float line_height(const ngui::text::TextSystem& text);

/// A triangle: its tip, then the ends of its base, against the sense of the
/// clock for one that points up.
using Triangle = std::array<ngui::gfx::Point, 3>;

/// A triangle that fills a box.
/// \param box The box.
/// \param direction Where it points; a diagonal one points into the corner.
/// \return The triangle.
[[nodiscard]] Triangle triangle_in(const ngui::gfx::Rect& box,
                                   ngui::look::ArrowDirection direction);

/// Whether an arrow points into a corner.
/// \param direction Where the arrow points.
/// \return Whether it does.
[[nodiscard]] bool is_diagonal(ngui::look::ArrowDirection direction);

/// Fills a rectangle if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param paint What with.
void fill(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& rect,
          const ngui::gfx::Paint& paint);

/// Fills a rectangle if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param color Its color.
void fill(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& rect,
          const ngui::gfx::Color& color);

/// Draws a line on each side of a rectangle in \a borders, the vertical ones
/// between the horizontal ones.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle; on return the area inside the lines.
/// \param color The lines' color.
/// \param borders The sides to draw.
/// \param width How wide the lines are.
void draw_lines(ngui::gfx::Canvas& canvas, ngui::gfx::Rect& rect,
                const ngui::gfx::Color& color,
                ngui::look::BorderFlags borders = ngui::look::all_borders,
                float width = 1);

/// Draws a pattern of pixels, scaled to a rectangle on whole pixels.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param rows The pattern, one string for each row, all of the same length.
/// \param wanted The character of the pixels to draw.
/// \param color Their color.
void draw_pattern(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& rect,
                  std::span<const std::string_view> rows, char wanted,
                  const ngui::gfx::Color& color);

/// The place of a pattern in the middle of a rectangle, scaled to whole pixels.
/// \param rect A rectangle.
/// \param rows The pattern, as for draw_pattern(); not empty.
/// \param scale How large a pixel of the pattern is.
/// \return The place, at most as large as \a rect.
[[nodiscard]] ngui::gfx::Rect pattern_in(const ngui::gfx::Rect& rect,
                                         std::span<const std::string_view> rows,
                                         float scale);

/// Draws a line of dots, every other pixel all the way around: the focus.
/// \param canvas The canvas to draw on.
/// \param rect The place of the line.
/// \param color Its color.
/// \param corner Whether it has the dot in its upper left corner.
void draw_dotted(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& rect,
                 const ngui::gfx::Color& color, bool corner = true);

/// Draws a line of dots around a rectangle like draw_dotted(), but with those
/// of opposite sides beside each other.
/// \param canvas The canvas to draw on.
/// \param rect The place of the line.
/// \param color Its color.
void draw_dotted_sides(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& rect,
                       const ngui::gfx::Color& color);

}  // namespace lookcommon
