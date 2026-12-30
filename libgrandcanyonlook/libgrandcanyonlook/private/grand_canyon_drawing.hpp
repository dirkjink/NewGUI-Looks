// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libgrandcanyonlook/private/grand_canyon_colors.hpp>
#include <libgrandcanyonlook/private/grand_canyon_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <span>
#include <string_view>

namespace grandcanyonlook::details {

/// The width of the lines.
inline constexpr float line_width = 1;
/// From the edge of a control to what it shows: its line, two pixels and the
/// dots of the focus.
inline constexpr float control_inset = 4;
/// From the edge of a control to the dots of the focus.
inline constexpr float focus_inset = 3;
/// How wide the relief around a text field or a list is.
inline constexpr float relief_width = 2;
/// From the edge to what is inside a text field: its relief and a pixel.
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

/// \param flags The state of a control.
/// \return Whether it shows the keyboard focus.
[[nodiscard]] bool shows_focus(ControlStateFlags flags);

/// Fills \a rect if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param color Its color.
void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color);

/// Fills \a rect if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param paint What with.
void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Paint& paint);

/// Draws a part of the title bar.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param face Its colors.
void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face);

/// Draws what one can press, with round corners; as a disk if it is small and
/// square.
/// \param canvas The canvas to draw on.
/// \param rect Its place, with the line.
/// \param shell Its colors.
/// \param borders The sides it has; it goes on beyond the others.
void draw_shell(gfx::Canvas& canvas, const gfx::Rect& rect, const Shell& shell,
                BorderFlags borders = ngui::look::all_borders);

/// Draws what cannot be pressed now, or the page of tabs: an outline.
/// \param canvas The canvas to draw on.
/// \param rect Its place, with the line.
/// \param theme The colors of windows.
/// \param inside The color inside.
/// \param borders The sides it has; it goes on beyond the others.
void draw_outline(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const Theme& theme, const gfx::Color& inside,
                  BorderFlags borders = ngui::look::all_borders);

/// Draws the lane of a slider or a scroll bar on a window: a shadow at its
/// beginning and a light at its end.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param theme The colors of windows.
/// \param orientation The direction it runs in.
void draw_lane(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
               layout::Orientation orientation);

/// Draws the two lines of a relief.
/// \param canvas The canvas to draw on.
/// \param rect Its place; on return the area inside.
/// \param theme The colors.
/// \param sunken Whether what is inside lies deeper, as in a text field.
/// \param borders The sides to draw.
void draw_relief(gfx::Canvas& canvas, gfx::Rect& rect, const Theme& theme,
                 bool sunken, BorderFlags borders = ngui::look::all_borders);

/// Draws a line of dots, every other pixel all the way around: the focus.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param color The dots' color.
void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color);

/// Draws a line on each side of \a rect in \a borders.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle; on return the area inside the lines.
/// \param color The lines' color.
/// \param borders The sides to draw.
/// \param width How wide the lines are; at most half of \a rect.
void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders = ngui::look::all_borders,
                float width = line_width);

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

/// Draws the larger arrow of the titles of columns.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param up Whether it points up, not down.
/// \param color Its color.
/// \param scale How much larger than at the font size of 12 pixels it is.
void draw_wide_arrow(gfx::Canvas& canvas, const gfx::Rect& rect, bool up,
                     const gfx::Color& color, float scale);

/// \param length A length at the font size of 12 pixels.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param text The text system with the plain font in use.
/// \return The height of a line of that font, whole pixels: Grand Canyon makes
/// its controls as high as their text and a few pixels.
[[nodiscard]] float line_height(const text::TextSystem& text);

/// \param rect A rectangle.
/// \return Whether there is anything to draw in \a rect: it is finite and not
/// empty. Views hand over whatever their layout gave.
[[nodiscard]] bool has_area(const gfx::Rect& rect);

/// \param text The text system with the plain font in use.
/// \return How much larger than 12 pixels that font is.
[[nodiscard]] float scale_of(const text::TextSystem& text);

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

/// Draws an arrow in the middle of \a rect: steps of one pixel.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones are plain triangles
/// that point into the corner.
/// \param color The arrow's color.
/// \param scale How much larger than at the font size of 12 pixels it is.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float scale);

/// Draws a tick, the mark of a check box, in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param color Its color.
/// \param scale How much larger than at the font size of 12 pixels it is.
void draw_tick(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& color, float scale);

/// Draws a star, the mark of a radio button, in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param color Its color.
/// \param scale How much larger than at the font size of 12 pixels it is.
void draw_star(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& color, float scale);

/// Draws the sign of a button beside a number.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param plus Whether it is a plus, not a minus.
/// \param color Its color.
/// \param scale How much larger than at the font size of 12 pixels it is.
void draw_plus_minus(gfx::Canvas& canvas, const gfx::Rect& rect, bool plus,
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

/// Draws a pattern of pixels, scaled to \a rect on whole pixels.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param rows The pattern, one string for each row, all of the same length.
/// \param wanted The character of the pixels to draw.
/// \param color Their color.
void draw_pattern(gfx::Canvas& canvas, const gfx::Rect& rect,
                  std::span<const std::string_view> rows, char wanted,
                  const gfx::Color& color);

}  // namespace grandcanyonlook::details
