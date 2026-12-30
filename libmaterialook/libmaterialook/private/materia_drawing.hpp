// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libmaterialook/private/materia_colors.hpp>
#include <libmaterialook/private/materia_control_look.hpp>

#include <liblookcommon/drawing.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>
#include <optional>

namespace materialook::details {

using lookcommon::band_of;
using lookcommon::draw_lines;
using lookcommon::has_area;
using lookcommon::inner_radii;
using lookcommon::inset_sides;
using lookcommon::radii_of;
using lookcommon::shows_focus;
using lookcommon::square_in;

/// The width of the theme's borders and separators.
inline constexpr float line_width = 1;
/// The radius of the corners of buttons, fields, menus and tool tips.
inline constexpr float corner_radius = 4;

// The theme mixes its grays from black, in the dark variant from white. The
// opacities several controls share (docs/materia-look.md):
inline constexpr float divider_opacity = 0.12F;   ///< Lines, empty bars.
inline constexpr float hover_opacity = 0.08F;     ///< Under the mouse.
inline constexpr float wave_opacity = 0.12F;      ///< More when pressed.
inline constexpr float disabled_opacity = 0.38F;  ///< Disabled text.
inline constexpr float inactive_opacity = 0.26F;  ///< Grooves, disabled marks.
inline constexpr float hint_opacity = 0.6F;       ///< Signs and minor text.

/// \param palette The palette drawn with.
/// \param opacity An opacity, 0 to 1.
/// \return The variant's black or white in that opacity.
[[nodiscard]] gfx::Color ink(const Palette& palette, float opacity);

/// \param palette The palette drawn with.
/// \param opacity An opacity, 0 to 1.
/// \return What ink() is on the window: an opaque color.
[[nodiscard]] gfx::Color gray(const Palette& palette, float opacity);

/// \param one An opacity.
/// \param other That of the layer over it.
/// \return The opacity of both together.
constexpr float both(float one, float other) {
  return 1 - ((1 - one) * (1 - other));
}

/// \param flags The state of a control.
/// \param hovered The opacity it has under the mouse and with the focus.
/// \return The opacity of the veil over it: nothing at rest or disabled.
[[nodiscard]] float veil_opacity(ControlStateFlags flags, float hovered);

/// \param length A length at the theme's font size.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param palette The palette drawn with.
/// \return The accent color.
[[nodiscard]] gfx::Color accent_of(const Palette& palette);

/// \param rect A rectangle.
/// \return \a rect rounded by half its smaller side.
[[nodiscard]] gfx::RRect capsule_of(const gfx::Rect& rect);

/// \param palette The palette drawn with.
/// \param color An opaque color.
/// \param opacity What is left of it.
/// \return \a color as something disabled shows it on the window.
[[nodiscard]] gfx::Color faded(const Palette& palette, const gfx::Color& color,
                               float opacity);

/// Draws the round veil around a check box, a switch's or a slider's thumb that
/// is under the mouse, pressed or has the focus.
/// \param canvas The canvas to draw on.
/// \param palette The palette drawn with.
/// \param area Its square.
/// \param flags The control's state.
/// \param accented Whether it has the accent, as around what is on.
void draw_halo(gfx::Canvas& canvas, const Palette& palette,
               const gfx::Rect& area, ControlStateFlags flags, bool accented);

/// Draws Materia's arrow, a filled triangle, in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's opaque color.
/// \param half Half the length of the arrow's base.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half);

/// The \a half of draw_arrow() in the theme's controls.
inline constexpr float arrow_half = 5;

/// The width and height of a check box and a radio button in the theme, with
/// the room around its shape.
inline constexpr float mark_size = 24;

/// The signs in check boxes and radio buttons.
enum class Sign : std::uint8_t {
  check,  ///< The check mark.
  dot,    ///< The disk in a radio button.
  bar     ///< The line of a check box between on and off.
};

/// What a check box or radio button shows.
struct Mark {
  bool is_round = false;     ///< Whether it is a radio button.
  std::optional<Sign> sign;  ///< Its sign; std::nullopt for an empty one.
  bool is_disabled = false;  ///< Whether it is disabled.
};

/// Draws a check box or radio button.
/// \param canvas The canvas to draw on.
/// \param palette The palette drawn with.
/// \param box The control's square, mark_size wide in the theme.
/// \param below The opaque color below it, which the sign of a check box
/// shows.
/// \param mark What to draw.
void draw_mark_box(gfx::Canvas& canvas, const Palette& palette,
                   const gfx::Rect& box, const gfx::Color& below,
                   const Mark& mark);

}  // namespace materialook::details
