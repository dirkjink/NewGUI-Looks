// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libmintlook/private/mint_colors.hpp>
#include <libmintlook/private/mint_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <optional>
#include <span>

namespace mintlook::details {

/// The width of the theme's borders, separators and focus frames.
inline constexpr float line_width = 1;
/// The radius of the corners of buttons and fields.
inline constexpr float corner_radius = 3;

// Colors several controls share (docs/mint-look.md)
inline constexpr Shade border_shade{.light = hex(0xC7C7C7),
                                    .dark = hex(0x292929)};
inline constexpr Shade arrow_shade{.light = hex(0x303030),
                                   .dark = hex(0xDADADA)};
inline constexpr Shade hover_fill{.light = hex(0xFFFFFF),
                                  .dark = hex(0x525252)};
inline constexpr Shade pressed_fill{.light = hex(0xD0D0D0),
                                    .dark = hex(0x303030)};
inline constexpr Shade pressed_border{.light = hex(0xAEAEAE),
                                      .dark = hex(0x0F0F0F)};
inline constexpr Shade disabled_fill{.light = hex(0xF8F8F8),
                                     .dark = hex(0x3F3F3F)};
inline constexpr Shade disabled_border{.light = hex(0xDBDBDB),
                                       .dark = hex(0x2F2F2F)};
inline constexpr Shade disabled_text{.light = hex(0x8E8E8E),
                                     .dark = hex(0x8C8C8C)};
/// The surface of the pages of tabs, and of lists.
inline constexpr Shade page_fill{.light = hex(0xFFFFFF), .dark = hex(0x404040)};
/// The surface of something under the mouse that has none at rest: a tab, a
/// sidebar.
inline constexpr Shade soft_fill{.light = hex(0xFAFAFA), .dark = hex(0x3C3C3C)};
inline constexpr Shade highlighted_text{.light = hex(0xFFFFFF),
                                        .dark = hex(0xFFFFFF)};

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

/// Draws a surface with the theme's border. Where a side is not in \a borders
/// it continues in what lies beside it.
/// \param canvas The canvas to draw on.
/// \param shape The outline.
/// \param fill The surface's color; std::nullopt for none.
/// \param line The border's color.
/// \param borders The sides with a border.
void draw_box(gfx::Canvas& canvas, const gfx::RRect& shape,
              const std::optional<gfx::Color>& fill, const gfx::Color& line,
              BorderFlags borders = ngui::look::all_borders);

/// The radii of a box: \a radius, but square at both ends of a side that is
/// not in \a borders.
/// \param radius The radius of the round corners.
/// \param borders The sides with a border.
/// \return The radii.
[[nodiscard]] gfx::Radii radii_of(float radius, BorderFlags borders);

/// Draws the dashed frame of the keyboard focus.
/// \param context What to draw with.
/// \param rect The frame's outer edge.
void draw_focus_frame(DrawContext& context, const gfx::Rect& rect);

/// Draws Mint's arrow, an open angle, in the middle of
/// \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's opaque color.
/// \param half Half the distance of the arrow's ends, its height.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half);

/// The \a half of draw_arrow() in the theme's controls.
inline constexpr float arrow_half = 4;

/// Draws an open line with round ends and pointed corners.
/// \param canvas The canvas to draw on.
/// \param points The line's points, at least two.
/// \param width The line's width.
/// \param color The line's opaque color.
void draw_stroke(gfx::Canvas& canvas, std::span<const gfx::Point> points,
                 float width, const gfx::Color& color);

/// Draws Mint's check mark.
/// \param canvas The canvas to draw on.
/// \param box The square of 16 the check box lies in.
/// \param color The mark's color.
void draw_check_mark(gfx::Canvas& canvas, const gfx::Rect& box,
                     const gfx::Color& color);

/// Draws the cross of a switch that is off, or of the button that closes.
/// \param canvas The canvas to draw on.
/// \param box The square whose corners the cross reaches.
/// \param width The width of its two lines.
/// \param color The cross's opaque color.
void draw_cross(gfx::Canvas& canvas, const gfx::Rect& box, float width,
                const gfx::Color& color);

}  // namespace mintlook::details
