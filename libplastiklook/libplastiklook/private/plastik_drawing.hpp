// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libplastiklook/private/plastik_colors.hpp>
#include <libplastiklook/private/plastik_control_look.hpp>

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

namespace plastiklook::details {

/// The width of the lines.
inline constexpr float line_width = 1;
/// The width of a check box, which its check mark is drawn for.
inline constexpr float check_box_size = 13;

/// How round the corners of controls are.
inline constexpr float corner_radius = 2.5F;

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
/// \param line The line's color.
/// \param inside What it is filled with.
/// \param borders The sides with a line.
/// \param radius How round its corners are.
void draw_box(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& line,
              const gfx::Paint& inside,
              BorderFlags borders = ngui::look::all_borders,
              float radius = corner_radius);

/// Draws a control's surface.
/// \param canvas The canvas to draw on.
/// \param rect The area inside the control's line.
/// \param bevel The surface.
/// \param borders The sides the control has a line at.
/// \param side Where the gradient begins, at the top or at the left.
/// \param radius How round the area's corners are.
void draw_bevel(gfx::Canvas& canvas, const gfx::Rect& rect, const Bevel& bevel,
                BorderFlags borders = ngui::look::all_borders,
                Border side = Border::top,
                float radius = corner_radius - line_width);

/// Draws a control's line and surface.
/// \param canvas The canvas to draw on.
/// \param rect The control; on return the area inside the line.
/// \param line The line's color.
/// \param bevel The surface.
/// \param borders The sides with a line.
/// \param side Where the gradient begins, at the top or at the left.
/// \param radius How round the control's corners are.
void draw_surface(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& line,
                  const Bevel& bevel,
                  BorderFlags borders = ngui::look::all_borders,
                  Border side = Border::top, float radius = corner_radius);

/// Draws the second line of what is under the mouse, inside the first.
/// \param canvas The canvas to draw on.
/// \param rect The area inside the control's line.
/// \param theme The colors drawn with.
/// \param borders The sides to draw at.
void draw_glow(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
               BorderFlags borders);

/// Draws the line inside the one of a field, a list or a page: one color above
/// and at the left, another below and at the right.
/// \param canvas The canvas to draw on.
/// \param rect The area inside the outer line; on return inside this one.
/// \param above The color above and at the left.
/// \param below The color below and at the right.
/// \param borders The sides to draw.
void draw_inner_lines(gfx::Canvas& canvas, gfx::Rect& rect,
                      const gfx::Color& above, const gfx::Color& below,
                      BorderFlags borders = ngui::look::all_borders);

/// Draws the sign of the focus: every other pixel along the inside of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect The area.
/// \param color The dots' color.
void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color);

/// Draws one of the dots by which one takes hold of something: 2 x 2 pixels,
/// the last of which is light.
/// \param canvas The canvas to draw on.
/// \param at Its upper left corner.
/// \param color The color of what it lies on.
void draw_dot(gfx::Canvas& canvas, const gfx::Point& at,
              const gfx::Color& color);

/// \param length A length in Plastik.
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

/// Draws an arrow in the middle of \a rect, twice as wide as deep.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's color.
/// \param depth Its height from base to tip.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float depth);

/// Draws the check mark, a cross.
/// \param canvas The canvas to draw on.
/// \param origin The upper left corner of a box, check_box_size units wide,
/// in whose middle the mark stands.
/// \param unit The size of a unit.
/// \param color The mark's color.
void draw_check(gfx::Canvas& canvas, const gfx::Point& origin, float unit,
                const gfx::Color& color);

}  // namespace plastiklook::details
