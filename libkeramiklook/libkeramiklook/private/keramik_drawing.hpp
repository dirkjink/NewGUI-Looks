// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libkeramiklook/private/keramik_colors.hpp>
#include <libkeramiklook/private/keramik_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

namespace keramiklook::details {

/// The width of the lines.
inline constexpr float line_width = 1;
/// The width of a check box with its shadow, which its check mark is drawn for.
inline constexpr float check_box_size = 17;
/// The room for the shadow at the right and below.
inline constexpr float shadow_size = 2;

/// How round the corners of controls are.
inline constexpr float corner_radius = 4;

/// Fills \a rect if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param paint Its color or gradient.
void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Paint& paint);

/// Fills \a rect if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle.
/// \param color Its color.
void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color);

/// \param borders The sides with a line.
/// \param radius How round the corners are.
/// \return The radii: a corner is round if both of its sides have a line.
[[nodiscard]] gfx::Radii radii_of(BorderFlags borders,
                                  float radius = corner_radius);

/// Fills a box with round corners if there is anything of it.
/// \param canvas The canvas to draw on.
/// \param rect The box.
/// \param radii The radii of its corners.
/// \param paint Its color or gradient.
void fill_round(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Radii& radii, const gfx::Paint& paint);

/// Fills a box with round corners and draws its line.
/// \param canvas The canvas to draw on.
/// \param rect The box; on return the area inside the line.
/// \param line The line's color.
/// \param inside What it is filled with.
/// \param borders The sides with a line.
/// \param radius How round its corners are.
void draw_box(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& line,
              const gfx::Paint& inside,
              BorderFlags borders = ngui::look::all_borders,
              float radius = corner_radius);

/// \param rect A rectangle.
/// \param side One of its sides.
/// \param from The distance from \a side at which the strip begins.
/// \param to The one at which it ends, at most at the other side.
/// \return The strip along \a side.
[[nodiscard]] gfx::Rect strip_of(const gfx::Rect& rect, Border side, float from,
                                 float to);

/// Draws a shining surface.
/// \param canvas The canvas to draw on.
/// \param rect The surface.
/// \param glaze What it is made of.
/// \param shine Its tones.
/// \param side The lit side, at which the tones begin.
/// \param radii How round its corners are.
void draw_shine(gfx::Canvas& canvas, const gfx::Rect& rect, const Glaze& glaze,
                const Shine& shine, Border side = Border::top,
                const gfx::Radii& radii = {});

/// How something raised looks.
struct Raised {
  Glaze glaze{};               ///< What it is made of.
  Shine shine{};               ///< Its tones.
  Border side = Border::top;   ///< The lit side: the top or the left.
  float shadow = shadow_size;  ///< How far its shadow reaches: 2, pressed 1.
  float line = 0.19F;          ///< How dark the line opposite the light is.
  float radius = corner_radius;
  bool hollows = true;  ///< Whether there are hollows along its ends.
};

/// \param rect The place of something raised.
/// \param borders The sides with an edge.
/// \return The place without the room for the shadow.
[[nodiscard]] gfx::Rect body_of(const gfx::Rect& rect,
                                BorderFlags borders = ngui::look::all_borders);

/// Draws something raised with its shadow: it has no line at the lit side,
/// lines that get darker at the ends and a dark one at the other side.
/// \param canvas The canvas to draw on.
/// \param rect Its place with the room for the shadow; on return the area
/// inside its lines.
/// \param panel The window's color.
/// \param raised How it looks.
/// \param borders The sides with an edge.
void draw_raised(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& panel,
                 const Raised& raised,
                 BorderFlags borders = ngui::look::all_borders);

/// Draws the lines of a field, a list or a page: one color above and at the
/// left, another below and at the right.
/// \param canvas The canvas to draw on.
/// \param rect The area; on return the one inside the lines.
/// \param above The color above and at the left.
/// \param below The color below and at the right.
/// \param borders The sides to draw.
void draw_sunken_lines(gfx::Canvas& canvas, gfx::Rect& rect,
                       const gfx::Color& above, const gfx::Color& below,
                       BorderFlags borders = ngui::look::all_borders);

/// Draws the sign of the focus: every other pixel along the inside of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect The area.
/// \param color The dots' color.
void draw_dotted(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color);

/// \param length A length in Keramik.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param rect A rectangle.
/// \return Whether there is anything to draw in \a rect: it is finite and not
/// empty. Views hand over whatever their layout gave.
[[nodiscard]] bool has_area(const gfx::Rect& rect);

/// \param palette The palette drawn with.
/// \return The colors of windows and controls.
[[nodiscard]] Theme theme_of(const Palette& palette);

/// \param rect A rectangle.
/// \param thickness How thick the band is, at most as \a rect.
/// \param orientation The direction the band runs in.
/// \return A band in the middle of \a rect, from end to end.
[[nodiscard]] gfx::Rect band_of(const gfx::Rect& rect, float thickness,
                                layout::Orientation orientation);

/// \param rect A rectangle.
/// \param size The size of the box, at most as \a rect has room for.
/// \param whole Whether it begins on whole pixels.
/// \return A box in the middle of \a rect.
[[nodiscard]] gfx::Rect box_in(const gfx::Rect& rect, gfx::Size size,
                               bool whole = true);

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
/// \param thickness How thick they are.
void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders = ngui::look::all_borders,
                float thickness = line_width);

/// \param flags The state of a control.
/// \return Whether it shows the keyboard focus.
[[nodiscard]] bool shows_focus(ControlStateFlags flags);

/// Draws an arrow in the middle of \a rect, twice as wide as deep.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's color.
/// \param depth Its height from base to tip.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float depth);

/// Draws an arrow with a stem in the middle of \a rect, 9 x 8 units.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; nothing if there is no room.
/// \param direction Where the arrow points; diagonal ones point down.
/// \param color The arrow's color.
/// \param unit The size of a unit.
void draw_stem_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                     ArrowDirection direction, const gfx::Color& color,
                     float unit = 1);

/// Draws the mark of a check box, a cross.
/// \param canvas The canvas to draw on.
/// \param origin The upper left corner of a check box, check_box_size units
/// wide.
/// \param unit The size of a unit.
/// \param color The mark's color.
void draw_check(gfx::Canvas& canvas, const gfx::Point& origin, float unit,
                const gfx::Color& color);

/// Draws the mark of a menu's item, a tick 8 x 7 units.
/// \param canvas The canvas to draw on.
/// \param origin Its upper left corner.
/// \param unit The size of a unit.
/// \param color The mark's color.
void draw_tick(gfx::Canvas& canvas, const gfx::Point& origin, float unit,
               const gfx::Color& color);

}  // namespace keramiklook::details
