// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libserenityoslook/private/serenityos_colors.hpp>
#include <libserenityoslook/private/serenityos_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>

namespace serenityoslook::details {

/// The width of the lines.
inline constexpr float line_width = 1;
/// The width of an edge: two lines.
inline constexpr float edge_width = 2 * line_width;

/// The edges of SerenityOS. The lines below and at the right have the corners
/// they share with the others.
enum class Edge : std::uint8_t {
  button,       ///< Two lines, raised: buttons, sliders, tabs.
  window,       ///< Two lines, raised, the light one inside: windows, the
                ///< buttons and thumbs of scroll bars.
  pressed,      ///< Two lines, sunken, the darkest outside: pressed buttons.
  field,        ///< Two lines, sunken, the darkest inside: what one writes in.
  thin_raised,  ///< One line, raised.
  thin_sunken   ///< One line, sunken: progress bars, open titles of menus.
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

/// \param length A length at the font size SerenityOS was measured with.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param rect A rectangle.
/// \return Whether there is anything to draw in \a rect: it is finite and not
/// empty. Views hand over whatever their layout gave.
[[nodiscard]] bool has_area(const gfx::Rect& rect);

/// \param palette The palette drawn with.
/// \return The shades of what lies on a window: fields, groups, lines.
[[nodiscard]] Shades panel_shades(const Palette& palette);

/// \param palette The palette drawn with.
/// \return The shades of buttons, window frames, pages and thumbs, which have
/// another color than windows in dark colors.
[[nodiscard]] Shades button_shades(const Palette& palette);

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

/// How wide the tip of an arrow is.
enum class ArrowTip : std::uint8_t {
  single,  ///< A pixel: scroll bars, submenus.
  pair     ///< Two pixels: drop-downs, spinners, the buttons of windows.
};

/// Draws an arrow in the middle of \a rect, in steps of whole pixels.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's color.
/// \param depth Its height from base to tip; the base is twice that less one.
/// \param tip How wide its tip is; the base is wider by as much.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float depth,
                ArrowTip tip = ArrowTip::single);

/// Draws an arrow as draw_arrow(), embossed when disabled.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param direction Where the arrow points.
/// \param color The arrow's color when enabled.
/// \param shades The colors of what it stands on.
/// \param disabled Whether it is disabled.
/// \param depth Its height from base to tip.
/// \param tip How wide its tip is.
void draw_control_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                        ArrowDirection direction, const gfx::Color& color,
                        const Shades& shades, bool disabled, float depth,
                        ArrowTip tip = ArrowTip::single);

/// Draws the grip of what one can pull: small squares, a gray one with a light
/// lower right pixel.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw them, in the middle of it.
/// \param shades The colors of what they lie on.
/// \param count How many, one after the other along the longer side.
void draw_grip(gfx::Canvas& canvas, const gfx::Rect& rect, const Shades& shades,
               std::int32_t count);

/// Draws the check mark.
/// \param canvas The canvas to draw on.
/// \param box The square around it: 7 pixels in SerenityOS.
/// \param color The mark's color.
void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color);

}  // namespace serenityoslook::details
