// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libnextsteplook/private/nextstep_colors.hpp>
#include <libnextsteplook/private/nextstep_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>

namespace nextsteplook::details {

using lookcommon::band_of;
using lookcommon::box_in;
using lookcommon::draw_lines;
using lookcommon::fill;
using lookcommon::has_area;
using lookcommon::inset_sides;
using lookcommon::shows_focus;

/// The width of NeXTSTEP's lines.
inline constexpr float line_width = 1;
/// The edge of a control: two lines.
inline constexpr float control_inset = 2 * line_width;

/// Whether light falls on a surface's upper left edge or on the other one.
enum class Relief : std::uint8_t {
  raised,  ///< Stands out: light above and at the left.
  sunken   ///< Lies deeper: dark above and at the left.
};

/// Draws the edge of a surface: a line above and at the left in one color, one
/// below and at the right in the other.
/// \param canvas The canvas to draw on.
/// \param rect The surface; on return the area inside the lines.
/// \param shades Its colors.
/// \param relief Whether it is raised.
/// \param borders The sides to draw.
void draw_edge(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
               Relief relief, BorderFlags borders = ngui::look::all_borders);

/// Fills \a rect with a color and draws its edge.
/// \param canvas The canvas to draw on.
/// \param rect The surface; on return the area inside its edge.
/// \param shades The colors of what it is made of.
/// \param relief Whether it is raised.
/// \param color The color inside.
/// \param borders The sides with an edge.
void draw_surface(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                  Relief relief, const gfx::Color& color,
                  BorderFlags borders = ngui::look::all_borders);

/// Draws the two lines around a control: raised, a black one below and at the
/// right and an edge inside it; sunken, a dark and a light one and \a deep
/// inside them.
/// \param canvas The canvas to draw on.
/// \param rect The control; on return the area inside control_inset.
/// \param relief Whether it is raised.
/// \param deep The color of a sunken edge's inner line.
/// \param outer The color of its outer one, which tells the focus.
/// \param borders The sides to draw.
void draw_control_edge(gfx::Canvas& canvas, gfx::Rect& rect, Relief relief,
                       const gfx::Color& deep = black,
                       const gfx::Color& outer = dark_gray,
                       BorderFlags borders = ngui::look::all_borders);

/// Fills \a rect and draws the raised or sunken edge of a control.
/// \param canvas The canvas to draw on.
/// \param rect The control; on return the area inside its edge.
/// \param relief Whether it is raised.
/// \param color The color inside.
/// \param borders The sides with an edge.
void draw_control(gfx::Canvas& canvas, gfx::Rect& rect, Relief relief,
                  const gfx::Color& color,
                  BorderFlags borders = ngui::look::all_borders);

/// Draws an etched line around \a rect: a dark line and a light one in it.
/// \param canvas The canvas to draw on.
/// \param rect The area; on return what is inside the lines.
/// \param shades The colors of the surface below.
/// \param borders The sides to draw.
void draw_etched(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                 BorderFlags borders = ngui::look::all_borders);

/// Draws the dotted line of the focus along the inside of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param color The dots' color.
void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color);

/// \param length A length at the font size NeXTSTEP was measured with.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param palette The palette drawn with.
/// \return The shades of windows and controls.
[[nodiscard]] Shades panel_shades(const Palette& palette);

/// Draws a full arrow in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's color.
/// \param side The length of its base and its height.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float side);

/// Draws an arrow that is an edge alone, as on the items of submenus.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points.
/// \param shades The colors of the edge, sunk into the surface.
/// \param side The length of its base and its height.
void draw_edged_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                      ArrowDirection direction, const Shades& shades,
                      float side);

/// Draws the check mark of check boxes and menus.
/// \param canvas The canvas to draw on.
/// \param box The square around it, 15 pixels in NeXTSTEP.
/// \param color The mark's color.
/// \param light The color at its left, where light falls on its edge; none
/// without one.
void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color, const gfx::Color* light = nullptr);

}  // namespace nextsteplook::details
