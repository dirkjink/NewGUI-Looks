// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libopenboxlook/private/openbox_colors.hpp>
#include <libopenboxlook/private/openbox_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <array>
#include <span>
#include <string_view>

namespace openboxlook::details {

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

/// The two ends of a surface, which gets darker from above to below.
struct Ends {
  gfx::Color top{};
  gfx::Color bottom{};
};

/// The colors of what is active.
struct Accent {
  Ends face{};           ///< The title bar, and what is on.
  Ends chosen{};         ///< The chosen item of a menu, lighter downwards.
  gfx::Color pressed{};  ///< A button while it is pressed.
  gfx::Color text{};     ///< Text and signs on all of them.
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
/// \return The surface of a title bar without the focus.
[[nodiscard]] Ends face_of(const Theme& theme);

/// \param theme The colors drawn with.
/// \return The surface of the handle below a window without the focus.
[[nodiscard]] Ends handle_of(const Theme& theme);

/// \param palette The palette drawn with.
/// \return The color of the line that shows the focus.
[[nodiscard]] gfx::Color focus_color_of(const Palette& palette);

/// \param theme The colors drawn with.
/// \param flags The state of a control.
/// \return The color of its text: gray when it is disabled.
[[nodiscard]] gfx::Color text_color_of(const Theme& theme,
                                       ControlStateFlags flags);

/// \param rect A rectangle.
/// \param ends The colors of its uppermost and below its lowest row, as Openbox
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

/// Draws the panel of a menu, of which buttons are made too: one color in a
/// line, with a light edge above and at the left and a dark one on the other
/// sides.
/// \param canvas The canvas to draw on.
/// \param rect Its place, with the line.
/// \param theme The colors drawn with.
/// \param borders The sides with a line.
void draw_raised(gfx::Canvas& canvas, const gfx::Rect& rect, const Theme& theme,
                 BorderFlags borders = ngui::look::all_borders);

/// Draws what is pressed: one color, a darker line above and at the left and a
/// lighter one on the other sides.
/// \param canvas The canvas to draw on.
/// \param rect Its place, inside the line around it.
/// \param color Its color.
void draw_pressed(gfx::Canvas& canvas, const gfx::Rect& rect,
                  const gfx::Color& color);

/// \param length A length at the font size of 12 pixels.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param text The text system with the plain font in use.
/// \return How much larger than 12 pixels that font is.
[[nodiscard]] float scale_of(const text::TextSystem& text);

/// Draws the arrow of a submenu in the middle of \a rect: four steps of a
/// pixel.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones are plain triangles
/// that point into the corner.
/// \param color The arrow's color.
/// \param scale How much larger than measured it is.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float scale);

/// The sign of the button that closes a window; here also the mark of what is
/// checked.
inline constexpr std::array<std::string_view, 7> cross_rows{
    {"##...##", "###.###", ".#####.", "..###..", ".#####.", "###.###",
     "##...##"}};

/// \param rows A pattern, all rows of the same length.
/// \return How many pixels it is wide and high.
[[nodiscard]] gfx::Size size_of(std::span<const std::string_view> rows);

}  // namespace openboxlook::details
