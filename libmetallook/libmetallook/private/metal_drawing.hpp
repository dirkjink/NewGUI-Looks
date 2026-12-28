// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libmetallook/private/metal_colors.hpp>
#include <libmetallook/private/metal_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

namespace metallook::details {

/// The width of the lines.
inline constexpr float line_width = 1;
/// The width of a check box, which its check mark is drawn for.
inline constexpr float check_box_size = 13;

/// The left and the upper side: where the light comes from.
inline constexpr BorderFlags lit_borders =
    BorderFlags(Border::left) | Border::top;
/// The other two.
inline constexpr BorderFlags far_borders =
    BorderFlags(Border::right) | Border::bottom;

/// The colors of a surface from its start to its end. It grows lighter up to
/// about three tenths of the way and then falls off.
struct Face {
  gfx::Color start{};      ///< At the start.
  gfx::Color light{};      ///< At the lightest place.
  gfx::Color middle{};     ///< Where it falls off more slowly.
  gfx::Color end{};        ///< At the end.
  float light_at = 0.3F;   ///< Where \a light is, 0 to 1.
  float middle_at = 0.6F;  ///< Where \a middle is, \a light_at to 1.
};

/// \param theme The colors drawn with.
/// \param length How long the surface is from its start to its end.
/// \return The surface of buttons, check boxes and thumbs. Metal puts its
/// lightest place on a whole pixel.
[[nodiscard]] Face face_of(const Theme& theme, float length);

/// \param theme The colors drawn with.
/// \return The surface of a slider's thumb, which stays light for longer.
[[nodiscard]] Face thumb_face_of(const Theme& theme);

/// \param rect The area the surface has.
/// \param face Its colors.
/// \param side The side it starts at.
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

/// Fills a box and draws its line.
/// \param canvas The canvas to draw on.
/// \param rect The box; on return the area inside the line.
/// \param line The line's color.
/// \param inside The color inside.
/// \param borders The sides with a line.
void draw_box(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& line,
              const gfx::Color& inside,
              BorderFlags borders = ngui::look::all_borders);

/// Draws a radio button.
/// \param canvas The canvas to draw on.
/// \param rect The square around it.
/// \param line The color of its line.
/// \param inside What it is filled with.
void draw_round(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& line, const gfx::Paint& inside);

/// Draws the rows of small bumps with which Metal shows what one can move. Of
/// an area larger than any screen it leaves out the rest.
/// \param canvas The canvas to draw on.
/// \param rect The area, on whole pixels.
/// \param light The color of their light side.
/// \param dark The color of their dark side.
void draw_bumps(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& light, const gfx::Color& dark);

/// \param length A length in Metal.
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
/// \return A box in the middle of \a rect, on whole pixels.
[[nodiscard]] gfx::Rect box_in(const gfx::Rect& rect, gfx::Size size);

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

/// Draws an arrow in the middle of \a rect, in steps of whole pixels.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's color.
/// \param depth Its height from base to tip.
/// \param tip How wide its tip is; the base is wider by twice the depth less
/// one.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float depth,
                float tip = 1);

/// Draws the check mark.
/// \param canvas The canvas to draw on.
/// \param origin The upper left corner of a box, check_box_size units wide,
/// in whose middle the mark stands.
/// \param unit The size of a unit.
/// \param color The mark's color.
void draw_check(gfx::Canvas& canvas, const gfx::Point& origin, float unit,
                const gfx::Color& color);

}  // namespace metallook::details
