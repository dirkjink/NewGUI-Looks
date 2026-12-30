// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libfluxboxlook/private/fluxbox_colors.hpp>
#include <libfluxboxlook/private/fluxbox_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

namespace fluxboxlook::details {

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

/// What is pressed, and the signs on it, also in dark colors.
inline constexpr gfx::Color pressed_color = hex(0x405060);
inline constexpr gfx::Color pressed_text = hex(0xD6D7E7);

/// The two ends of a surface, which gets darker from above to below.
struct Ends {
  gfx::Color top{};
  gfx::Color bottom{};
};

/// The colors of what is active.
struct Accent {
  Ends face{};
  gfx::Color text{};
};

/// \param palette The palette drawn with.
/// \return The colors to draw with.
[[nodiscard]] Theme theme_of(const Palette& palette);

/// \param palette The palette drawn with.
/// \return The colors of title bars, of what is chosen or on.
[[nodiscard]] Accent accent_of(const Palette& palette);

/// \param palette The palette drawn with.
/// \param color The color a progress bar or a slider has to have.
/// \return The surface for it: that of what is active for the accent.
[[nodiscard]] Ends ends_of(const Palette& palette, const gfx::Color& color);

/// \param theme The colors drawn with.
/// \return The surface of what is not active.
[[nodiscard]] Ends face_of(const Theme& theme);

/// \param palette The palette drawn with.
/// \return The color of the line that shows the focus.
[[nodiscard]] gfx::Color focus_color_of(const Palette& palette);

/// \param theme The colors drawn with.
/// \param flags The state of a control.
/// \return The color of its text: gray when it is disabled.
[[nodiscard]] gfx::Color text_color_of(const Theme& theme,
                                       ControlStateFlags flags);

/// \param rect A rectangle.
/// \param ends The colors of its uppermost and below its lowest row, as Fluxbox
/// divides them.
/// \return The paint that gets from the one to the other.
[[nodiscard]] gfx::Paint gradient(const gfx::Rect& rect, const Ends& ends);

/// Draws a surface in a line.
/// \param canvas The canvas to draw on.
/// \param rect Its place, with the line.
/// \param theme The colors drawn with.
/// \param face Its two ends.
/// \param borders The sides with a line.
void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
              const Ends& face, BorderFlags borders = ngui::look::all_borders);

/// Draws what is pressed: one color, a darker line above and at the left and a
/// lighter one on the other sides.
/// \param canvas The canvas to draw on.
/// \param rect Its place, inside the line around it.
void draw_pressed(gfx::Canvas& canvas, const gfx::Rect& rect);

/// \param length A length at the font size of 12 pixels.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param text The text system with the plain font in use.
/// \return How much larger than 12 pixels that font is.
[[nodiscard]] float scale_of(const text::TextSystem& text);

/// Draws the arrow of Fluxbox's bar in the middle of \a rect: three steps of
/// two pixels.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones are plain triangles
/// that point into the corner.
/// \param color The arrow's color.
/// \param scale How much larger than measured it is.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float scale);

/// Draws the sign of a submenu in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw.
/// \param color The sign's color.
/// \param scale How much larger than measured it is.
void draw_bullet(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& color, float scale);

}  // namespace fluxboxlook::details
