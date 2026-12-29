// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libhumanlook/private/human_colors.hpp>
#include <libhumanlook/private/human_control_look.hpp>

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

namespace humanlook::details {

/// The width of the lines.
inline constexpr float line_width = 1;
/// Around a control lies a row for its shadow or, with the mouse over it, for
/// its glow.
inline constexpr float margin = 1;
/// From the edge of a control to what it shows: the margin, the line, and the
/// dots of the focus.
inline constexpr float control_inset = 5;
/// The same in text fields: the margin, the line and the shade inside it.
inline constexpr float field_inset = 3;
/// The same in drop-downs: widgets::MenuField puts its bar there.
inline constexpr float menu_field_inset = 2;
/// The radius of a control's corners.
inline constexpr float corner_radius = 3.6F;

/// The colors of a surface that breaks in the middle, as if it was glass.
struct Gloss {
  gfx::Color top{};
  gfx::Color above{};  ///< Just above the middle.
  gfx::Color below{};  ///< Just below it.
  gfx::Color bottom{};
};

/// How a control lies in the window.
enum class Relief : std::uint8_t {
  flat,
  raised,  ///< With a shadow below it.
  sunk,    ///< With a shadow above and light below it.
  glowing  ///< With the accent around it: the mouse is over it.
};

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

/// \param rect The area of a surface.
/// \param from Its color above or, if it is vertical, at the left.
/// \param to Its color below or at the right.
/// \param orientation The direction the surface runs in.
/// \return The gradient between them.
[[nodiscard]] gfx::Paint gradient(
    const gfx::Rect& rect, const gfx::Color& from, const gfx::Color& to,
    layout::Orientation orientation = layout::Orientation::horizontal);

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

/// \param color A color.
/// \param factors The factors of its tones, from above to below.
/// \return The tones.
[[nodiscard]] Gloss gloss_of(const gfx::Color& color,
                             const std::array<float, 4>& factors);

/// \param rect The area of a surface.
/// \param gloss Its colors.
/// \param orientation The direction the surface runs in: a vertical one breaks
/// from left to right.
/// \param middle Where it breaks, 0 to 1.
/// \return Its gradient.
[[nodiscard]] gfx::Paint glossy(
    const gfx::Rect& rect, const Gloss& gloss,
    layout::Orientation orientation = layout::Orientation::horizontal,
    float middle = 0.5F);

/// Fills a rounded rectangle if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param radius The radius of its corners.
/// \param paint Its color or gradient.
/// \param borders Its sides; a corner between two of them is round.
void fill_round(gfx::Canvas& canvas, const gfx::Rect& rect, float radius,
                const gfx::Paint& paint,
                BorderFlags borders = ngui::look::all_borders);

/// Draws a box: a surface inside a line, with round corners.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param radius The radius of its corners.
/// \param face The color or gradient of its surface.
/// \param line The color or gradient of its line.
/// \param borders The sides with a line.
void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, float radius,
              const gfx::Paint& face, const gfx::Paint& line,
              BorderFlags borders = ngui::look::all_borders);

/// Draws what lies around a control.
/// \param canvas The canvas to draw on.
/// \param theme The colors drawn with.
/// \param rect The place of the control with its margin.
/// \param relief How it lies in the window.
/// \param radius The radius of its corners.
/// \param borders Its sides; the others have no margin.
void draw_relief(gfx::Canvas& canvas, const Theme& theme, const gfx::Rect& rect,
                 Relief relief, float radius = corner_radius,
                 BorderFlags borders = ngui::look::all_borders);

/// Draws a line around \a rect that lacks only the pixels in its corners.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param line The color of the line.
void draw_rail(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::Color& line);

/// Draws a line cut into the window: a dark one and a light one beside it, on
/// each side in \a borders.
/// \param canvas The canvas to draw on.
/// \param theme The colors drawn with.
/// \param rect The rectangle; on return the area inside the lines.
/// \param borders The sides to draw.
void draw_etched_lines(gfx::Canvas& canvas, const Theme& theme, gfx::Rect& rect,
                       BorderFlags borders);

/// Draws the thumb of a slider or a scroll bar: two ends that get the accent
/// under the mouse, and between them a surface with dots.
/// \param canvas The canvas to draw on.
/// \param theme The colors drawn with.
/// \param rect Its place, with its line.
/// \param flags Its state.
/// \param orientation The direction it moves in.
/// \param radius The radius of its corners.
/// \param end How long its ends are.
void draw_thumb(gfx::Canvas& canvas, const Theme& theme, const gfx::Rect& rect,
                ControlStateFlags flags, layout::Orientation orientation,
                float radius, float end);

/// Draws rows of dots in the middle of \a rect: what one can take with the
/// mouse.
/// \param canvas The canvas to draw on.
/// \param theme The colors drawn with.
/// \param rect The thumb or handle.
/// \param columns How many dots lie beside each other.
/// \param rows How many lie above each other.
/// \param dark How much black their dark pixels have, 0 to 1.
void draw_dots(gfx::Canvas& canvas, const Theme& theme, const gfx::Rect& rect,
               int columns, int rows, float dark);

/// Draws a line of dots: the focus.
/// \param canvas The canvas to draw on.
/// \param rect The place of the line.
/// \param color Its color.
void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color);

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

/// Draws an arrow in the middle of \a rect: a triangle.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones are plain triangles
/// that point into the corner.
/// \param color The arrow's color.
/// \param side The length of its base.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float side);

/// Draws the check mark.
/// \param canvas The canvas to draw on.
/// \param box The place of a check box, 14 pixels wide at the base font size;
/// the mark reaches over its line.
/// \param color The mark's color.
void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color);

}  // namespace humanlook::details
