// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libkde1look/private/kde1_colors.hpp>
#include <libkde1look/private/kde1_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>

namespace kde1look::details {

using lookcommon::band_of;
using lookcommon::box_in;
using lookcommon::draw_lines;
using lookcommon::draw_pattern;
using lookcommon::fill;
using lookcommon::has_area;
using lookcommon::inset_sides;
using lookcommon::shows_focus;

/// The width of the lines.
inline constexpr float line_width = 1;
/// The width of an edge: two lines.
inline constexpr float edge_width = 2 * line_width;

/// The edges of KDE 1. The lines below and at the right have the corners they
/// share with the others.
enum class Edge : std::uint8_t {
  button,       ///< Two lines, raised: buttons, titles of columns.
  window,       ///< Two lines, raised, the weaker light outside: windows,
                ///< menus, the buttons and thumbs of scroll bars.
  page,         ///< Raised: one light line, two in the shade: tabs.
  pressed,      ///< Two lines, sunken, black outside: pressed buttons.
  held,         ///< Two lines, sunken, black inside: the pressed buttons of
                ///< scroll bars, and the groove of a slider.
  field,        ///< The same with a light line more: what one writes in.
  thin_raised,  ///< One line, raised.
  thin_sunken   ///< One line, sunken: open titles of menus, title bars.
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

/// \param length A length at the font size KDE was measured with.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param palette The palette drawn with.
/// \return The shades of windows and controls.
[[nodiscard]] Shades panel_shades(const Palette& palette);

/// \param palette The palette drawn with.
/// \return The shades of menus and menu bars.
[[nodiscard]] Shades menu_shades(const Palette& palette);

/// Draws an arrow in the middle of \a rect, in steps of whole pixels. Where
/// there is no middle it lies as in KDE: those to the right and downwards a
/// pixel nearer to where they point.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's color.
/// \param depth Its height from base to tip; the base is twice that less one.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float depth);

/// Draws an arrow as draw_arrow(), embossed when disabled.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param direction Where the arrow points.
/// \param color The arrow's color when enabled.
/// \param shades The colors of what it stands on.
/// \param disabled Whether it is disabled.
/// \param depth Its height from base to tip.
void draw_control_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                        ArrowDirection direction, const gfx::Color& color,
                        const Shades& shades, bool disabled, float depth);

/// Draws the check mark.
/// \param canvas The canvas to draw on.
/// \param box The square around it: 7 pixels in KDE.
/// \param color The mark's color.
void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color);

}  // namespace kde1look::details
