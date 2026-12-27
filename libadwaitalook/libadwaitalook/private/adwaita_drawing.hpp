// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libadwaitalook/private/adwaita_colors.hpp>
#include <libadwaitalook/private/adwaita_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

namespace adwaitalook::details {

/// The width of the theme's borders and separators.
inline constexpr float line_width = 1;
/// The width of the focus ring: inside a control's edge, or around it with a
/// gap where the control is filled with the accent.
inline constexpr float focus_width = 2;
/// The gap between such a control and the ring around it.
inline constexpr float focus_gap = 1;
/// The side of the theme's symbolic icons at its own font size.
inline constexpr float icon_size = 16;

// Colors several controls share (docs/adwaita-look.md)
inline constexpr Ink border_shade{0.15F};
inline constexpr Ink disabled_fill{0.05F};
inline constexpr Ink disabled_text{0.5F};
inline constexpr Ink trough{0.15F};

/// \param length A length at the theme's font size.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param rect A rectangle.
/// \return Whether there is anything to draw in \a rect: it is finite and not
/// empty. Views hand over whatever their layout gave.
[[nodiscard]] bool has_area(const gfx::Rect& rect);

/// \param palette The palette drawn with.
/// \return The accent color.
[[nodiscard]] gfx::Color accent_of(const Palette& palette);

/// \param palette The palette drawn with.
/// \return The color of the focus ring, translucent.
[[nodiscard]] gfx::Color focus_color(const Palette& palette);

/// \param rect A rectangle.
/// \return \a rect rounded by half its smaller side.
[[nodiscard]] gfx::RRect capsule_of(const gfx::Rect& rect);

/// \param rect A rectangle.
/// \param thickness How thick the band is, at most as \a rect.
/// \param orientation The direction the band runs in.
/// \return A band in the middle of \a rect, from end to end.
[[nodiscard]] gfx::Rect band_of(const gfx::Rect& rect, float thickness,
                                layout::Orientation orientation);

/// \param rect A rectangle.
/// \param side The side of the square, at most as \a rect has room for.
/// \return A square in the middle of \a rect.
[[nodiscard]] gfx::Rect square_in(const gfx::Rect& rect, float side);

/// \param rect A rectangle.
/// \param by How far to move the sides in \a borders inwards.
/// \param borders The sides to move.
/// \return The smaller rectangle.
[[nodiscard]] gfx::Rect inset_sides(const gfx::Rect& rect, float by,
                                    BorderFlags borders);

/// \param radii The radii of a rounded rectangle.
/// \param by How far inside it the wanted one lies.
/// \return The radii there; a square corner stays square.
[[nodiscard]] gfx::Radii inner_radii(const gfx::Radii& radii, float by);

/// Draws a line on each side of \a rect in \a borders.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle; on return the area inside the lines.
/// \param color The lines' color.
/// \param borders The sides to draw.
void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders);

/// Draws the arrow of Adwaita's icons, an open angle with round ends, in the
/// middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the icon is at most \a icon large.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's color.
/// \param icon The side of the icon the arrow is a part of.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color,
                float icon = icon_size);

/// Draws Adwaita's check mark.
/// \param canvas The canvas to draw on.
/// \param box The square of the check box, or of an icon as large.
/// \param color The mark's color.
void draw_check_mark(gfx::Canvas& canvas, const gfx::Rect& box,
                     const gfx::Color& color);

}  // namespace adwaitalook::details
