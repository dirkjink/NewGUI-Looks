// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libopenlooklook/private/open_look_colors.hpp>
#include <libopenlooklook/private/open_look_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>

namespace openlooklook::details {

using lookcommon::band_of;
using lookcommon::box_in;
using lookcommon::draw_lines;
using lookcommon::fill;
using lookcommon::has_area;
using lookcommon::inset_sides;
using lookcommon::shows_focus;

/// The width of the lines.
inline constexpr float line_width = 1;
/// The width of an etched edge: two lines.
inline constexpr float edge_width = 2 * line_width;

/// The edges of the look: one line, of which the part above and at the left has
/// another color than that below and at the right.
enum class Edge : std::uint8_t {
  raised,  ///< Light and dark.
  sunken,  ///< Dark and light: what is pressed or chosen.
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

/// Draws a surface with round ends, or with round corners where two sides meet
/// that are drawn.
/// \param canvas The canvas to draw on.
/// \param rect The surface.
/// \param shades The colors of what it is made of.
/// \param edge Its edge, a line.
/// \param color The color inside.
/// \param borders The sides with an edge.
void draw_capsule(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const Shades& shades, Edge edge, const gfx::Color& color,
                  BorderFlags borders = ngui::look::all_borders);

/// Draws a surface with an edge whose four corner pixels are left out.
/// \param canvas The canvas to draw on.
/// \param rect The surface.
/// \param shades The colors of what it is made of.
/// \param pressed Whether it is sunken and darker.
void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Shades& shades,
              bool pressed);

/// Draws an etched line around \a rect: a sunken edge and a raised one in it.
/// \param canvas The canvas to draw on.
/// \param rect The area; on return what is inside the lines.
/// \param shades The colors of the surface below.
/// \param borders The sides to draw.
void draw_etched(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                 BorderFlags borders = ngui::look::all_borders);

/// Draws the sign of the focus, a triangle in the middle of the lower edge.
/// \param context What to draw with.
/// \param rect The control.
/// \param flags Its state: nothing is drawn unless it shows the focus.
void draw_focus(DrawContext& context, const gfx::Rect& rect,
                ControlStateFlags flags);

/// Draws the triangle of a menu button: carved into the surface, in steps of
/// whole pixels.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw, in the middle; the triangle is not larger.
/// \param direction Where it points: up, down, left or right.
/// \param shades The colors of the surface.
/// \param half The pixels beside the one in the middle of its base, 3 in
/// OPEN LOOK.
void draw_carved_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                       ArrowDirection direction, const Shades& shades,
                       float half);

/// Draws the bar that fills a slider or a gauge: the color with a line of light
/// along it.
/// \param canvas The canvas to draw on.
/// \param rect The bar.
/// \param color Its color.
/// \param shine The color of the line.
/// \param orientation The direction the bar runs in.
void draw_filling(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const gfx::Color& color, const gfx::Color& shine,
                  layout::Orientation orientation);

/// \param length A length at the font size OPEN LOOK was measured with.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param palette The palette drawn with.
/// \return The shades of windows and controls.
[[nodiscard]] Shades panel_shades(const Palette& palette);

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

/// Draws the check mark.
/// \param canvas The canvas to draw on.
/// \param box The check box, 13 pixels: the mark reaches 2 over its edge above
/// and at the right.
/// \param color The mark's color.
void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color);

}  // namespace openlooklook::details
