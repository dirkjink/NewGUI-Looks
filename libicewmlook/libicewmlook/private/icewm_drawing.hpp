// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libicewmlook/private/icewm_colors.hpp>
#include <libicewmlook/private/icewm_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>

namespace icewmlook::details {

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
inline constexpr float focus_inset = 2;
/// From the edge to what is inside the line of text fields.
inline constexpr float field_inset = 1;
/// From the edge to what is inside the line of lists and the one beside it.
inline constexpr float list_inset = 2;
/// From the edge of a drop-down to the bar widgets::MenuField puts into it.
inline constexpr float menu_field_inset = 2;

/// The outer line of buttons, handles and windows, also in dark colors.
inline constexpr gfx::Color line_color = hex(0x000000);

/// \param theme The colors drawn with.
/// \param title The color a title bar ends in at its lower edge.
/// \return The color it begins with at its upper edge.
[[nodiscard]] gfx::Color title_top_of(const Theme& theme,
                                      const gfx::Color& title);

/// \param theme The colors drawn with.
/// \param title The color a title bar ends in.
/// \return The color of the title and of the signs of the buttons.
[[nodiscard]] gfx::Color title_text_of(const Theme& theme,
                                       const gfx::Color& title);

/// \param palette The palette drawn with.
/// \return The colors to draw with.
[[nodiscard]] Theme theme_of(const Palette& palette);

/// \param theme The colors drawn with.
/// \param flags The state of a control.
/// \return The color of its text: gray when it is disabled.
[[nodiscard]] gfx::Color text_color_of(const Theme& theme,
                                       ControlStateFlags flags);

/// How the edges of a box lie. The light comes from above and the left.
enum class Relief : std::uint8_t {
  raised,  ///< Light above and at the left, dark on the other sides.
  sunk,    ///< Dark above and at the left, light on the other sides.

};

/// Draws a box: its color and the line around it.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param surface Its colors.
/// \param relief How its edges lie.
/// \param borders The sides with lines.
void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect,
              const Surface& surface, Relief relief = Relief::raised,
              BorderFlags borders = ngui::look::all_borders);

/// Draws a line on each side of \a rect in \a borders: in one color above and
/// at the left, in another below and at the right. The two corners in which the
/// colors meet stay as they are.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param upper The color above and at the left.
/// \param lower The color below and at the right.
/// \param borders The sides to draw.
void draw_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& upper, const gfx::Color& lower,
               BorderFlags borders = ngui::look::all_borders);

/// Draws the edges of a button or a handle: a light line above and at the left,
/// a black and a dark one on the other sides; pressed, the black and the dark
/// one above and at the left and the light one on the other sides.
/// \param canvas The canvas to draw on.
/// \param rect The button.
/// \param surface Its colors.
/// \param pressed Whether it is pressed.
/// \param borders The sides to draw.
void draw_button_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
                      const Surface& surface, bool pressed,
                      BorderFlags borders = ngui::look::all_borders);

/// Draws a button: its color and draw_button_edge().
/// \param canvas The canvas to draw on.
/// \param rect The button.
/// \param surface Its colors.
/// \param pressed Whether it is pressed.
/// \param borders The sides to draw.
void draw_button_box(gfx::Canvas& canvas, const gfx::Rect& rect,
                     const Surface& surface, bool pressed = false,
                     BorderFlags borders = ngui::look::all_borders);

/// Draws a rule: a dark line and a light one inside it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle; on return the area inside both.
/// \param surface The colors.
/// \param borders The sides to draw.
void draw_rule(gfx::Canvas& canvas, gfx::Rect& rect, const Surface& surface,
               BorderFlags borders);

/// Draws the grip in the middle of a handle: six dark lines across it, each
/// with a light one beside it.
/// \param canvas The canvas to draw on.
/// \param rect The handle.
/// \param surface Its colors.
/// \param orientation The direction the handle moves in.
void draw_grip(gfx::Canvas& canvas, const gfx::Rect& rect,
               const Surface& surface, layout::Orientation orientation);

/// How wide a scroll bar is.
inline constexpr float scroll_bar_size = 16;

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

}  // namespace icewmlook::details
