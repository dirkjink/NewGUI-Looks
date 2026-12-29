// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libenlightenment16look/private/enlightenment16_colors.hpp>
#include <libenlightenment16look/private/enlightenment16_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

namespace enlightenment16look::details {

/// The width of the lines.
inline constexpr float line_width = 1;
/// From the edge of a control to what it shows: its line, that of the focus and
/// two pixels.
inline constexpr float control_inset = 4;
/// From the edge to what is inside a text field: its line and that of the
/// focus.
inline constexpr float field_inset = 2;
/// From the edge to what is inside the line of a list.
inline constexpr float list_inset = 1;
/// From the edge of a drop-down to the bar widgets::MenuField puts into it.
inline constexpr float menu_field_inset = 2;

/// How far the lines of a shape stand back from its side in the rows next to
/// its corners, from the outermost row on, as measured.
inline constexpr std::array<std::uint8_t, 1> button_corner{1};
inline constexpr std::array<std::uint8_t, 2> thumb_corner{2, 1};
inline constexpr std::array<std::uint8_t, 3> circle_corner{3, 2, 1};
inline constexpr std::array<std::uint8_t, 5> window_corner{5, 3, 2, 1, 1};

/// The two ends of a surface, from above to below or from the left to the
/// right.
struct Ends {
  gfx::Color top{};
  gfx::Color bottom{};
};

/// The colors of what is active, all shades of one.
struct Accent {
  gfx::Color base{};  ///< The lower end of an active title bar.
  gfx::Color flat{};  ///< Rows that are chosen, buttons of a window.
  Ends title{};       ///< An active title bar.
  Ends face{};        ///< A control under the mouse.
  Ends held{};        ///< One that is pressed or on.
  gfx::Color text{};  ///< Text on any of these.
};

/// None of the sides of a control.
inline constexpr BorderFlags no_sides;

/// The form of a control.
struct Shape {
  /// Its corners, one of those above.
  std::span<const std::uint8_t> corner;
  /// The sides with a line.
  BorderFlags borders = ngui::look::all_borders;
  /// The sides whose corners are square.
  BorderFlags square = no_sides;
};

/// \param palette The palette drawn with.
/// \return The colors to draw with.
[[nodiscard]] Theme theme_of(const Palette& palette);

/// \param palette The palette drawn with.
/// \return The colors of title bars, of what is chosen or on.
[[nodiscard]] Accent accent_of(const Palette& palette);

/// \param color The color a progress bar or a slider has to have.
/// \return The surface for it, as the lane of a scroll bar has it.
[[nodiscard]] Ends ends_of(const gfx::Color& color);

/// \param theme The colors drawn with.
/// \return The surface of what is not active.
[[nodiscard]] Ends face_of(const Theme& theme);

/// \param ends A surface.
/// \return The same the other way round: something hollow.
[[nodiscard]] Ends turned(const Ends& ends);

/// \param palette The palette drawn with.
/// \return The color of the line that shows the focus.
[[nodiscard]] gfx::Color focus_color_of(const Palette& palette);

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
/// \param paint What with.
void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Paint& paint);

/// \param rect A rectangle.
/// \param ends The colors of its first and its last row.
/// \param upright Whether it goes from above to below, or else from the left to
/// the right.
/// \return The paint that gets from the one to the other.
[[nodiscard]] gfx::Paint gradient(const gfx::Rect& rect, const Ends& ends,
                                  bool upright = true);

/// Draws a shape in a line.
/// \param canvas The canvas to draw on.
/// \param rect Its place, with the line.
/// \param shape Its form.
/// \param line The line's color.
/// \param paint What to fill it with; nullptr draws the line alone.
void draw_shape(gfx::Canvas& canvas, const gfx::Rect& rect, const Shape& shape,
                const gfx::Color& line, const gfx::Paint* paint);

/// Draws a shape in the line of \a theme, filled from above to below.
/// \param canvas The canvas to draw on.
/// \param rect Its place, with the line.
/// \param shape Its form.
/// \param theme The colors drawn with.
/// \param face Its two ends.
void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Shape& shape,
              const Theme& theme, const Ends& face);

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
/// \return The height of a line of that font, whole pixels: Enlightenment makes
/// its controls as high as their text and a few pixels.
[[nodiscard]] float line_height(const text::TextSystem& text);

/// \param rect A rectangle.
/// \return Whether there is anything to draw in \a rect: it is finite and not
/// empty. Views hand over whatever their layout gave.
[[nodiscard]] bool has_area(const gfx::Rect& rect);

/// \param text The text system with the plain font in use.
/// \return How much larger than 12 pixels that font is.
[[nodiscard]] float scale_of(const text::TextSystem& text);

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

/// Draws the arrow of the bar at the edge of Enlightenment's screen in the
/// middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones are plain triangles
/// that point into the corner.
/// \param color The arrow's color.
/// \param scale How much larger than measured it is.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float scale);

/// Draws the sign of a submenu in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param color The sign's color.
/// \param scale How much larger than measured it is.
void draw_bullet(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color, float scale);

/// Draws a pattern of pixels, scaled to \a rect on whole pixels.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param rows The pattern, one string for each row, all of the same length.
/// \param wanted The character of the pixels to draw.
/// \param color Their color.
void draw_pattern(gfx::Canvas& canvas, const gfx::Rect& rect,
                  std::span<const std::string_view> rows, char wanted,
                  const gfx::Color& color);

}  // namespace enlightenment16look::details
