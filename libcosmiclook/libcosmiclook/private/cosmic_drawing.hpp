// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libcosmiclook/private/cosmic_colors.hpp>
#include <libcosmiclook/private/cosmic_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

namespace cosmiclook::details {

/// The width of the theme's dividers and thin borders.
inline constexpr float line_width = 1;
/// The radius of cards, menus, text fields, tabs and windows.
inline constexpr float corner_radius = 8;
/// The line of the keyboard focus lies this far outside a control.
inline constexpr float focus_distance = 2;
/// The room that line needs on every side.
inline constexpr float focus_room = focus_distance + line_width;

// Colors several controls share (docs/cosmic-look.md). The translucent ones lie
// on the window or on a card.
inline constexpr Shade divider_shade{.light = hex(0xB0B0B0),
                                     .dark = hex(0x444444)};
/// The border of menus and text fields.
inline constexpr Shade border_shade{.light = hex(0x272727, 0.2F),
                                    .dark = hex(0xC0C0C0, 0.2F)};
inline constexpr Shade disabled_text{.light = hex(0x838383),
                                     .dark = hex(0x8B8B8B)};
/// The surface of a flat button under the mouse.
inline constexpr Shade hover_veil{.light = hex(0x636363, 0.2F),
                                  .dark = hex(0x636363, 0.2F)};
/// What lies over a pressed flat button or accent.
inline constexpr Shade pressed_veil{.light = hex(0xBEBEBE, 0.5F),
                                    .dark = hex(0x161616, 0.5F)};
/// The opacity of a disabled control in the accent.
inline constexpr float disabled_opacity = 0.5F;

/// \param shade A translucent color.
/// \param palette The palette drawn with.
/// \return What one sees of it on the panel, an opaque color.
[[nodiscard]] gfx::Color on_panel(const Shade& shade, const Palette& palette);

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
/// \return The color of text in the accent (readable_accent()).
[[nodiscard]] gfx::Color accent_text(const Palette& palette);

/// \param palette The palette drawn with.
/// \param flags The state of a control filled with the accent: hover, clicked,
/// activated as clicked, disabled.
/// \return Its color.
[[nodiscard]] gfx::Color accent_surface(const Palette& palette,
                                        ControlStateFlags flags);

/// \param palette The palette drawn with.
/// \return The color of text on the accent.
[[nodiscard]] gfx::Color text_on_accent(const Palette& palette);

/// \param palette The palette drawn with.
/// \return The color of a mark on the accent.
[[nodiscard]] gfx::Color mark_on_accent(const Palette& palette);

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

/// The radii of a box: \a radius, but square at both ends of a side that is
/// not in \a borders.
/// \param radius The radius of the round corners.
/// \param borders The sides with a border.
/// \return The radii.
[[nodiscard]] gfx::Radii radii_of(float radius, BorderFlags borders);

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

/// Draws a surface with a border. Where a side is not in \a borders it
/// continues in what lies beside it.
/// \param canvas The canvas to draw on.
/// \param shape The outline.
/// \param fill The surface's opaque color.
/// \param line The border's opaque color.
/// \param width The border's width.
/// \param borders The sides with a border.
void draw_box(gfx::Canvas& canvas, const gfx::RRect& shape,
              const gfx::Color& fill, const gfx::Color& line,
              float width = line_width,
              BorderFlags borders = ngui::look::all_borders);

/// Draws the line of the keyboard focus around a control, focus_distance
/// outside it.
/// \param canvas The canvas to draw on.
/// \param palette The palette drawn with.
/// \param control The control's outline.
void draw_focus_line(gfx::Canvas& canvas, const Palette& palette,
                     const gfx::RRect& control);

/// Draws COSMIC's arrow, a filled triangle twice as wide as high, in the middle
/// of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's color.
/// \param half Half the length of the arrow's base.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half);

/// The \a half of draw_arrow() in the theme's controls.
inline constexpr float arrow_half = 5;

/// Draws COSMIC's check mark.
/// \param canvas The canvas to draw on.
/// \param box The check box, 16 wide in the theme.
/// \param color The mark's color.
void draw_check_mark(gfx::Canvas& canvas, const gfx::Rect& box,
                     const gfx::Color& color);

}  // namespace cosmiclook::details
