// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libxfcelook/private/xfce_colors.hpp>
#include <libxfcelook/private/xfce_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>
#include <span>
#include <string_view>

namespace xfcelook::details {

/// The width of the lines.
inline constexpr float line_width = 1;
/// From the edge of a control to what it shows: its line, its edge, two pixels
/// and the dots of the focus.
inline constexpr float control_inset = 5;
/// The same in drop-downs, whose bar widgets::MenuField puts there, and in text
/// fields.
inline constexpr float field_inset = 2;

/// \param palette The palette drawn with.
/// \return The colors to draw with.
[[nodiscard]] Theme theme_of(const Palette& palette);

/// \param theme The colors drawn with.
/// \param flags The state of a control.
/// \return The color of its text: gray when it is disabled.
[[nodiscard]] gfx::Color text_color_of(const Theme& theme,
                                       ControlStateFlags flags);

/// \param flags The state of a control.
/// \return Whether it shows the keyboard focus.
[[nodiscard]] bool shows_focus(ControlStateFlags flags);

/// Fills \a rect if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param color Its color.
void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color);

/// Fills \a rect if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param paint Its color or gradient.
void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Paint& paint);

/// How a box stands out: what its edges, inside its line, are drawn in.
enum class Relief : std::uint8_t {
  raised,  ///< Light above and at the left.
  sunk,    ///< Light below and at the right.
  hollow,  ///< Like sunk, and with a second dark line above and at the left.
};

/// Where the color of a surface gets lighter to.
enum class Fall : std::uint8_t {
  none,    ///< One color, that of the surface.
  down,    ///< To its lower edge.
  across,  ///< To its right edge.
};

/// How to draw a box.
struct BoxStyle {
  Relief relief = Relief::raised;
  Fall fall = Fall::down;
  BorderFlags borders = ngui::look::all_borders;  ///< The sides with a line.
};

/// Fills \a area with the gradient of a surface.
/// \param canvas The canvas to draw on.
/// \param area What to fill.
/// \param whole The box whose gradient it is: from edge to edge.
/// \param surface The colors.
/// \param fall Its direction.
void draw_gradient(gfx::Canvas& canvas, const gfx::Rect& area,
                   const gfx::Rect& whole, const Surface& surface, Fall fall);

/// Draws a box: a line, inside it an edge, inside that a gradient.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param surface Its colors.
/// \param style How to draw it.
void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect,
              const Surface& surface, const BoxStyle& style = {});

/// Draws the frame of text fields and lists: a line and a sunk edge.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param surface The colors of the window it is in.
/// \param borders The sides to draw.
void draw_field_frame(gfx::Canvas& canvas, const gfx::Rect& rect,
                      const Surface& surface, BorderFlags borders);

/// Draws a line on each side of \a rect in \a borders: in one color above and
/// at the left, in another below and at the right.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param upper The color above and at the left.
/// \param lower The color below and at the right, which the corners get.
/// \param borders The sides to draw.
void draw_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& upper, const gfx::Color& lower,
               BorderFlags borders = ngui::look::all_borders);

/// Draws a line of dots: the focus.
/// \param canvas The canvas to draw on.
/// \param rect The place of the line.
/// \param color Its color.
void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color);

/// Draws the grip of what one can take with the mouse, in the middle of
/// \a rect: five dark lines, each with a light one behind it.
/// \param canvas The canvas to draw on.
/// \param rect The thumb or handle.
/// \param surface Its colors.
/// \param length How long the lines are.
/// \param orientation The direction in which one line follows the other.
void draw_grip(gfx::Canvas& canvas, const gfx::Rect& rect,
               const Surface& surface, float length,
               layout::Orientation orientation);

/// Draws a line on each side of \a rect in \a borders.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle; on return the area inside the lines.
/// \param color The lines' color.
/// \param borders The sides to draw.
/// \param width How wide the lines are; at most half of \a rect.
void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders = ngui::look::all_borders,
                float width = line_width);

/// \param length A length at the font size of 12 pixels.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param text The text system with the plain font in use.
/// \return The height of a line of that font, whole pixels: GTK makes its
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

/// Draws an arrow in the middle of \a rect: a triangle in steps of whole
/// pixels.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones are plain triangles
/// that point into the corner.
/// \param color The arrow's color.
/// \param side The length of its base, made odd.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float side);

/// Draws a pattern of pixels, scaled to \a rect on whole pixels.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param rows The pattern, one string for each row, all of the same length.
/// \param wanted The character of the pixels to draw.
/// \param color Their color.
void draw_pattern(gfx::Canvas& canvas, const gfx::Rect& rect,
                  std::span<const std::string_view> rows, char wanted,
                  const gfx::Color& color);

}  // namespace xfcelook::details
