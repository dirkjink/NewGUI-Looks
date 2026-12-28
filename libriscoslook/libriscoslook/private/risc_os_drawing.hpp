// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libriscoslook/private/risc_os_colors.hpp>
#include <libriscoslook/private/risc_os_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>

namespace riscoslook::details {

/// The width of the lines.
inline constexpr float line_width = 1;
/// The width of an edge.
inline constexpr float edge_width = 2 * line_width;

/// The edges of the look, of which the part above and at the left has another
/// color than that below and at the right.
enum class Edge : std::uint8_t {
  raised,  ///< Light and dark.
  sunken,  ///< Dark and light: what is pressed, on or shows a value.
};

/// Draws the edge of a surface.
/// \param canvas The canvas to draw on.
/// \param rect The surface; on return the area inside the edge.
/// \param shades Its colors.
/// \param edge Which edge.
/// \param borders The sides to draw.
/// \param width Its width in lines, 1 or 2.
void draw_edge(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
               Edge edge, BorderFlags borders = ngui::look::all_borders,
               std::int32_t width = 2);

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

/// Draws a round surface, or one with round ends.
/// \param canvas The canvas to draw on.
/// \param rect The surface.
/// \param shades The colors of what it is made of.
/// \param edge Its edge.
/// \param color The color inside.
/// \param width The width of the edge.
void draw_round(gfx::Canvas& canvas, const gfx::Rect& rect,
                const Shades& shades, Edge edge, const gfx::Color& color,
                float width = edge_width);

/// Draws a piece of a window's frame: a button, the title bar or a thumb.
/// \param canvas The canvas to draw on.
/// \param rect The piece.
/// \param slab Its colors.
/// \param pressed Whether it is pressed.
void draw_slab(gfx::Canvas& canvas, const gfx::Rect& rect, const Slab& slab,
               bool pressed);

/// Draws an etched line around \a rect, as around a group: a sunken edge and a
/// raised one in it.
/// \param canvas The canvas to draw on.
/// \param rect The area; on return what is inside the lines.
/// \param shades The colors of the surface below.
/// \param width The width of each edge in lines.
/// \param borders The sides to draw.
void draw_etched(gfx::Canvas& canvas, gfx::Rect& rect, const Shades& shades,
                 std::int32_t width = 2,
                 BorderFlags borders = ngui::look::all_borders);

/// Draws the sign of the focus, a line around \a rect.
/// \param context What to draw with.
/// \param rect The area inside the control's edge.
/// \param flags Its state: nothing is drawn unless it shows the focus.
void draw_focus(DrawContext& context, const gfx::Rect& rect,
                ControlStateFlags flags);

/// Draws the triangle of a scroll bar's button, in steps of whole pixels: a
/// dark edge at the left and a light one at the right.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw, in the middle; the triangle is not larger.
/// \param direction Where it points: up, down, left or right.
/// \param slab The colors of the button.
/// \param half The pixels beside the one in the middle of its base.
void draw_carved_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                       ArrowDirection direction, const Slab& slab, float half);

/// Draws the frame of a slider or progress bar, whose filled part is \a bar:
/// sunken, with the window's color around the bar.
/// \param canvas The canvas to draw on.
/// \param bar The bar.
/// \param shades The colors of the surface below.
/// \param color The color of the bar where it is not filled.
/// \param margin The room between the bar and the edge.
void draw_trough(gfx::Canvas& canvas, const gfx::Rect& bar,
                 const Shades& shades, const gfx::Color& color, float margin);

/// Fills \a rect if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param color Its color.
void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color);

/// \param length A length at the font size RISC OS was measured with.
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

/// \param shades The shades of windows.
/// \param strength How far it is from the surface, from 0 to 1.
/// \return The gray of a triangle or sign, on a dark surface a light one.
[[nodiscard]] gfx::Color sign_gray(const Shades& shades,
                                   float strength = 0.46F);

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

/// Draws the check mark.
/// \param canvas The canvas to draw on.
/// \param box The check box.
/// \param color The mark's color.
void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color);

}  // namespace riscoslook::details
