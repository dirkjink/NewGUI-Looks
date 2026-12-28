// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libclearlookslook/private/clearlooks_colors.hpp>
#include <libclearlookslook/private/clearlooks_control_look.hpp>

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

namespace clearlookslook::details {

/// The width of the theme's borders and separators.
inline constexpr float line_width = 1;
/// The radius of the corners of buttons, fields and tabs.
inline constexpr float corner_radius = 3;

// Colors several controls share (docs/clearlooks-look.md)
/// The lines around pages, groups, lists and menus.
inline constexpr gfx::Color page_line = hex(0xA29E9B);
inline constexpr gfx::Color disabled_text = hex(0xA9A5A2);

/// The colors on both sides of the edge in the middle of a glossy surface.
struct Step {
  gfx::Color above{};  ///< Above the edge.
  gfx::Color below{};  ///< Below it.
};

/// A surface as the theme shades it: a gradient, which in a glossy surface has
/// an edge in its middle, with a first and a last row of pixels that may have a
/// color of their own.
struct Face {
  gfx::Color first{};                             ///< The first row.
  gfx::Color from{};                              ///< Below it.
  gfx::Color to{};                                ///< At the bottom.
  std::optional<gfx::Color> last = std::nullopt;  ///< The last row.
  std::optional<Step> step = std::nullopt;        ///< The edge in the middle.
};

/// \param from The color at the top.
/// \param step The colors at the edge in the middle.
/// \param to The color at the bottom.
/// \return A glossy surface without rows of its own.
[[nodiscard]] constexpr Face glossy_face(const gfx::Color& from,
                                         const Step& step,
                                         const gfx::Color& to) {
  return {.first = from, .from = from, .to = to, .step = step};
}

/// The surface of a button at rest.
inline constexpr Face button_face =
    glossy_face(hex(0xFCFCFC), {.above = hex(0xFBFAFA), .below = hex(0xF6F5F4)},
                hex(0xE9E8E7));

/// \param accent The accent color.
/// \return The glossy surface of a thumb: a switch's and a scroll bar's.
[[nodiscard]] Face accent_face(const gfx::Color& accent);

/// \param accent The accent color.
/// \return The surface of what is selected.
[[nodiscard]] Face selection_face(const gfx::Color& accent);

/// The border of a selected menu item.
inline constexpr Tint selection_line{
    .own = hex(0x4B6E9B), .tone = {.lightness = 0.655F, .saturation = 0.666F}};

/// The border of what has the focus.
inline constexpr Tint focus_line{
    .own = hex(0x5C7CA3), .tone = {.lightness = 0.726F, .saturation = 0.533F}};

/// The border of a control, whose rows above and below may differ from its
/// sides.
struct Line {
  gfx::Color side{};    ///< At the sides.
  gfx::Color top{};     ///< The row above.
  gfx::Color bottom{};  ///< The row below.
};

/// \param color A color.
/// \return A border of that color alone.
[[nodiscard]] constexpr Line plain_line(const gfx::Color& color) {
  return {.side = color, .top = color, .bottom = color};
}

/// \param color A color.
/// \return A surface of that color alone.
[[nodiscard]] constexpr Face plain_face(const gfx::Color& color) {
  return {.first = color, .from = color, .to = color};
}

/// \param from The color at the top.
/// \param to The color at the bottom.
/// \return A surface without rows of its own.
[[nodiscard]] constexpr Face falling_face(const gfx::Color& from,
                                          const gfx::Color& to) {
  return {.first = from, .from = from, .to = to};
}

/// \param rect The area the surface has.
/// \param face Its colors; the first and last row are not in the paint.
/// \param side The side the gradient begins at.
/// \return The paint of the gradient.
[[nodiscard]] gfx::Paint face_paint(const gfx::Rect& rect, const Face& face,
                                    Border side = Border::top);

/// Draws a surface.
/// \param canvas The canvas to draw on.
/// \param shape The surface's outline.
/// \param face Its colors.
void draw_face(gfx::Canvas& canvas, const gfx::RRect& shape, const Face& face);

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
/// \param face The surface; std::nullopt for none.
/// \param line The border.
/// \param borders The sides with a border.
void draw_box(gfx::Canvas& canvas, const gfx::RRect& shape,
              const std::optional<Face>& face, const Line& line,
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
/// \param color The line's color.
void draw_focus_line(gfx::Canvas& canvas, const gfx::Rect& rect,
                     const gfx::Color& color);

/// Draws the three short lines in the middle of a thumb.
/// \param canvas The canvas to draw on.
/// \param rect The thumb; without room for them they are left out.
/// \param orientation The direction the thumb moves in; the lines lie across.
/// \param color The lines' color.
void draw_grips(gfx::Canvas& canvas, const gfx::Rect& rect,
                layout::Orientation orientation, const gfx::Color& color);

/// Draws Clearlooks's arrow, a filled triangle, in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's opaque color.
/// \param half Half the length of the arrow's base.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half);

/// The \a half of draw_arrow() in the theme's controls.
inline constexpr float arrow_half = 4;

/// The width and height of a check box and a radio button in the theme.
inline constexpr float mark_size = 12;

/// The signs in check boxes and radio buttons.
enum class Sign : std::uint8_t {
  check,  ///< The check mark.
  dot,    ///< The disk in a radio button.
  bar,    ///< The line of a check box between on and off.
  line,   ///< The upright line of a switch that is on.
  ring    ///< The circle of a switch that is off.
};

/// Draws the sign of a check box or radio button.
/// \param canvas The canvas to draw on.
/// \param box The control's box, mark_size wide in the theme.
/// \param sign What to draw.
/// \param color The sign's opaque color.
void draw_sign(gfx::Canvas& canvas, const gfx::Rect& box, Sign sign,
               const gfx::Color& color);

}  // namespace clearlookslook::details
