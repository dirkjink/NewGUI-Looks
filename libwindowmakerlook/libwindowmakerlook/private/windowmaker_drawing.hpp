// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libwindowmakerlook/private/windowmaker_colors.hpp>
#include <libwindowmakerlook/private/windowmaker_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>

namespace windowmakerlook::details {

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
/// From the edge of a control to what it shows: its two lines, the dots of the
/// focus and another pixel.
inline constexpr float control_inset = 5;
/// From the edge of a control to the dots of the focus.
inline constexpr float focus_inset = 3;
/// From the edge to what is inside the two lines of a sunk box: a text field, a
/// list.
inline constexpr float field_inset = 2;
/// From the edge of a drop-down to the bar widgets::MenuField puts into it.
inline constexpr float menu_field_inset = 2;

/// The outer line of buttons, handles and windows, also in dark colors.
inline constexpr gfx::Color line_color = hex(0x000000);

/// \param palette The palette drawn with.
/// \return The colors to draw with.
[[nodiscard]] Theme theme_of(const Palette& palette);

/// \param theme The colors drawn with.
/// \param flags The state of a control.
/// \return The color of its text: gray when it is disabled.
[[nodiscard]] gfx::Color text_color_of(const Theme& theme,
                                       ControlStateFlags flags);

/// \param rect A rectangle.
/// \param from The color at its left side.
/// \param to The color at its right side.
/// \return The paint that gets from the one to the other.
[[nodiscard]] gfx::Paint gradient(const gfx::Rect& rect, const gfx::Color& from,
                                  const gfx::Color& to);

/// What the edges of title bars and menus differ from their own color by, as
/// measured: 80 and 40 of 255.
inline constexpr float lighter = 80.0F / 255;
inline constexpr float darker = -40.0F / 255;

/// How the edges of a box lie. The light comes from above and the left.
enum class Relief : std::uint8_t {
  raised,   ///< Light; dark and black on the other sides: buttons, handles.
  pressed,  ///< Black; light on the other sides: buttons, slots.
  sunk,     ///< Dark and black; light on the other sides: lists, bars.
  field,    ///< Two dark ones; light on the other sides: text fields.
  etched,   ///< A dark and a light one on every side: groups.
  trough,   ///< Black, and one in the color of windows inside: scroll bars.
};

/// Draws the edges of a box: one or two lines on each side. The corners belong
/// to the lines below and at the right.
/// \param canvas The canvas to draw on.
/// \param rect The box; on return the area inside its edges.
/// \param theme The colors drawn with.
/// \param relief How the edges lie.
/// \param borders The sides to draw.
void draw_edge(gfx::Canvas& canvas, gfx::Rect& rect, const Theme& theme,
               Relief relief, BorderFlags borders = ngui::look::all_borders);

/// Draws a box: its color and its edges.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param theme The colors drawn with.
/// \param relief How its edges lie.
/// \param face Its color.
/// \param borders The sides with lines.
void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
              Relief relief, const gfx::Color& face,
              BorderFlags borders = ngui::look::all_borders);

/// Draws the dimple in the middle of a handle.
/// \param canvas The canvas to draw on.
/// \param rect The handle.
/// \param theme The colors drawn with.
void draw_dimple(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const Theme& theme);

/// Draws an outlined triangle that is pressed into its surface.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw, in the middle.
/// \param theme The colors drawn with.
/// \param direction Where it points, up, down or to the right; anything else
/// is drawn as to the right.
/// \param disabled Whether its black line is gray.
/// \param scale How much larger than measured it is.
void draw_triangle(gfx::Canvas& canvas, const gfx::Rect& rect,
                   const Theme& theme, ArrowDirection direction, bool disabled,
                   float scale);

/// \param length A length at the font size of 12 pixels.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param text The text system with the plain font in use.
/// \return How much larger than 12 pixels that font is.
[[nodiscard]] float scale_of(const text::TextSystem& text);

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

}  // namespace windowmakerlook::details
