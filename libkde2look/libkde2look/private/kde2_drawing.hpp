// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libkde2look/private/kde2_colors.hpp>
#include <libkde2look/private/kde2_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

namespace kde2look::details {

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
/// From the edge of a button to what it shows: its lines, the light ones within
/// them and the dots of the focus.
inline constexpr float control_inset = 5;
/// From the edge of a control to the dots of the focus.
inline constexpr float focus_inset = 4;
/// From the edge to what is inside the two lines: of drop-downs, whose bar
/// widgets::MenuField puts there, text fields and lists.
inline constexpr float field_inset = 2;

/// The sides the light comes from, and the others.
inline constexpr BorderFlags upper_sides =
    BorderFlags(Border::left) | Border::top;
inline constexpr BorderFlags lower_sides =
    BorderFlags(Border::right) | Border::bottom;

/// \param palette The palette drawn with.
/// \return The colors to draw with.
[[nodiscard]] Theme theme_of(const Palette& palette);

/// The color of the outermost shadows, also in dark colors.
inline constexpr gfx::Color line_color = hex(0x000000);

/// The lengths KDE's gradients have, whatever they fill.
inline constexpr float short_gradient = 24;
inline constexpr float middle_gradient = 34;
inline constexpr float long_gradient = 64;

/// Fills \a rect with KDE's gradient, from a tenth lighter than windows to a
/// tenth darker. Its length does not depend on \a rect.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param theme The colors.
/// \param length How many pixels the gradient takes.
/// \param first Which of them the first pixel of \a rect is.
/// \param orientation The direction it runs in: vertical from above.
void fill_gradient(
    gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
    float length, float first = 1,
    layout::Orientation orientation = layout::Orientation::vertical);

/// \param room How high a control is within its lines.
/// \return How long its gradient is.
[[nodiscard]] float gradient_length(float room);

/// Draws a line around \a rect without the pixels in its corners.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param color The line's color.
/// \param borders The sides to draw.
void draw_outline(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const gfx::Color& color,
                  BorderFlags borders = ngui::look::all_borders);

/// Draws a line on each side of \a rect, where the ones above and at the left
/// have both corners in which the colors meet; draw_edge() gives them to the
/// others.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param upper The color above and at the left.
/// \param lower The color below and at the right.
/// \param borders The sides to draw.
void draw_full_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
                    const gfx::Color& upper, const gfx::Color& lower,
                    BorderFlags borders = ngui::look::all_borders);

/// Draws the two lines of a sunk box, such as those of text fields, lists and
/// check boxes, and nothing inside them.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param theme The colors.
/// \param inner The color of the inner line above and at the left.
/// \param borders The sides to draw.
void draw_sunk_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
                    const Theme& theme, const gfx::Color& inner,
                    BorderFlags borders = ngui::look::all_borders);

/// Draws the two lines of a page, a menu or the title of a column: light ones
/// above and at the left, a black one and one within it on the other sides; the
/// other way round when it is held.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param theme The colors.
/// \param held Whether it is held.
/// \param borders The sides to draw.
void draw_raised_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
                      const Theme& theme, bool held = false,
                      BorderFlags borders = ngui::look::all_borders);

/// Draws a hollow with one line, as for a chosen item of a menu.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param theme The colors.
void draw_hollow(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const Theme& theme);

/// Draws the thumb of a slider or a switch, with three grooves across it.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param theme The colors.
/// \param orientation The direction it moves in.
void draw_thumb(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                layout::Orientation orientation);

/// Draws the three grooves of a thumb, in its middle.
/// \param canvas The canvas to draw on.
/// \param rect The thumb.
/// \param first The color of the first line of each groove.
/// \param second The color of the line beside it.
/// \param inset How far they end from the edges of \a rect.
/// \param orientation The direction the thumb moves in.
void draw_grip(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& first, const gfx::Color& second, float inset,
               layout::Orientation orientation);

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
/// \param side The length of its base; each row is 2 shorter.
/// \param blunt Whether its base is there twice.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float side,
                bool blunt);

}  // namespace kde2look::details
