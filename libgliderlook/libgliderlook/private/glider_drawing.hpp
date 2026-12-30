// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libgliderlook/private/glider_colors.hpp>
#include <libgliderlook/private/glider_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <span>
#include <string_view>

namespace gliderlook::details {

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
/// From the edge of a control to what it shows: its two lines, and that of the
/// focus.
inline constexpr float control_inset = 3;
/// From the edge to what is inside a text field or a list: its two lines.
inline constexpr float field_inset = 2;
/// From the edge of a drop-down to the bar widgets::MenuField puts into it.
inline constexpr float menu_field_inset = 2;

/// \param palette The palette drawn with.
/// \return The colors to draw with.
[[nodiscard]] Theme theme_of(const Palette& palette);

/// \param theme The colors drawn with.
/// \param flags The state of a control.
/// \return The color of its text on the window: gray when it is disabled.
[[nodiscard]] gfx::Color text_color_of(const Theme& theme,
                                       ControlStateFlags flags);

/// Draws the two lines around a surface.
/// \param canvas The canvas to draw on.
/// \param rect Its place; on return the area inside the lines.
/// \param face Its colors.
/// \param borders The sides with lines.
void draw_edges(gfx::Canvas& canvas, gfx::Rect& rect, const Face& face,
                BorderFlags borders = ngui::look::all_borders);

/// Draws a surface with its lines.
/// \param canvas The canvas to draw on.
/// \param rect Its place, with the lines.
/// \param face Its colors.
/// \param borders The sides with lines.
/// \param across Whether it gets darker from the left to the right, not from
/// above.
void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
               BorderFlags borders = ngui::look::all_borders,
               bool across = false);

/// Draws a groove: a dark line and a light one beside it.
/// \param canvas The canvas to draw on.
/// \param rect Its place; on return the area inside it.
/// \param face The colors of the surface it lies in.
/// \param borders The sides to draw.
void draw_groove(gfx::Canvas& canvas, gfx::Rect& rect, const Face& face,
                 BorderFlags borders = ngui::look::all_borders);

/// Draws the line that shows the keyboard focus.
/// \param canvas The canvas to draw on.
/// \param rect Its place; on return the area inside it.
/// \param theme The colors drawn with.
/// \param borders The sides to draw.
void draw_focus(gfx::Canvas& canvas, gfx::Rect& rect, const Theme& theme,
                BorderFlags borders = ngui::look::all_borders);

/// Draws a sign in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param rows Its pixels: '#' has the color.
/// \param color Its color.
/// \param scale How much larger than \a rows it is.
void draw_sign(gfx::Canvas& canvas, const gfx::Rect& rect,
               std::span<const std::string_view> rows, const gfx::Color& color,
               float scale);

/// \param length A length at the font size of 12 pixels.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param text The text system with the plain font in use.
/// \return How much larger than 12 pixels that font is.
[[nodiscard]] float scale_of(const text::TextSystem& text);

/// Draws an arrow in the middle of \a rect: rows that get two pixels shorter
/// from one to the next, down to a single one.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones are plain triangles
/// that point into the corner.
/// \param color The arrow's color.
/// \param scale How much larger than at the font size of 12 pixels it is.
/// \param rows How many rows it has at that size.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float scale,
                int rows = 4);

/// Draws the three dimples on the handle of a slider, a scroll bar or a
/// splitter, in its middle.
/// \param canvas The canvas to draw on.
/// \param rect The handle.
/// \param face The colors of the handle.
/// \param upright Whether they lie one below the other.
void draw_grips(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
                bool upright);

/// Draws the triangle by which one knows the default button into the upper left
/// corner of \a rect, if there is room for it.
/// \param canvas The canvas to draw on.
/// \param rect The surface of the button, without its lines.
/// \param theme The colors drawn with.
/// \param scale How much larger than at the font size of 12 pixels it is.
void draw_default_corner(gfx::Canvas& canvas, const gfx::Rect& rect,
                         const Theme& theme, float scale);

/// Draws the tick of a check box or of an item of a menu, in the middle of
/// \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param color Its color.
/// \param scale How much larger than at the font size of 12 pixels it is.
void draw_tick(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& color, float scale);

/// Draws the hollow arrow that opens and closes a row of a list.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param expanded Whether the rows below are shown.
/// \param line The color of its line.
/// \param inside The color inside.
/// \param scale How much larger than at the font size of 12 pixels it is.
void draw_latch(gfx::Canvas& canvas, const gfx::Rect& rect, bool expanded,
                const gfx::Color& line, const gfx::Color& inside, float scale);

}  // namespace gliderlook::details
