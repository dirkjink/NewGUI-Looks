// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libindustriallook/private/industrial_colors.hpp>
#include <libindustriallook/private/industrial_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

namespace industriallook::details {

/// The width of the lines.
inline constexpr float line_width = 1;
/// From the edge of a control to what it shows: its line and the dots of the
/// focus.
inline constexpr float control_inset = 4;
/// The same in drop-downs, whose bar widgets::MenuField puts there, and in text
/// fields.
inline constexpr float field_inset = 2;

/// \param palette The palette drawn with.
/// \return The colors to draw with.
[[nodiscard]] Theme theme_of(const Palette& palette);

/// \param theme The colors drawn with.
/// \param flags The state of a control.
/// \return The color of its text: gray when it is disabled.
[[nodiscard]] gfx::Color text_color_of(const Theme& theme,
                                       ControlStateFlags flags);

/// \param flags The state of a control.
/// \return Whether it shows the keyboard focus.
[[nodiscard]] bool shows_focus(ControlStateFlags flags);

/// \param rect The area of a surface.
/// \param from Its color above.
/// \param to Its color below.
/// \return The gradient between them.
[[nodiscard]] gfx::Paint gradient(const gfx::Rect& rect, const gfx::Color& from,
                                  const gfx::Color& to);

/// Fills \a rect if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param color Its color.
void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color);

/// Fills \a rect if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param paint Its color or gradient.
void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Paint& paint);

/// Draws a line around \a rect whose corners are cut off, as if it was round;
/// what lies behind stays visible there.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param color The line's color.
/// \param borders The sides to draw; corners between two of them are cut.
void draw_outline(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const gfx::Color& color,
                  BorderFlags borders = ngui::look::all_borders);

/// Draws a box: a surface inside such a line.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param face The color of its surface.
/// \param line The color of its line.
/// \param borders The sides with a line.
void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect,
              const gfx::Color& face, const gfx::Color& line,
              BorderFlags borders = ngui::look::all_borders);

/// Draws a groove: a surface inside a line that lacks only the pixels in its
/// corners.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param face The color of its surface.
/// \param line The color of its line.
void draw_rail(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& face, const gfx::Color& line);

/// Draws the soft shade of a button along its lower and its right edge.
/// \param canvas The canvas to draw on.
/// \param rect The place of the button with its line.
/// \param face The color of its surface.
/// \param strength How strong the shade is, 1 at rest.
void draw_shade(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& face, float strength);

/// Draws the shades of a button that is pressed or on: a stronger one above and
/// at the left, and a soft one below and at the right.
/// \param canvas The canvas to draw on.
/// \param rect The place of the button with its line.
/// \param face The color of its surface.
void draw_sunk_shade(gfx::Canvas& canvas, const gfx::Rect& rect,
                     const gfx::Color& face);

/// Draws a line of dots: the focus.
/// \param canvas The canvas to draw on.
/// \param rect The place of the line.
/// \param color Its color.
void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color);

/// Draws the dots of what one can take with the mouse, in the middle of
/// \a rect: three rows, the middle one between the others.
/// \param canvas The canvas to draw on.
/// \param rect The thumb or handle.
/// \param dot The color of the dots.
/// \param around The color of the pixels beside each dot.
/// \param orientation The direction in which one dot follows the other.
void draw_grip(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& dot, const gfx::Color& around,
               layout::Orientation orientation);

/// Draws a line on each side of \a rect in \a borders.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle; on return the area inside the lines.
/// \param color The lines' color.
/// \param borders The sides to draw.
/// \param width How wide the lines are; at most half of \a rect.
void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders = ngui::look::all_borders,
                float width = line_width);

/// \param length A length at the font size of 12 pixels.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param text The text system with the plain font in use.
/// \return The height of a line of that font, whole pixels: GTK makes its
/// controls as high as their text and a few pixels.
[[nodiscard]] float line_height(const text::TextSystem& text);

/// \param rect A rectangle.
/// \return Whether there is anything to draw in \a rect: it is finite and not
/// empty. Views hand over whatever their layout gave.
[[nodiscard]] bool has_area(const gfx::Rect& rect);

/// \param rect A rectangle.
/// \param thickness How thick the band is, at most as \a rect.
/// \param orientation The direction the band runs in.
/// \return A band in the middle of \a rect, from end to end.
[[nodiscard]] gfx::Rect band_of(const gfx::Rect& rect, float thickness,
                                layout::Orientation orientation);

/// \param rect A rectangle.
/// \param size The size of the box, at most as \a rect has room for.
/// \return A box in the middle of \a rect, on whole pixels.
[[nodiscard]] gfx::Rect box_in(const gfx::Rect& rect, gfx::Size size);

/// \param rect A rectangle.
/// \param by How far to move the sides in \a borders inwards.
/// \param borders The sides to move.
/// \return The smaller rectangle.
[[nodiscard]] gfx::Rect inset_sides(const gfx::Rect& rect, float by,
                                    BorderFlags borders);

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

/// Draws the check mark.
/// \param canvas The canvas to draw on.
/// \param box The place of a check box, 13 pixels wide at the base font size.
/// \param color The mark's color.
void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color);

}  // namespace industriallook::details
