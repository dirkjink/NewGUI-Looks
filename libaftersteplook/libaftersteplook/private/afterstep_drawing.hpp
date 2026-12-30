// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libaftersteplook/private/afterstep_colors.hpp>
#include <libaftersteplook/private/afterstep_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <array>

namespace aftersteplook::details {

using lookcommon::band_of;
using lookcommon::box_in;
using lookcommon::draw_lines;
using lookcommon::draw_pattern;
using lookcommon::fill;
using lookcommon::has_area;
using lookcommon::inset_sides;
using lookcommon::line_height;
using lookcommon::shows_focus;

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

/// A surface: its two ends, and its edges, which are lit from the left and
/// above.
struct Face {
  gfx::Color from{};
  gfx::Color to{};
  gfx::Color high{};
  gfx::Color low{};
  /// Whether it gets from the one end to the other from the left to the right;
  /// otherwise from its left upper corner to its right lower one.
  bool level = false;
  /// Whether it has edges.
  bool raised = true;
  /// How much of the dark edge is in the three rows above it, from the upper
  /// one on.
  std::array<float, 3> fading{0, 0.125F, 0.25F};
};

/// \param color A color.
/// \return The surface of title bars in it.
[[nodiscard]] Face title_face(const gfx::Color& color);

/// \param color A color.
/// \return The surface of the bar below a window in it.
[[nodiscard]] Face bar_face(const gfx::Color& color);

/// \param color A color.
/// \return The surface of menus in it.
[[nodiscard]] Face menu_face(const gfx::Color& color);

/// \param color A color.
/// \return The surface of the chosen item of a menu in it.
[[nodiscard]] Face chosen_face(const gfx::Color& color);

/// \param color A color.
/// \return The surface of a pressed button in it.
[[nodiscard]] Face pressed_face(const gfx::Color& color);

/// \param color A color.
/// \return A surface that has the color from end to end, with edges.
[[nodiscard]] Face plain_face(const gfx::Color& color);

/// The colors of what is active.
struct Accent {
  gfx::Color color{};
  gfx::Color text{};
};

/// \param palette The palette drawn with.
/// \return The colors to draw with.
[[nodiscard]] Theme theme_of(const Palette& palette);

/// \param palette The palette drawn with.
/// \return The colors of title bars, of what is chosen or on.
[[nodiscard]] Accent accent_of(const Palette& palette);

/// \param palette The palette drawn with.
/// \return The color of marks, and of the line that shows the focus on
/// windows and fields.
[[nodiscard]] gfx::Color mark_color_of(const Palette& palette);

/// \param theme The colors drawn with.
/// \param flags The state of a control.
/// \return The color of its text on the window: gray when it is disabled.
[[nodiscard]] gfx::Color text_color_of(const Theme& theme,
                                       ControlStateFlags flags);

/// Draws a surface without a line.
/// \param canvas The canvas to draw on.
/// \param rect Its place.
/// \param face Its colors.
void draw_face(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face);

/// Draws a surface in a line.
/// \param canvas The canvas to draw on.
/// \param rect Its place, with the line.
/// \param face Its colors.
/// \param borders The sides with a line.
void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Face& face,
              BorderFlags borders = ngui::look::all_borders);

/// \param length A length at the font size of 12 pixels.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param text The text system with the plain font in use.
/// \return How much larger than 12 pixels that font is.
[[nodiscard]] float scale_of(const text::TextSystem& text);

/// Draws an arrow in the middle of \a rect, that of the button at the left of
/// AfterStep's title bars: steps of one pixel.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones are plain triangles
/// that point into the corner.
/// \param color The arrow's color.
/// \param scale How much larger than measured it is.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float scale);

/// Draws the sign of a submenu in the middle of \a rect: two dots.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param scale How much larger than measured it is.
void draw_dots(gfx::Canvas& canvas, const gfx::Rect& rect, float scale);

}  // namespace aftersteplook::details
