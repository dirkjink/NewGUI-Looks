// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libplan9look/private/plan9_colors.hpp>
#include <libplan9look/private/plan9_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

namespace plan9look::details {

using lookcommon::band_of;
using lookcommon::box_in;
using lookcommon::draw_lines;
using lookcommon::fill;
using lookcommon::has_area;
using lookcommon::inset_sides;
using lookcommon::line_height;
using lookcommon::shows_focus;

/// The width of the border of a control.
inline constexpr float line_width = 1;
/// The width of the line the focus adds within it.
inline constexpr float focus_width = 2;
/// From the edge of a control to what it shows.
inline constexpr float control_inset = line_width + focus_width;
/// The same in text fields, which show the focus by their cursor alone.
inline constexpr float field_inset = 2;

/// \param palette The palette drawn with.
/// \return The colors that do not follow the accent.
[[nodiscard]] const Theme& theme_of(const Palette& palette);

/// \param palette The palette drawn with.
/// \param flags The state of a control.
/// \return The color of its lines: gray when it is disabled.
[[nodiscard]] gfx::Color line_color(const Palette& palette,
                                    ControlStateFlags flags);

/// \param palette The palette drawn with.
/// \return The accent color: that of the frames of windows and of the focus.
[[nodiscard]] gfx::Color accent_of(const Palette& palette);

/// \param length A length at the font size of 12 pixels.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// Draws a full arrow in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's color.
/// \param side The length of its base; it is half as high.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float side);

/// Draws the cross of a check box, 10 pixels wide in one of 16.
/// \param canvas The canvas to draw on.
/// \param box The place of the check box.
/// \param color The cross's color.
void draw_cross(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color);

}  // namespace plan9look::details
