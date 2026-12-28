// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libathenalook/private/athena_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

namespace athenalook::details {

/// The width of the border of a control.
inline constexpr float line_width = 1;
/// The width of the border of a control the mouse or the focus is on.
inline constexpr float marked_width = 3;
/// From the edge of a control to what it shows: the room for the wide border.
inline constexpr float control_inset = marked_width;

/// The colors a control is drawn with.
struct Inks {
  gfx::Color paper{};  ///< What it is drawn on.
  gfx::Color ink{};    ///< Lines and text.
  gfx::Color gray{};   ///< Ink and paper in turns: disabled lines and thumbs.
  gfx::Color tint{};   ///< A little ink on the paper, below text that keeps its
                       ///< color.
};

/// \param palette The palette drawn with.
/// \return The colors of windows and controls.
[[nodiscard]] Inks inks_of(const Palette& palette);

/// \param palette The palette drawn with.
/// \param flags The state of a control.
/// \return The color of its lines: gray when it is disabled.
[[nodiscard]] gfx::Color line_color(const Palette& palette,
                                    ControlStateFlags flags);

/// \param palette The palette drawn with.
/// \return The accent color: that of the title bars and of a list with the
/// focus.
[[nodiscard]] gfx::Color accent_of(const Palette& palette);

/// \param flags The state of a control.
/// \return Whether it shows the keyboard focus.
[[nodiscard]] bool shows_focus(ControlStateFlags flags);

/// \param flags The state of a control.
/// \return Whether it has the wide border: the mouse or the focus is on it.
[[nodiscard]] bool is_marked(ControlStateFlags flags);

/// Fills \a rect if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param color Its color.
void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color);

/// Draws a line on each side of \a rect in \a borders.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle; on return the area inside the lines.
/// \param color The lines' color.
/// \param borders The sides to draw.
/// \param width How wide the lines are; at most half of \a rect.
void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders = ngui::look::all_borders,
                float width = line_width);

/// \param length A length at the font size of 10 pt.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param text The text system with the plain font in use.
/// \return The height of a line of that font, whole pixels: Athena makes its
/// controls as high as their text and a few pixels.
[[nodiscard]] float line_height(const text::TextSystem& text);

/// \param rect A rectangle.
/// \return Whether there is anything to draw in \a rect: it is finite and not
/// empty. Views hand over whatever their layout gave.
[[nodiscard]] bool has_area(const gfx::Rect& rect);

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

/// Draws a full arrow in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's color.
/// \param side The length of its base; it is half as high.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float side);

/// Draws a check mark.
/// \param canvas The canvas to draw on.
/// \param box The square around it.
/// \param color The mark's color.
void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color);

}  // namespace athenalook::details
