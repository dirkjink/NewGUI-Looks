// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libsyllablelook/private/syllable_colors.hpp>
#include <libsyllablelook/private/syllable_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <span>
#include <string_view>

namespace syllablelook::details {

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

/// \param flags The state of a control.
/// \return Whether it shows the keyboard focus.
[[nodiscard]] bool shows_focus(ControlStateFlags flags);

/// Fills \a rect if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param color Its color.
void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color);

/// Draws a line around \a rect, of two colors.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle; on return the area inside the line.
/// \param first The color above and at the left.
/// \param last That below and at the right, with both corners between the two.
/// \param borders The sides to draw.
void draw_halves(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& first,
                 const gfx::Color& last,
                 BorderFlags borders = ngui::look::all_borders);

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
void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
               BorderFlags borders = ngui::look::all_borders);

/// Draws a surface with a single line, light above and at the left, as menus
/// and the buttons of scroll bars have it.
/// \param canvas The canvas to draw on.
/// \param rect Its place, with the line.
/// \param theme The colors drawn with.
/// \param inside The color of the surface.
/// \param held Whether the light and the dark half change places.
void draw_plate(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                const gfx::Color& inside, bool held = false);

/// Draws a groove: a dark line and a light one beside it.
/// \param canvas The canvas to draw on.
/// \param rect Its place; on return the area inside it.
/// \param theme The colors drawn with.
/// \param borders The sides to draw.
void draw_groove(gfx::Canvas& canvas, gfx::Rect& rect, const Theme& theme,
                 BorderFlags borders = ngui::look::all_borders);

/// Draws the green line that shows the keyboard focus.
/// \param canvas The canvas to draw on.
/// \param rect Its place; on return the area inside it.
/// \param borders The sides to draw.
void draw_focus(gfx::Canvas& canvas, gfx::Rect& rect,
                BorderFlags borders = ngui::look::all_borders);

/// Draws a line on each side of \a rect in \a borders.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle; on return the area inside the lines.
/// \param color The lines' color.
/// \param borders The sides to draw.
/// \param width How wide the lines are; at most half of \a rect.
void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders = ngui::look::all_borders,
                float width = line_width);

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
/// \return The height of a line of that font, whole pixels: Syllable makes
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

/// Draws an arrow as draw_arrow() does; on something disabled it is gray and
/// has a light copy below and to the right of it.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param direction Where the arrow points.
/// \param theme The colors drawn with.
/// \param disabled Whether it stands on something disabled.
/// \param scale How much larger than at the font size of 12 pixels it is.
/// \param rows How many rows it has at that size.
void draw_button_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                       ArrowDirection direction, const Theme& theme,
                       bool disabled, float scale, int rows = 4);

/// Draws the three notches on the handle of a scroll bar, in its middle.
/// \param canvas The canvas to draw on.
/// \param rect The handle.
/// \param theme The colors drawn with.
/// \param upright Whether they lie one below the other.
void draw_grips(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                bool upright);

/// Draws the cross of a check box that is on, in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect The area inside the lines of the box.
/// \param theme The colors drawn with.
/// \param disabled Whether the box is disabled.
/// \param small Whether there is less room, because of the line of the focus.
/// \param scale How much larger than at the font size of 12 pixels it is.
void draw_cross(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                bool disabled, bool small, float scale);

/// Draws the tick of an item of a menu, in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param color Its color.
/// \param scale How much larger than at the font size of 12 pixels it is.
void draw_tick(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& color, float scale);

/// Draws the box with a minus or a plus that closes and opens a row of a list.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param expanded Whether the rows below are shown.
/// \param color Its color.
/// \param scale How much larger than at the font size of 12 pixels it is.
void draw_latch(gfx::Canvas& canvas, const gfx::Rect& rect, bool expanded,
                const gfx::Color& color, float scale);

/// Draws a pattern of pixels, scaled to \a rect on whole pixels.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param rows The pattern, one string for each row, all of the same length.
/// \param wanted The character of the pixels to draw.
/// \param color Their color.
void draw_pattern(gfx::Canvas& canvas, const gfx::Rect& rect,
                  std::span<const std::string_view> rows, char wanted,
                  const gfx::Color& color);

}  // namespace syllablelook::details
