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

/// The largest square in the middle of a rectangle, on whole pixels: the place
/// of a check mark.
/// \param rect A rectangle.
/// \return The square.
[[nodiscard]] ngui::gfx::Rect mark_square(const ngui::gfx::Rect& rect);

/// The groove of a slider in the middle of its bar.
/// \param rect The bar; a groove that is thicker reaches beyond it.
/// \param orientation The direction of the slider.
/// \param thickness How thick the groove is.
/// \return The groove, on whole pixels.
[[nodiscard]] ngui::gfx::Rect groove_of(const ngui::gfx::Rect& rect,
                                        ngui::layout::Orientation orientation,
                                        float thickness);

/// The filled part of a slider's or a progress bar's groove.
/// \param bar The groove.
/// \param scale How much of it is filled, from 0 to 1; less, more and what is
/// not a number is drawn as the nearest of them or as 0.
/// \param orientation Its direction: from the left or from below.
/// \return The part, on whole pixels.
[[nodiscard]] ngui::gfx::Rect filled_part(
    const ngui::gfx::Rect& bar, float scale,
    ngui::layout::Orientation orientation);

/// A rectangle whose short sides are half circles.
/// \param rect A rectangle.
/// \return The shape.
[[nodiscard]] ngui::gfx::RRect capsule_of(const ngui::gfx::Rect& rect);

/// The radii of a button that is joined to another one: square at both ends of
/// a side without a border.
/// \param radii The radii of the free button.
/// \param borders The sides with a border.
/// \return The radii.
[[nodiscard]] ngui::gfx::Radii joined_radii(const ngui::gfx::Radii& radii,
                                            ngui::look::BorderFlags borders);

/// Whether a list stands in a sidebar.
/// \param kind The kind of list.
/// \return Whether it does.
[[nodiscard]] bool is_sidebar(ngui::look::ListKind kind);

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

/// Whether the mouse is over a control.
/// \param flags The state of a control.
/// \return Whether it is; never for a disabled one.
[[nodiscard]] bool is_hot(ngui::look::ControlStateFlags flags);

/// Whether a button looks pressed in.
/// \param flags The state of a button.
/// \return Whether it is on, also in part, or held down.
[[nodiscard]] bool is_sunken(ngui::look::ControlStateFlags flags);

/// Whether a button shows its surface: a flat one only if it is on or if the
/// mouse or the focus is at it.
/// \param flags The state of a button.
/// \return Whether it does.
[[nodiscard]] bool has_surface(ngui::look::ControlStateFlags flags);

/// Whether a button shows its edge: as has_surface(), but the focus alone does
/// not count.
/// \param flags The state of a button.
/// \return Whether it does.
[[nodiscard]] bool has_edge(ngui::look::ControlStateFlags flags);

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

/// Draws two lines around a rectangle that give it a raised or a sunken edge.
/// The lower one is under the upper one.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param upper The color of the line above and to the left.
/// \param lower The color of the line below and to the right.
/// \param borders The sides to draw.
void draw_edge(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& rect,
               const ngui::gfx::Color& upper, const ngui::gfx::Color& lower,
               ngui::look::BorderFlags borders = ngui::look::all_borders);

/// Fills a rounded rectangle if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param radii Its radii.
/// \param paint What with.
void fill_round(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& rect,
                const ngui::gfx::Radii& radii, const ngui::gfx::Paint& paint);

/// A paint that changes its color from above to below.
/// \param rect The rectangle to fill with it.
/// \param from The color above.
/// \param to The color below.
/// \return A gradient, or one color if both are the same.
[[nodiscard]] ngui::gfx::Paint falling_paint(const ngui::gfx::Rect& rect,
                                             const ngui::gfx::Color& from,
                                             const ngui::gfx::Color& to);

/// The dashes of a line.
struct Dashes {
  float length = 1;  ///< How long a dash is.
  float period = 2;  ///< From one dash to the next.
};

/// Draws a line of dashes around a rectangle, 1 wide: the focus of GTK+. Each
/// side starts with a dash; a side of more than 4096 has a plain line.
/// \param canvas The canvas to draw on.
/// \param rect The place of the line.
/// \param color Its color.
/// \param dashes Its dashes.
void draw_dashed(ngui::gfx::Canvas& canvas, const ngui::gfx::Rect& rect,
                 const ngui::gfx::Color& color, const Dashes& dashes);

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
