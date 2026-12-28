// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libarclook/private/arc_colors.hpp>
#include <libarclook/private/arc_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>
#include <optional>

namespace arclook::details {

/// The width of the theme's borders and separators.
inline constexpr float line_width = 1;
/// The radius of the corners of buttons, fields and tabs.
inline constexpr float corner_radius = 3;

// Colors several controls share (docs/arc-look.md)
inline constexpr Shade border_shade{.light = hex(0xCFD6E6),
                                    .dark = hex(0x2B2E39)};
inline constexpr Shade disabled_line{.light = hex(0xE0E5ED),
                                     .dark = hex(0x303440)};
inline constexpr Shade disabled_text{.light = hex(0xA1A4AB),
                                     .dark = hex(0x7E838F)};
/// The surface of a disabled button.
inline constexpr Shade disabled_fill{.light = hex(0xF8F9FA),
                                     .dark = hex(0x3E4351)};
/// The lines around pages, lists and menus, and between them.
inline constexpr Shade page_line{.light = hex(0xDCDFE3), .dark = hex(0x2B2E39)};
/// The surface of a button at rest and under the mouse, also of a slider's
/// thumb and of a spinner's buttons.
inline constexpr Shade button_fill{.light = hex(0xFBFBFC),
                                   .dark = hex(0x444A58)};
inline constexpr Shade button_hover{.light = hex(0xFFFFFF),
                                    .dark = hex(0x505666)};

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

/// \param palette The palette drawn with.
/// \param color An opaque color.
/// \param opacity What is left of it.
/// \return \a color as something disabled shows it on the window.
[[nodiscard]] gfx::Color faded(const Palette& palette, const gfx::Color& color,
                               float opacity);

/// Draws a surface with the theme's border. Where a side is not in \a borders
/// it continues in what lies beside it.
/// \param canvas The canvas to draw on.
/// \param shape The outline.
/// \param fill The surface.
/// \param line The border.
/// \param borders The sides with a border.
void draw_box(gfx::Canvas& canvas, const gfx::RRect& shape,
              const gfx::Color& fill, const gfx::Color& line,
              BorderFlags borders = ngui::look::all_borders);

/// The radii of a box: \a radius, but square at both ends of a side that is
/// not in \a borders.
/// \param radius The radius of the round corners.
/// \param borders The sides with a border.
/// \return The radii.
[[nodiscard]] gfx::Radii radii_of(float radius, BorderFlags borders);

/// Draws the sign of the keyboard focus, a dashed line.
/// \param canvas The canvas to draw on.
/// \param rect The line's outer edge.
/// \param color The color of the text beside it, which the line has paler.
void draw_focus_line(gfx::Canvas& canvas, const gfx::Rect& rect,
                     const gfx::Color& color);

/// The opacity of the text's color in the sign of the focus.
inline constexpr float focus_opacity = 0.3F;

/// Draws Arc's arrow, a filled triangle, in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's opaque color.
/// \param half Half the length of the arrow's base.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half);

/// The \a half of draw_arrow() in the theme's controls.
inline constexpr float arrow_half = 5.5F;

/// The width and height of a check box and a radio button in the theme, with
/// the pixel of room around its shape.
inline constexpr float mark_size = 16;
/// The radii of a check box and a radio button at that size.
inline constexpr float check_radius = 2;
inline constexpr float radio_radius = 7;

/// The signs in check boxes, radio buttons and switches.
enum class Sign : std::uint8_t {
  check,  ///< The check mark.
  dot,    ///< The disk in a radio button.
  bar,    ///< The line of a check box between on and off.
  cross   ///< The cross of a switch that is off.
};

/// Draws a sign.
/// \param canvas The canvas to draw on.
/// \param box The control's box, mark_size wide in the theme.
/// \param sign What to draw.
/// \param color The sign's opaque color.
void draw_sign(gfx::Canvas& canvas, const gfx::Rect& box, Sign sign,
               const gfx::Color& color);

/// Draws a check box or radio button.
/// \param canvas The canvas to draw on.
/// \param palette The palette drawn with.
/// \param box The control's box, mark_size wide in the theme.
/// \param radius The radius of its corners at that size.
/// \param sign The sign on the accent; std::nullopt for an empty one.
/// \param disabled Whether it is disabled.
void draw_mark_box(gfx::Canvas& canvas, const Palette& palette,
                   const gfx::Rect& box, float radius, std::optional<Sign> sign,
                   bool disabled);

}  // namespace arclook::details
