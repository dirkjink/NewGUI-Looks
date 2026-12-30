// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libraleighlook/private/raleigh_colors.hpp>
#include <libraleighlook/private/raleigh_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>

namespace raleighlook::details {

using lookcommon::band_of;
using lookcommon::box_in;
using lookcommon::draw_lines;
using lookcommon::draw_pattern;
using lookcommon::fill;
using lookcommon::has_area;
using lookcommon::inset_sides;
using lookcommon::line_height;
using lookcommon::shows_focus;

/// The width of the lines.
inline constexpr float line_width = 1;
/// From the edge of a control to what it shows: its two lines, two pixels and
/// the dots of the focus.
inline constexpr float control_inset = 5;
/// From the edge of a control to the dots of the focus.
inline constexpr float focus_inset = 3;
/// From the edge to what is inside the two lines: of drop-downs, whose bar
/// widgets::MenuField puts there, text fields and lists.
inline constexpr float field_inset = 2;

/// \param palette The palette drawn with.
/// \return The colors to draw with.
[[nodiscard]] Theme theme_of(const Palette& palette);

/// \param theme The colors drawn with.
/// \param flags The state of a control.
/// \return The color of its text: gray when it is disabled.
[[nodiscard]] gfx::Color text_color_of(const Theme& theme,
                                       ControlStateFlags flags);

/// The color of the outer lines, also in dark colors.
inline constexpr gfx::Color line_color = hex(0x000000);

/// How the edges of a box lie. The light comes from above and the left.
enum class Relief : std::uint8_t {
  raised,  ///< Light above and at the left, black and dark on the other sides.
  sunk,    ///< Dark and black above and at the left, light on the other sides.
  groove,  ///< Sunk, with one line only.
};

/// Draws a box: its color and the lines around it.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param surface Its colors.
/// \param relief How its edges lie.
/// \param borders The sides with lines.
void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect,
              const Surface& surface, Relief relief = Relief::raised,
              BorderFlags borders = ngui::look::all_borders);

/// Draws the two lines of a raised box and nothing inside them.
/// \param canvas The canvas to draw on.
/// \param rect The box.
/// \param surface Its colors.
/// \param borders The sides to draw.
void draw_raised_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
                      const Surface& surface,
                      BorderFlags borders = ngui::look::all_borders);

/// Draws the two lines of a sunk box, such as those of text fields, lists and
/// check boxes, and nothing inside them.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param surface The colors of the window it is in.
/// \param rim The color of the inner line below and at the right.
/// \param inner The color of the inner line above and at the left.
/// \param borders The sides to draw.
void draw_sunk_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
                    const Surface& surface, const gfx::Color& rim,
                    const gfx::Color& inner = line_color,
                    BorderFlags borders = ngui::look::all_borders);

/// Draws a line on each side of \a rect in \a borders: in one color above and
/// at the left, in another below and at the right.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param upper The color above and at the left.
/// \param lower The color below and at the right, which the corners get.
/// \param borders The sides to draw.
void draw_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& upper, const gfx::Color& lower,
               BorderFlags borders = ngui::look::all_borders);

/// Draws a line of dots: the focus.
/// \param canvas The canvas to draw on.
/// \param rect The place of the line.
/// \param color Its color.
void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color);

/// Draws a groove 2 pixels wide, as in the thumb of a slider or before the
/// arrows of a drop-down: a dark line and a light one beside it.
/// \param canvas The canvas to draw on.
/// \param rect Its place, 2 pixels wide or high.
/// \param surface The colors of what it is in.
void draw_groove(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const Surface& surface);

/// Draws a row of up to seven dots in the middle of \a rect: the handle between
/// two views.
/// \param canvas The canvas to draw on.
/// \param rect The handle.
/// \param surface Its colors.
/// \param orientation The direction of the row.
void draw_dots(gfx::Canvas& canvas, const gfx::Rect& rect,
               const Surface& surface, layout::Orientation orientation);

/// \param length A length at the font size of 12 pixels.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// Draws an arrow in the middle of \a rect: a triangle in steps of whole
/// pixels.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones are plain triangles
/// that point into the corner.
/// \param color The arrow's color.
/// \param side The length of its base, made odd.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float side);

}  // namespace raleighlook::details
