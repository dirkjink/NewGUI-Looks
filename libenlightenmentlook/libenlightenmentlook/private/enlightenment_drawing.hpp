// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libenlightenmentlook/private/enlightenment_colors.hpp>
#include <libenlightenmentlook/private/enlightenment_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>
#include <optional>

namespace enlightenmentlook::details {

/// The width of the theme's lines.
inline constexpr float line_width = 1;
/// How far the surface of a button lies inside its rectangle: the room for the
/// shadow and the brackets of the focus.
inline constexpr float edge_room = 4;
/// The room for the shadow around the surface of a group, and what is left free
/// inside it.
inline constexpr float group_room = 6;
inline constexpr float group_padding = 4;
/// The thickness of the brackets of the keyboard focus, and around small
/// signs.
inline constexpr float bracket_line = 4;
inline constexpr float bracket_line_small = 2;
/// The line at the bottom of a text field with the keyboard focus.
inline constexpr float field_line = 3;

// Colors several controls share (docs/enlightenment-look.md)
inline constexpr Shade disabled_text{.light = hex(0xB8B8B8),
                                     .dark = hex(0x505050)};
/// Lines between the parts of a page.
inline constexpr Shade page_line{.light = hex(0xB8B8B8), .dark = hex(0x505050)};
/// Troughs, check boxes and text fields that are disabled.
inline constexpr Shade disabled_field{.light = hex(0xD0D0D0),
                                      .dark = hex(0x383838)};
/// What lies below a sign the mouse holds, and the selected tab.
inline constexpr Shade held_field{.light = hex(0xABABAB),
                                  .dark = hex(0x202020)};

/// Draws a surface with square corners, as all of the theme's are.
/// \param canvas The canvas to draw on.
/// \param rect The surface.
/// \param color Its color.
void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& color);

/// Draws a shadow and the surface that throws it.
/// \param canvas The canvas to draw on.
/// \param shape The surface.
/// \param color Its color.
/// \param shadow Its shadow.
/// \param room Where the shadow ends.
void draw_raised(gfx::Canvas& canvas, const gfx::RRect& shape,
                 const gfx::Color& color, const Shadow& shadow,
                 const gfx::Rect& room);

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

/// Draws a line on each side of \a rect in \a borders.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle; on return the area inside the lines.
/// \param color The lines' color.
/// \param borders The sides to draw.
void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders);

/// \param flags The state of a control.
/// \return Whether it shows the keyboard focus.
[[nodiscard]] bool shows_focus(ControlStateFlags flags);

/// Draws the brackets of the keyboard focus: a line at the top and at the
/// bottom, whose ends are bent towards each other.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the lines lie inside.
/// \param color The brackets' color.
/// \param line The thickness of the lines; the bent ends are twice as long.
void draw_brackets(gfx::Canvas& canvas, const gfx::Rect& rect,
                   const gfx::Color& color, float line);

/// Draws Enlightenment's arrow, an open angle, in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's opaque color.
/// \param half Half the distance between the arrow's ends.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half);

/// The \a half of draw_arrow() in the theme's controls.
inline constexpr float arrow_half = 4;

/// The width and height of a check box and a radio button in the theme.
inline constexpr float mark_size = 13;

/// Draws the theme's check mark.
/// \param canvas The canvas to draw on.
/// \param box The square of a check box.
/// \param color The mark's opaque color.
void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color);

}  // namespace enlightenmentlook::details
