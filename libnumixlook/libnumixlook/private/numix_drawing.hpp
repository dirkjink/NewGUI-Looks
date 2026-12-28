// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libnumixlook/private/numix_colors.hpp>
#include <libnumixlook/private/numix_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>
#include <optional>

namespace numixlook::details {

/// The width of the theme's borders and separators.
inline constexpr float line_width = 1;
/// The radius of the corners of buttons, fields and progress bars.
inline constexpr float corner_radius = 2;

// Colors several controls share (docs/numix-look.md)
inline constexpr Shade border_shade{.light = hex(0xB2B2B2),
                                    .dark = hex(0x404040)};
/// The border of a button under the mouse or with the focus.
inline constexpr Shade lit_line{.light = hex(0x9B9B9B), .dark = hex(0x454545)};
inline constexpr Shade disabled_line{.light = hex(0xB2B2B2),
                                     .dark = hex(0x383838)};
inline constexpr Shade disabled_text{.light = hex(0x9A9A9A),
                                     .dark = hex(0x909090)};
/// The surface of a disabled button.
inline constexpr Shade disabled_fill{.light = hex(0xD3D3D3),
                                     .dark = hex(0x484848)};
/// The lines around tabs and their pages.
inline constexpr Shade page_line{.light = hex(0xCCCCCC), .dark = hex(0x292929)};
/// The selected tab.
inline constexpr Shade selected_tab{.light = hex(0xF6F6F6),
                                    .dark = hex(0x3D3D3D)};
/// The lines around lists and groups.
inline constexpr Shade frame_line{.light = hex(0xBDBDBD),
                                  .dark = hex(0x3C3C3C)};
/// The surface of a button at rest, also of a spinner's, and the one of a
/// button under the mouse or with the focus.
inline constexpr Shade button_fill{.light = hex(0xF0F0F0),
                                   .dark = hex(0x525252)};
inline constexpr Shade button_hover{.light = hex(0xF6F6F6),
                                    .dark = hex(0x626262)};
/// A button that is pressed or on, and the text on it.
inline constexpr Shade pressed_fill{.light = hex(0xA7A7A7),
                                    .dark = hex(0x353535)};
inline constexpr Shade pressed_line{.light = hex(0x9B9B9B),
                                    .dark = hex(0x252525)};
inline constexpr gfx::Color pressed_text = hex(0xFFFFFF);
/// The bar with an application's menus, and the menus, in both variants.
inline constexpr gfx::Color menu_fill = hex(0x444444);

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
/// \param color The accent, which the line has paler.
void draw_focus_line(gfx::Canvas& canvas, const gfx::Rect& rect,
                     const gfx::Color& color);

/// The opacity of the accent in the sign of the focus.
inline constexpr float focus_opacity = 0.5F;

/// Draws Numix's arrow, a filled triangle, in the middle of \a rect.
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

/// The width and height of a check box and a radio button in the theme.
inline constexpr float mark_size = 16;
/// The radii of a check box and a radio button at that size.
inline constexpr float check_radius = 2;
inline constexpr float radio_radius = 8;

/// The signs in check boxes, radio buttons and switches.
enum class Sign : std::uint8_t {
  check,  ///< The check mark.
  dot,    ///< The disk in a radio button.
  bar,    ///< The line of a check box between on and off.
  line,   ///< The upright line of a switch that is on.
  ring    ///< The ring of a switch that is off.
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

}  // namespace numixlook::details
