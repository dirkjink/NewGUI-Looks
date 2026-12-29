// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libqtcurvelook/private/qtcurve_colors.hpp>
#include <libqtcurvelook/private/qtcurve_control_look.hpp>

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

#include <cstdint>

namespace qtcurvelook::details {

/// The width of the lines.
inline constexpr float line_width = 1;
/// The room around a control: its shadow, or the glow of the focus.
inline constexpr float around = line_width;
/// The room and the line inside it.
inline constexpr float control_edge = around + line_width;
/// The width of a check box with that room.
inline constexpr float check_box_size = 17;
/// How round the corners of controls are.
inline constexpr float corner_radius = 5;

/// \param rect The area the surface has.
/// \param face Its colors.
/// \param side The side it starts at, the upper or the left one.
/// \return The paint of its gradient.
[[nodiscard]] gfx::Paint face_paint(const gfx::Rect& rect, const Face& face,
                                    Border side = Border::top);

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

/// Draws a box with its lines.
/// \param canvas The canvas to draw on.
/// \param rect The box; on return the area inside the line.
/// \param skin Its colors.
/// \param side The side its gradient starts at.
/// \param borders The sides with a line.
/// \param radius How round its corners are.
void draw_box(gfx::Canvas& canvas, gfx::Rect& rect, const Skin& skin,
              Border side = Border::top,
              BorderFlags borders = ngui::look::all_borders,
              float radius = corner_radius);

/// What lies around a box.
enum class Relief : std::uint8_t {
  raised,  ///< A shadow at the right and below.
  sunk,    ///< A shadow at the left and above, a light at the other two sides.
  glowing  ///< The accent all around.
};

/// Draws what lies around a box.
/// \param canvas The canvas to draw on, before the box.
/// \param rect The box.
/// \param theme The colors drawn with.
/// \param relief What to draw.
/// \param borders The sides the box has a line at.
/// \param radius How round the box is.
void draw_relief(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                 Relief relief, BorderFlags borders = ngui::look::all_borders,
                 float radius = corner_radius);

/// Draws the edge of a hollow with a flat floor, such as a text field.
/// \param canvas The canvas to draw on.
/// \param rect The hollow; on return the area inside its line.
/// \param theme The colors drawn with.
/// \param floor The color of its floor.
/// \param borders The sides with a line.
/// \param radius How round its corners are.
void draw_hollow(gfx::Canvas& canvas, gfx::Rect& rect, const Theme& theme,
                 const gfx::Color& floor,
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

/// \param length A length in QtCurve.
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

/// Fills a line that is strongest in its middle and fades towards its ends.
/// \param canvas The canvas to draw on.
/// \param rect The line, which runs along the longer side.
/// \param color Its color in the middle.
void draw_fading_line(gfx::Canvas& canvas, const gfx::Rect& rect,
                      const gfx::Color& color);

/// \param flags The state of a control.
/// \return Whether it shows the keyboard focus.
[[nodiscard]] bool shows_focus(ControlStateFlags flags);

/// Draws an arrow, an angle of two thick lines, in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point aside.
/// \param color The arrow's color.
/// \param unit The size of a unit; the arrow is 7 wide and 5 high.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color,
                float unit = 1);

/// Draws the check mark into a box of 15 x 15 units.
/// \param canvas The canvas to draw on.
/// \param box The box.
/// \param color The mark's color.
void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color);

/// Draws the three lines on a thumb by which one takes hold of it.
/// \param canvas The canvas to draw on.
/// \param rect The thumb.
/// \param color The lines' color.
/// \param orientation The direction it moves in; the lines lie across it.
void draw_grip(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& color, layout::Orientation orientation);

}  // namespace qtcurvelook::details
