// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libgemlook/private/gem_colors.hpp>
#include <libgemlook/private/gem_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>

namespace gemlook::details {

/// The width of the lines.
inline constexpr float line_width = 1;
/// The width of the line around a button, which is thicker than others.
inline constexpr float button_line = 2;
/// The width of the shadow of windows and drop-downs.
inline constexpr float shadow_width = 2;

/// Fills a box and draws its line.
/// \param canvas The canvas to draw on.
/// \param rect The box; on return the area inside the line.
/// \param line The line's color.
/// \param inside The color inside.
/// \param thickness How thick the line is.
/// \param borders The sides with a line.
void draw_box(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& line,
              const gfx::Color& inside, float thickness = line_width,
              BorderFlags borders = ngui::look::all_borders);

/// Draws the shadow of a box, below and at the right of it.
/// \param canvas The canvas to draw on.
/// \param box The box; the shadow lies outside, shadow_width wide.
/// \param color Its color.
void draw_shadow(gfx::Canvas& canvas, const gfx::Rect& box,
                 const gfx::Color& color);

/// Draws a radio button.
/// \param canvas The canvas to draw on.
/// \param rect The square around it.
/// \param line The color of its line.
/// \param inside The color inside.
void draw_round(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& line, const gfx::Color& inside);

/// Fills \a rect with a pattern of dots: every other row has them, which
/// appears here as one color.
/// \param canvas The canvas to draw on.
/// \param rect The area.
/// \param paper What lies between the rows.
/// \param dots The color of the rows with dots, the first of them above.
void draw_pattern(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const gfx::Color& paper, const gfx::Color& dots);

/// Draws the sign of the focus, a line a pixel inside
/// \a rect.
/// \param context What to draw with.
/// \param rect The area inside the control's edge.
/// \param flags Its state: nothing is drawn unless it shows the focus.
/// \param color The line's color.
void draw_focus(DrawContext& context, const gfx::Rect& rect,
                ControlStateFlags flags, const gfx::Color& color);

/// Draws the outline of an arrow with a shaft, the sign of the scroll bars.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw, in the middle; without room for it nothing is
/// drawn.
/// \param direction Where it points: up, down, left or right.
/// \param color Its color.
void draw_outline_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                        ArrowDirection direction, const gfx::Color& color);

/// Fills \a rect if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param color Its color.
void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color);

/// \param length A length in GEM.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param rect A rectangle.
/// \return Whether there is anything to draw in \a rect: it is finite and not
/// empty. Views hand over whatever their layout gave.
[[nodiscard]] bool has_area(const gfx::Rect& rect);

/// \param palette The palette drawn with.
/// \return The two colors of windows and controls, and their mixtures.
[[nodiscard]] Inks inks_of(const Palette& palette);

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
/// \param box The check box.
/// \param color The mark's color.
void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color);

}  // namespace gemlook::details
