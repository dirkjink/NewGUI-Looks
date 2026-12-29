// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libcruxlook/private/crux_colors.hpp>
#include <libcruxlook/private/crux_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>

namespace cruxlook::details {

/// The width of the lines.
inline constexpr float line_width = 1;
/// From the edge of a control to what it shows: the black line and two light
/// ones.
inline constexpr float control_inset = 3;
/// The same in text fields: the edge they are sunk in, the line and the shade
/// inside it.
inline constexpr float field_inset = 3;
/// The same in drop-downs: widgets::MenuField puts its bar there.
inline constexpr float menu_field_inset = 2;
/// How wide the focus is around small things.
inline constexpr float halo = 2;

/// Both sides of the direction something runs in.
inline constexpr BorderFlags left_and_right =
    BorderFlags(Border::left) | Border::right;
inline constexpr BorderFlags top_and_bottom =
    BorderFlags(Border::top) | Border::bottom;
/// The sides the light comes from, and the others.
inline constexpr BorderFlags upper = BorderFlags(Border::left) | Border::top;
inline constexpr BorderFlags lower =
    BorderFlags(Border::right) | Border::bottom;

/// The grays of a sheet of metal, as measured (metal()).
struct Plate {
  std::uint8_t light = 0;   ///< The outer line above and at the left.
  std::uint8_t second = 0;  ///< The line inside it; 0 for none.
  std::uint8_t from = 0;    ///< The surface, above.
  std::uint8_t to = 0;      ///< The surface, below.
  std::uint8_t shade = 0;   ///< The line below and at the right.
};

/// The tones of a bar in the accent (tone()).
struct Tones {
  float light = 1;  ///< The line above, or at the left if it is upright.
  float from = 1;   ///< The surface beside it.
  float to = 1;     ///< The surface at its other end.
  float dark = 1;   ///< The line there.
};

/// The groove of progress bars and switches.
inline constexpr Plate groove_plate{
    .light = 0x7F, .second = 0xA8, .from = 0xC4, .to = 0xCC, .shade = 0xC3};
/// The bar in it, whose tones a slider's tube has too if it is filled.
inline constexpr Tones bar_tones{
    .light = 1.305F, .from = 1.08F, .to = 0.52F, .dark = 0.35F};

/// \param palette The palette drawn with.
/// \return The colors to draw with.
[[nodiscard]] Theme theme_of(const Palette& palette);

/// \param theme The colors drawn with.
/// \param flags The state of a control.
/// \return The color of its text: gray when it is disabled.
[[nodiscard]] gfx::Color text_color_of(const Theme& theme,
                                       ControlStateFlags flags);

/// \param theme The colors drawn with.
/// \param flags The state of a control.
/// \return The color of its line: black, or gray when it is disabled.
[[nodiscard]] gfx::Color line_color_of(const Theme& theme,
                                       ControlStateFlags flags);

/// \param flags The state of a control.
/// \return Whether it shows the keyboard focus.
[[nodiscard]] bool shows_focus(ControlStateFlags flags);

/// \param rect The area of a surface.
/// \param from Its color above or, if it is vertical, at the left.
/// \param to Its color below or at the right.
/// \param orientation The direction the surface runs in.
/// \return The gradient between them.
[[nodiscard]] gfx::Paint gradient(
    const gfx::Rect& rect, const gfx::Color& from, const gfx::Color& to,
    layout::Orientation orientation = layout::Orientation::horizontal);

/// \param area The area of a surface.
/// \param from Its color in the upper left corner.
/// \param to Its color in the lower right one.
/// \return The gradient between them.
[[nodiscard]] gfx::Paint slanting(const gfx::Rect& area, const gfx::Color& from,
                                  const gfx::Color& to);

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

/// Draws a line on each side of \a rect in \a borders.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle; on return the area inside the lines.
/// \param color The lines' color.
/// \param borders The sides to draw.
/// \param width How wide the lines are; at most half of \a rect.
void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders = ngui::look::all_borders,
                float width = line_width);

/// Draws a line around \a rect that lacks the pixels in the corners between two
/// of \a borders.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param line The color of the line.
/// \param borders The sides to draw.
void draw_rail(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& line,
               BorderFlags borders = ngui::look::all_borders);

/// Draws a sheet of metal: light lines above and at the left, a shade below and
/// at the right, and a surface that gets darker downwards.
/// \param canvas The canvas to draw on.
/// \param theme The colors drawn with.
/// \param rect Its place inside its black line.
/// \param plate Its grays.
/// \param borders The sides with their lines.
void draw_plate(gfx::Canvas& canvas, const Theme& theme, const gfx::Rect& rect,
                const Plate& plate,
                BorderFlags borders = ngui::look::all_borders);

/// Draws a bar in the accent, lit from above, or from the left if it is
/// upright.
/// \param canvas The canvas to draw on.
/// \param color The accent.
/// \param rect Its place inside its black line.
/// \param tones Its tones.
/// \param orientation The direction it runs in.
void draw_colored_bar(
    gfx::Canvas& canvas, const gfx::Color& color, const gfx::Rect& rect,
    const Tones& tones,
    layout::Orientation orientation = layout::Orientation::horizontal);

/// Draws the tube a slider runs in, with a shadow below it.
/// \param canvas The canvas to draw on.
/// \param theme The colors drawn with.
/// \param rect Its place with its line.
/// \param flags The state of the slider.
/// \param orientation The direction it runs in.
void draw_tube(gfx::Canvas& canvas, const Theme& theme, const gfx::Rect& rect,
               ControlStateFlags flags, layout::Orientation orientation);

/// Draws a line cut into the window: a dark one and a light one beside it, on
/// each side in \a borders.
/// \param canvas The canvas to draw on.
/// \param theme The colors drawn with.
/// \param rect The rectangle; on return the area inside the lines.
/// \param borders The sides to draw.
void draw_etched_lines(gfx::Canvas& canvas, const Theme& theme, gfx::Rect& rect,
                       BorderFlags borders);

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

/// Draws an arrow in the middle of \a rect: a triangle.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones are plain triangles
/// that point into the corner.
/// \param color The arrow's color.
/// \param side The length of its base.
/// \param depth The length from its base to its tip; 0 for half its base.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float side,
                float depth = 0);

/// Draws the check mark.
/// \param canvas The canvas to draw on.
/// \param box The place of a check box with its line, 12 pixels wide at the
/// base font size.
/// \param color The mark's color.
void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color);

}  // namespace cruxlook::details
