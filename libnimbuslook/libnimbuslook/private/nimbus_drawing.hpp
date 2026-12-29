// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libnimbuslook/private/nimbus_colors.hpp>
#include <libnimbuslook/private/nimbus_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

namespace nimbuslook::details {

/// The width of the lines.
inline constexpr float line_width = 1;
/// The room around a control in which the ring of the focus lies.
inline constexpr float focus_room = 2;
/// The room and the line inside it.
inline constexpr float control_edge = focus_room + line_width;
/// The width of a check box with that room.
inline constexpr float check_box_size = 18;
/// How round the corners of controls are.
inline constexpr float corner_radius = 4;

/// \param rect The area the surface has.
/// \param face Its colors.
/// \param side The side it starts at, the upper or the left one.
/// \return The paint of its gradient.
[[nodiscard]] gfx::Paint face_paint(const gfx::Rect& rect, const Face& face,
                                    Border side = Border::top);

/// \param rect The area.
/// \param edge The colors above and below.
/// \return The paint of the gradient between them.
[[nodiscard]] gfx::Paint edge_paint(const gfx::Rect& rect, const Edge& edge);

/// Fills \a rect if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param paint Its color or gradient.
void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Paint& paint);

/// Fills \a rect if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param color Its color.
void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color);

/// \param borders The sides with a line.
/// \param radius How round the corners are.
/// \return The radii: a corner is round if both of its sides have a line.
[[nodiscard]] gfx::Radii radii_of(BorderFlags borders,
                                  float radius = corner_radius);

/// Fills a box with round corners if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The box.
/// \param radii The radii of its corners.
/// \param paint Its color or gradient.
void fill_round(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Radii& radii, const gfx::Paint& paint);

/// Fills a box with round corners and draws its line.
/// \param canvas The canvas to draw on.
/// \param rect The box; on return the area inside the line.
/// \param line The line's color or gradient.
/// \param inside What it is filled with.
/// \param borders The sides with a line.
/// \param radius How round its corners are.
void draw_box(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Paint& line,
              const gfx::Paint& inside,
              BorderFlags borders = ngui::look::all_borders,
              float radius = corner_radius);

/// Draws a surface with its line.
/// \param canvas The canvas to draw on.
/// \param rect The surface; on return the area inside the line.
/// \param skin Its colors.
/// \param borders The sides with a line.
/// \param radius How round its corners are.
void draw_surface(gfx::Canvas& canvas, gfx::Rect& rect, const Skin& skin,
                  BorderFlags borders = ngui::look::all_borders,
                  float radius = corner_radius);

/// Draws a line on the inside of a box.
/// \param canvas The canvas to draw on.
/// \param rect The box.
/// \param color The line's color.
/// \param borders The sides the box has a line at.
/// \param radius How round the line's corners are.
void draw_ring(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& color,
               BorderFlags borders = ngui::look::all_borders,
               float radius = corner_radius);

/// Draws the sign of the focus outside a box: a ring and a fainter one.
/// \param canvas The canvas to draw on.
/// \param rect The box.
/// \param theme The colors drawn with.
/// \param borders The sides the box has a line at.
/// \param radius How round the box is.
void draw_focus(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                BorderFlags borders = ngui::look::all_borders,
                float radius = corner_radius);

/// Draws what lies below a box: a shadow, or a light below one that is down.
/// \param canvas The canvas to draw on, before the box.
/// \param rect The box.
/// \param theme The colors drawn with.
/// \param down Whether the box is pressed or on.
/// \param radius How round the box is.
void draw_below(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                bool down, float radius = corner_radius);

/// \param length A length in Nimbus.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param rect A rectangle.
/// \return Whether there is anything to draw in \a rect: it is finite and not
/// empty. Views hand over whatever their layout gave.
[[nodiscard]] bool has_area(const gfx::Rect& rect);

/// \param palette The palette drawn with.
/// \return The colors of windows and controls.
[[nodiscard]] Theme theme_of(const Palette& palette);

/// \param rect A rectangle.
/// \param thickness How thick the band is, at most as \a rect.
/// \param orientation The direction the band runs in.
/// \return A band in the middle of \a rect, from end to end.
[[nodiscard]] gfx::Rect band_of(const gfx::Rect& rect, float thickness,
                                layout::Orientation orientation);

/// \param rect A rectangle.
/// \param size The size of the box, at most as \a rect has room for.
/// \param whole Whether it begins on whole pixels.
/// \return A box in the middle of \a rect.
[[nodiscard]] gfx::Rect box_in(const gfx::Rect& rect, gfx::Size size,
                               bool whole = true);

/// \param rect A rectangle.
/// \param by How far to move the sides in \a borders inwards.
/// \param borders The sides to move.
/// \return The smaller rectangle.
[[nodiscard]] gfx::Rect inset_sides(const gfx::Rect& rect, float by,
                                    BorderFlags borders);

/// Draws a line on each side of \a rect in \a borders.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle; on return the area inside the lines.
/// \param color The lines' color.
/// \param borders The sides to draw.
/// \param thickness How thick they are.
void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders = ngui::look::all_borders,
                float thickness = line_width);

/// \param flags The state of a control.
/// \return Whether it shows the keyboard focus.
[[nodiscard]] bool shows_focus(ControlStateFlags flags);

/// Draws an arrow in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's color.
/// \param size The length of its base, and its height from there to the tip.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color,
                gfx::Size size);

/// Draws the check mark, 9 units wide and 10 high.
/// \param canvas The canvas to draw on.
/// \param origin The upper left corner of its area.
/// \param unit The size of a unit.
/// \param color The mark's color.
void draw_check(gfx::Canvas& canvas, const gfx::Point& origin, float unit,
                const gfx::Color& color);

}  // namespace nimbuslook::details
