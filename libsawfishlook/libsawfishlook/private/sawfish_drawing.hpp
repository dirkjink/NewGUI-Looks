// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libsawfishlook/private/sawfish_colors.hpp>
#include <libsawfishlook/private/sawfish_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

namespace sawfishlook::details {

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
/// From the edge of a control to what it shows: its line, that of the focus and
/// two pixels.
inline constexpr float control_inset = 4;
/// From the edge to what is inside a text field: its line and that of the
/// focus.
inline constexpr float field_inset = 2;
/// From the edge to what is inside the line of a list.
inline constexpr float list_inset = 1;
/// From the edge of a drop-down to the bar widgets::MenuField puts into it.
inline constexpr float menu_field_inset = 2;

/// The colors of what is active.
struct Accent {
  gfx::Color color{};
  gfx::Color text{};
};

/// \param palette The palette drawn with.
/// \return The colors to draw with.
[[nodiscard]] Theme theme_of(const Palette& palette);

/// \param palette The palette drawn with.
/// \return The colors of title bars, of what is chosen or on.
[[nodiscard]] Accent accent_of(const Palette& palette);

/// \param palette The palette drawn with.
/// \return The color of the line that shows the focus on windows, silver and
/// fields.
[[nodiscard]] gfx::Color mark_color_of(const Palette& palette);

/// \param theme The colors drawn with.
/// \param flags The state of a control.
/// \return The color of its text on the window: gray when it is disabled.
[[nodiscard]] gfx::Color text_color_of(const Theme& theme,
                                       ControlStateFlags flags);

/// Draws a surface without a line.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param face Its colors.
void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face);

/// Draws a surface in a line.
/// \param canvas The canvas to draw on.
/// \param rect Its place, with the line.
/// \param face Its colors.
/// \param line The color of the line.
/// \param borders The sides with a line.
void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
              const gfx::Color& line,
              BorderFlags borders = ngui::look::all_borders);

/// \param length A length at the font size of 12 pixels.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param text The text system with the plain font in use.
/// \return How much larger than 12 pixels that font is.
[[nodiscard]] float scale_of(const text::TextSystem& text);

/// \param face A surface.
/// \param orientation The direction of what has it, such as a scroll bar.
/// \return The surface across that direction.
[[nodiscard]] Face across(const Face& face, layout::Orientation orientation);

/// Draws an arrow in the middle of \a rect: steps of one pixel.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones are plain triangles
/// that point into the corner.
/// \param color The arrow's color.
/// \param scale How much larger than at the font size of 12 pixels it is.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float scale);

/// Draws microGUI's cross, that of the button that closes, in the middle of
/// \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param color Its color.
/// \param scale How much larger than measured it is.
void draw_cross(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& color, float scale);

}  // namespace sawfishlook::details
