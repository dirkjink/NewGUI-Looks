// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libos2warplook/private/os2_warp_colors.hpp>
#include <libos2warplook/private/os2_warp_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>

namespace os2warplook::details {

/// The width of the lines.
inline constexpr float line_width = 1;
/// The width of an edge: two lines.
inline constexpr float edge_width = 2 * line_width;

/// The edges of the look. Each line has one color above and at the left and
/// another one below and at the right; they meet at the corners.
enum class Edge : std::uint8_t {
  raised,       ///< Buttons, thumbs, menus' marks: two lines, light and dark.
  pressed,      ///< The same with light and dark exchanged.
  field,        ///< Text fields and lists: dark and light, darkest and surface.
  window,       ///< Windows and menus: dark and darkest, light and dark.
  thin_raised,  ///< One line, light and dark.
  thin_sunken,  ///< One line, dark and light.
};

/// Draws the edge of a surface.
/// \param canvas The canvas to draw on.
/// \param rect The surface; on return the area inside the lines.
/// \param shades Its colors.
/// \param edge Which edge.
/// \param borders The sides to draw.
void draw_edge(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
               Edge edge, BorderFlags borders = ngui::look::all_borders);

/// Fills \a rect with a color and draws its edge.
/// \param canvas The canvas to draw on.
/// \param rect The surface; on return the area inside its edge.
/// \param shades The colors of what it is made of.
/// \param edge Which edge.
/// \param color The color inside.
/// \param borders The sides with an edge.
void draw_surface(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                  Edge edge, const gfx::Color& color,
                  BorderFlags borders = ngui::look::all_borders);

/// Draws the two lines around a button, which lie outside its own edge.
/// \param canvas The canvas to draw on.
/// \param rect The button; on return what is inside the lines.
/// \param shades The colors of the surface below.
/// \param strong Whether they are black: the default button, or the focus.
/// \param borders The sides to draw.
void draw_button_outline(gfx::Canvas& canvas, gfx::Rect& rect,
                         const Shades& shades, bool strong,
                         BorderFlags borders = ngui::look::all_borders);

/// Draws an etched line around \a rect: a sunken edge and a raised one in it.
/// \param canvas The canvas to draw on.
/// \param rect The area; on return what is inside the lines.
/// \param shades The colors of the surface below.
/// \param borders The sides to draw.
void draw_etched(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                 BorderFlags borders = ngui::look::all_borders);

/// Draws a line of dots along the inside of \a rect: the focus.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param color The color of the dots.
void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color);

/// Fills \a rect if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param color Its color.
void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color);

/// \param length A length at the font size OS/2 was measured with.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param rect A rectangle.
/// \return Whether there is anything to draw in \a rect: it is finite and not
/// empty. Views hand over whatever their layout gave.
[[nodiscard]] bool has_area(const gfx::Rect& rect);

/// \param palette The palette drawn with.
/// \return The shades of windows and controls.
[[nodiscard]] Shades panel_shades(const Palette& palette);

/// \param palette The palette drawn with.
/// \return The shades of menus and menu bars.
[[nodiscard]] Shades menu_shades(const Palette& palette);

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

/// Draws a line on each side of \a rect in \a borders.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle; on return the area inside the lines.
/// \param color The lines' color.
/// \param borders The sides to draw.
void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders = ngui::look::all_borders);

/// \param flags The state of a control.
/// \return Whether it shows the keyboard focus.
[[nodiscard]] bool shows_focus(ControlStateFlags flags);

/// Draws an arrow in the middle of \a rect, in steps of whole pixels.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's color.
/// \param depth Its height from base to tip.
/// \param tip How wide its tip is; the base is wider by twice the depth less
/// one.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float depth,
                float tip = 1);

/// Draws the sunken shaft of a slider or a progress bar: three dark lines above
/// and at the left, a dark and a light one below and at the right.
/// \param canvas The canvas to draw on.
/// \param rect The shaft; on return what is inside.
/// \param shades The colors of the surface below.
/// \param color The color inside.
void draw_shaft(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                const gfx::Color& color);

/// Draws the check mark.
/// \param canvas The canvas to draw on.
/// \param box The check box, 13 pixels in OS/2: the mark goes over its edge.
/// \param color The mark's color.
void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color);

}  // namespace os2warplook::details
