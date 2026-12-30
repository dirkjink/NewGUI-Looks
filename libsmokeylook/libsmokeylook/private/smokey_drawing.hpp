// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libsmokeylook/private/smokey_colors.hpp>
#include <libsmokeylook/private/smokey_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <span>
#include <string_view>

namespace smokeylook::details {

using lookcommon::band_of;
using lookcommon::box_in;
using lookcommon::draw_dotted;
using lookcommon::draw_lines;
using lookcommon::draw_pattern;
using lookcommon::fill;
using lookcommon::has_area;
using lookcommon::inset_sides;
using lookcommon::line_height;
using lookcommon::shows_focus;

/// The width of the lines.
inline constexpr float line_width = 1;
/// From the edge of a control to what it shows: its line, two pixels and the
/// dots of the focus.
inline constexpr float control_inset = 4;
/// From the edge of a control to the dots of the focus.
inline constexpr float focus_inset = 3;
/// How wide the relief around a text field or a list is.
inline constexpr float relief_width = 2;
/// From the edge to what is inside a text field: its relief and the line of the
/// focus.
inline constexpr float field_inset = 3;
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

/// Draws a surface without its line.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param face Its colors.
void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face);

/// Draws a surface in its line.
/// \param canvas The canvas to draw on.
/// \param rect Its place, with the line.
/// \param face Its colors.
/// \param borders The sides with a line.
/// \param width How wide the line is.
void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
              BorderFlags borders = ngui::look::all_borders,
              float width = line_width);

/// Draws a surface in its line, both round.
/// \param canvas The canvas to draw on.
/// \param rect Its place, with the line.
/// \param face Its colors.
void draw_disk(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face);

/// Draws the background of menus and of the frame: every fourth row is a bit
/// darker, beginning with the second one.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param theme The colors.
void draw_paper(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme);

/// Draws the two lines of a relief.
/// \param canvas The canvas to draw on.
/// \param rect Its place; on return the area inside.
/// \param theme The colors.
/// \param sunken Whether what is inside lies deeper, as in a text field.
/// \param borders The sides to draw.
void draw_relief(gfx::Canvas& canvas, gfx::Rect& rect, const Theme& theme,
                 bool sunken, BorderFlags borders = ngui::look::all_borders);

/// Draws a sign with soft edges in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param rows Its pixels: '#' has the color, a digit so many tenths of it.
/// \param color Its color.
/// \param scale How much larger than \a rows it is.
void draw_sign(gfx::Canvas& canvas, const gfx::Rect& rect,
               std::span<const std::string_view> rows, const gfx::Color& color,
               float scale);

/// Draws the sign of a drop-down: an arrow up and one down.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param color Its color.
/// \param scale How much larger than at the font size of 12 pixels it is.
void draw_double_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                       const gfx::Color& color, float scale);

/// \param length A length at the font size of 12 pixels.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param text The text system with the plain font in use.
/// \return How much larger than 12 pixels that font is.
[[nodiscard]] float scale_of(const text::TextSystem& text);

/// Draws an arrow in the middle of \a rect: steps of one pixel.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones are plain triangles
/// that point into the corner.
/// \param color The arrow's color.
/// \param scale How much larger than at the font size of 12 pixels it is.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float scale);

/// Draws a cross, the mark of a check box that is on, in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param color Its color.
/// \param scale How much larger than at the font size of 12 pixels it is.
void draw_cross(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& color, float scale);

/// Draws a tick, the mark of an item of a menu, in the middle of \a rect.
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

}  // namespace smokeylook::details
