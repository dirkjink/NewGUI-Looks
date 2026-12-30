// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liboroboruslook/private/oroborus_colors.hpp>
#include <liboroboruslook/private/oroborus_control_look.hpp>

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

namespace oroboruslook::details {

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

/// The corners of a rectangle that are round.
struct Corners {
  bool left_top = true;
  bool right_top = true;
  bool right_bottom = true;
  bool left_bottom = true;
};

/// \param borders The sides of a control that have a line.
/// \return The corners between two of them.
[[nodiscard]] Corners corners_of(BorderFlags borders);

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

/// Draws a surface without a line.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param face Its colors.
/// \param radius How round its corners are; at most half of its shorter side.
/// \param corners The corners that are round.
void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
               float radius = 0, Corners corners = {});

/// Draws a surface in a line, with round corners.
/// \param canvas The canvas to draw on.
/// \param rect Its place, with the line.
/// \param face Its colors.
/// \param line The color of the line.
/// \param radius How round its corners are; at most half of its shorter side.
/// \param corners The corners that are round.
void draw_round_box(gfx::Canvas& canvas, const gfx::Rect& rect,
                    const Face& face, const gfx::Color& line, float radius,
                    Corners corners = {});

/// Draws a line around a rectangle with round corners.
/// \param canvas The canvas to draw on.
/// \param rect The outer edge of the line.
/// \param color Its color.
/// \param radius How round its corners are; at most half of its shorter side.
/// \param corners The corners that are round.
void draw_round_line(gfx::Canvas& canvas, const gfx::Rect& rect,
                     const gfx::Color& color, float radius,
                     Corners corners = {});

/// Draws a surface in a line.
/// \param canvas The canvas to draw on.
/// \param rect Its place, with the line.
/// \param face Its colors.
/// \param line The color of the line.
/// \param borders The sides with a line.
void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
              const gfx::Color& line,
              BorderFlags borders = ngui::look::all_borders);

/// Draws a round button of a window, without a sign.
/// \param canvas The canvas to draw on.
/// \param rect Its place, with the line.
/// \param face Its colors.
/// \param line The color of the line.
void draw_disk(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
               const gfx::Color& line);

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
/// \return The height of a line of that font, whole pixels: Oroborus makes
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

/// Draws a cross, the mark of what is on, in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param color Its color.
/// \param scale How much larger than at the font size of 12 pixels it is.
void draw_cross(gfx::Canvas& canvas, const gfx::Rect& rect,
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

}  // namespace oroboruslook::details
