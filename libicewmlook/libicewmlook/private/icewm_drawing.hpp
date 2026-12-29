// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libicewmlook/private/icewm_colors.hpp>
#include <libicewmlook/private/icewm_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>
#include <span>
#include <string_view>

namespace icewmlook::details {

/// The width of the lines.
inline constexpr float line_width = 1;
/// From the edge of a control to what it shows: its two lines, the dots of the
/// focus and another pixel.
inline constexpr float control_inset = 5;
/// From the edge of a control to the dots of the focus.
inline constexpr float focus_inset = 2;
/// From the edge to what is inside the line of text fields.
inline constexpr float field_inset = 1;
/// From the edge to what is inside the line of lists and the one beside it.
inline constexpr float list_inset = 2;
/// From the edge of a drop-down to the bar widgets::MenuField puts into it:
/// beside the dots of the focus, which that bar would cover.
inline constexpr float menu_field_inset = 4;

/// The outer line of buttons, handles and windows, also in dark colors.
inline constexpr gfx::Color line_color = hex(0x000000);

/// \param theme The colors drawn with.
/// \param title The color a title bar ends in at its lower edge.
/// \return The color it begins with at its upper edge.
[[nodiscard]] gfx::Color title_top_of(const Theme& theme,
                                      const gfx::Color& title);

/// \param theme The colors drawn with.
/// \param title The color a title bar ends in.
/// \return The color of the title and of the signs of the buttons.
[[nodiscard]] gfx::Color title_text_of(const Theme& theme,
                                       const gfx::Color& title);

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

/// How the edges of a box lie. The light comes from above and the left.
enum class Relief : std::uint8_t {
  raised,  ///< Light above and at the left, dark on the other sides.
  sunk,    ///< Dark above and at the left, light on the other sides.

};

/// Draws a box: its color and the line around it.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param surface Its colors.
/// \param relief How its edges lie.
/// \param borders The sides with lines.
void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect,
              const Surface& surface, Relief relief = Relief::raised,
              BorderFlags borders = ngui::look::all_borders);

/// Draws a line on each side of \a rect in \a borders: in one color above and
/// at the left, in another below and at the right. The two corners in which the
/// colors meet stay as they are.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param upper The color above and at the left.
/// \param lower The color below and at the right.
/// \param borders The sides to draw.
void draw_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& upper, const gfx::Color& lower,
               BorderFlags borders = ngui::look::all_borders);

/// Draws the edges of a button or a handle: a light line above and at the left,
/// a black and a dark one on the other sides; pressed, the black and the dark
/// one above and at the left and the light one on the other sides.
/// \param canvas The canvas to draw on.
/// \param rect The button.
/// \param surface Its colors.
/// \param pressed Whether it is pressed.
/// \param borders The sides to draw.
void draw_button_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
                      const Surface& surface, bool pressed,
                      BorderFlags borders = ngui::look::all_borders);

/// Draws a button: its color and draw_button_edge().
/// \param canvas The canvas to draw on.
/// \param rect The button.
/// \param surface Its colors.
/// \param pressed Whether it is pressed.
/// \param borders The sides to draw.
void draw_button_box(gfx::Canvas& canvas, const gfx::Rect& rect,
                     const Surface& surface, bool pressed = false,
                     BorderFlags borders = ngui::look::all_borders);

/// Draws a rule: a dark line and a light one inside it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle; on return the area inside both.
/// \param surface The colors.
/// \param borders The sides to draw.
void draw_rule(gfx::Canvas& canvas, gfx::Rect& rect, const Surface& surface,
               BorderFlags borders);

/// Draws a line of dots, every other pixel all the way around: the focus.
/// \param canvas The canvas to draw on.
/// \param rect The place of the line.
/// \param color Its color.
/// \param corner Whether it has the dot in its upper left corner, which that of
/// a button lacks.
void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color, bool corner = true);

/// Draws the grip in the middle of a handle: six dark lines across it, each
/// with a light one beside it.
/// \param canvas The canvas to draw on.
/// \param rect The handle.
/// \param surface Its colors.
/// \param orientation The direction the handle moves in.
void draw_grip(gfx::Canvas& canvas, const gfx::Rect& rect,
               const Surface& surface, layout::Orientation orientation);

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
/// \return The height of a line of that font, whole pixels: IceWM makes its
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

}  // namespace icewmlook::details
