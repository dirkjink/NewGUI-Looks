// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libukuilook/private/ukui_colors.hpp>
#include <libukuilook/private/ukui_control_look.hpp>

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

namespace ukuilook::details {

/// The width of the theme's lines.
inline constexpr float line_width = 1;
/// The radius of the corners of buttons, fields, groups and selections.
inline constexpr float corner_radius = 6;
/// The ring of a text field with the keyboard focus, at the inside of its edge.
inline constexpr float focus_inset = 2;

// Colors several controls share (docs/ukui-look.md)
inline constexpr Shade disabled_text{.light = hex(0x969696),
                                     .dark = hex(0x767676)};
/// The lines around lists and between the parts of a page.
inline constexpr Shade page_line{.light = hex(0xE6E6E6), .dark = hex(0x414141)};

/// Draws a surface.
/// \param canvas The canvas to draw on.
/// \param shape The surface's outline.
/// \param color Its color.
void draw_face(gfx::Canvas& canvas, const gfx::RRect& shape,
               const gfx::Color& color);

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
/// \param color The accent or a tone of it.
/// \return The color of what is disabled, as it looks on the window.
[[nodiscard]] gfx::Color faded(const Palette& palette, const gfx::Color& color);

/// \param palette The palette drawn with.
/// \param surface The accent, or a tone of it, below the sign.
/// \param disabled Whether what has the sign is disabled.
/// \return The color of text and signs on \a surface.
[[nodiscard]] gfx::Color sign_on(const Palette& palette,
                                 const gfx::Color& surface, bool disabled);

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

/// \param flags The state of a control.
/// \return Whether it shows the keyboard focus.
[[nodiscard]] bool shows_focus(ControlStateFlags flags);

/// The radii of a box: \a radius, but square at both ends of a side that is
/// not in \a borders.
/// \param radius The radius of the round corners.
/// \param borders The sides with a border.
/// \return The radii.
[[nodiscard]] gfx::Radii radii_of(float radius, BorderFlags borders);

/// Draws a surface with the ring of the keyboard focus at the inside of its
/// edge.
/// \param canvas The canvas to draw on.
/// \param shape The outline.
/// \param ring The ring's color.
/// \param face The surface's color; std::nullopt for none.
void draw_focused(gfx::Canvas& canvas, const gfx::RRect& shape,
                  const gfx::Color& ring,
                  const std::optional<gfx::Color>& face);

/// Draws UKUI's arrow, an open angle, in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's opaque color.
/// \param half Half the distance between the arrow's ends.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half);

/// The \a half of draw_arrow() in the theme's controls.
inline constexpr float arrow_half = 4.5F;

/// The width and height of a check box and a radio button in the theme.
inline constexpr float mark_size = 16;

/// Draws the theme's check mark.
/// \param canvas The canvas to draw on.
/// \param box The square of a check box.
/// \param color The mark's opaque color.
void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color);

}  // namespace ukuilook::details
