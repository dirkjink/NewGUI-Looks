// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libgreybirdlook/private/greybird_colors.hpp>
#include <libgreybirdlook/private/greybird_control_look.hpp>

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

namespace greybirdlook::details {

/// The width of the theme's borders and separators.
inline constexpr float line_width = 1;
/// The radius of the corners of buttons, fields and tabs.
inline constexpr float corner_radius = 3;

// Colors several controls share (docs/greybird-look.md)
inline constexpr Shade border_shade{.light = hex(0x828282),
                                    .dark = hex(0x1D1F1F)};
inline constexpr Shade disabled_text{.light = hex(0x858585),
                                     .dark = hex(0x959696)};
/// The surface of what is disabled and of a disabled field.
inline constexpr Shade disabled_fill{.light = hex(0xE0E0E0),
                                     .dark = hex(0x353839)};
/// The lines between the parts of a page: tabs, separators.
inline constexpr Shade page_line{.light = hex(0xBABABA), .dark = hex(0x353738)};

/// A surface as the theme shades it: a vertical gradient, with a first and a
/// last row of pixels that may have a color of their own.
struct Face {
  gfx::Color first{};                             ///< The first row.
  gfx::Color from{};                              ///< Below it.
  gfx::Color to{};                                ///< At the bottom.
  std::optional<gfx::Color> last = std::nullopt;  ///< The last row.
};

/// A Face in Greybird's light and dark variant.
struct FaceShade {
  Shade first{};                             ///< Face::first.
  Shade from{};                              ///< Face::from.
  Shade to{};                                ///< Face::to.
  std::optional<Shade> last = std::nullopt;  ///< Face::last.

  /// \param palette The palette drawn with.
  /// \return The surface of the variant \a palette belongs to.
  [[nodiscard]] Face for_palette(const Palette& palette) const;
};

/// The surface of a button at rest, also of a switch's thumb.
inline constexpr FaceShade button_face{
    .first = {.light = hex(0xF1F1F1), .dark = hex(0x3F4243)},
    .from = {.light = hex(0xDCDCDC), .dark = hex(0x36393A)},
    .to = {.light = hex(0xCCCCCC), .dark = hex(0x2C2E2F)}};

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

/// \param rect The area the gradient is for.
/// \param from The color at its top.
/// \param to The color at its bottom.
/// \return A paint that goes from one to the other.
[[nodiscard]] gfx::Paint falling_paint(const gfx::Rect& rect,
                                       const gfx::Color& from,
                                       const gfx::Color& to);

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
/// \param color The color of the text beside it, which the line has paler.
void draw_focus_line(gfx::Canvas& canvas, const gfx::Rect& rect,
                     const gfx::Color& color);

/// The opacity of the text's color in the sign of the focus.
inline constexpr float focus_opacity = 0.3F;

/// Draws the narrow shadow of raised marks and thumbs, a row of pixels below
/// their shape; the caller draws the shape over it.
/// \param canvas The canvas to draw on.
/// \param shape The shape that throws the shadow.
void draw_drop(gfx::Canvas& canvas, const gfx::RRect& shape);

/// Draws Greybird's arrow, a filled triangle, in the middle of \a rect.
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

/// The signs in check boxes and radio buttons.
enum class Sign : std::uint8_t {
  check,  ///< The check mark.
  dot,    ///< The disk in a radio button.
  bar     ///< The line of a check box between on and off.
};

/// Draws the sign of a check box or radio button.
/// \param canvas The canvas to draw on.
/// \param box The control's box, mark_size wide in the theme.
/// \param sign What to draw.
/// \param color The sign's opaque color.
void draw_sign(gfx::Canvas& canvas, const gfx::Rect& box, Sign sign,
               const gfx::Color& color);

}  // namespace greybirdlook::details
