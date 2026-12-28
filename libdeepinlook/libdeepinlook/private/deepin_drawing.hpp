// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libdeepinlook/private/deepin_colors.hpp>
#include <libdeepinlook/private/deepin_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>
#include <optional>

namespace deepinlook::details {

/// The width of the theme's lines.
inline constexpr float line_width = 1;
/// The radius of the corners of buttons, fields, tabs, groups and selections.
inline constexpr float corner_radius = 8;
/// The sign of the keyboard focus lies at the inside of a control's edge: a
/// ring, a gap, and then the control's surface, this far from the edge.
inline constexpr float ring_width = 2;
inline constexpr float focus_inset = 3;

// Colors several controls share (docs/deepin-look.md)
inline constexpr Shade disabled_text{.light = hex(0x959595),
                                     .dark = hex(0x7C7C7C)};
/// The lines around lists and between the parts of a page.
inline constexpr Shade page_line{.light = hex(0xE3E3E3), .dark = hex(0x414141)};
/// The surface of a group.
inline constexpr Shade group_fill{.light = hex(0xF1F1F1),
                                  .dark = hex(0x2F2F2F)};
/// What the border of a button is over its surface.
inline constexpr Shade border_veil{.light = hex(0x000000, 0.047F),
                                   .dark = hex(0xFFFFFF, 0.098F)};
/// The groove of a switch.
inline constexpr Shade groove_fill{.light = hex(0xC6C6C6),
                                   .dark = hex(0x515151)};

/// A surface as the theme shades it: a vertical gradient.
struct Face {
  gfx::Color from{};  ///< At the top.
  gfx::Color to{};    ///< At the bottom.
};

/// A Face in Deepin's light and dark variant.
struct FaceShade {
  Shade from{};  ///< Face::from.
  Shade to{};    ///< Face::to.

  /// \param palette The palette drawn with.
  /// \return The surface of the variant \a palette belongs to.
  [[nodiscard]] Face for_palette(const Palette& palette) const;
};

/// A Face in tones of the accent.
struct FaceTones {
  Tone from{};  ///< Face::from.
  Tone to{};    ///< Face::to.

  /// \param palette The palette drawn with.
  /// \return The surface in the palette's accent.
  [[nodiscard]] Face for_palette(const Palette& palette) const;
};

/// \param color A color.
/// \return A surface of that color alone.
[[nodiscard]] constexpr Face plain_face(const gfx::Color& color) {
  return {.from = color, .to = color};
}

/// \param rect The area the gradient is for.
/// \param face The colors at its top and bottom.
/// \return A paint that goes from one to the other.
[[nodiscard]] gfx::Paint falling_paint(const gfx::Rect& rect, const Face& face);

/// Draws a surface.
/// \param canvas The canvas to draw on.
/// \param shape The surface's outline.
/// \param face Its colors.
void draw_face(gfx::Canvas& canvas, const gfx::RRect& shape, const Face& face);

/// \param length A length at the theme's font size.
/// \param text The text system with the plain font in use.
/// \return \a length for that font, whole pixels.
[[nodiscard]] float scaled(float length, const text::TextSystem& text);

/// \param rect A rectangle.
/// \return Whether there is anything to draw in \a rect: it is finite and not
/// empty. Views hand over whatever their layout gave.
[[nodiscard]] bool has_area(const gfx::Rect& rect);

/// \param palette The palette drawn with.
/// \return The accent color.
[[nodiscard]] gfx::Color accent_of(const Palette& palette);

/// \param palette The palette drawn with.
/// \param color The accent or a tone of it.
/// \return The color of what is disabled, as it looks on the window.
[[nodiscard]] gfx::Color faded(const Palette& palette, const gfx::Color& color);

/// \param palette The palette drawn with.
/// \return The color of text and signs on a faded() accent.
[[nodiscard]] gfx::Color faded_text(const Palette& palette);

/// \param rect A rectangle.
/// \return \a rect rounded by half its smaller side.
[[nodiscard]] gfx::RRect capsule_of(const gfx::Rect& rect);

/// \param rect A rectangle.
/// \param thickness How thick the band is, at most as \a rect.
/// \param orientation The direction the band runs in.
/// \return A band in the middle of \a rect, from end to end.
[[nodiscard]] gfx::Rect band_of(const gfx::Rect& rect, float thickness,
                                layout::Orientation orientation);

/// \param rect A rectangle.
/// \param side The side of the square, at most as \a rect has room for.
/// \return A square in the middle of \a rect.
[[nodiscard]] gfx::Rect square_in(const gfx::Rect& rect, float side);

/// \param rect A rectangle.
/// \param by How far to move the sides in \a borders inwards.
/// \param borders The sides to move.
/// \return The smaller rectangle.
[[nodiscard]] gfx::Rect inset_sides(const gfx::Rect& rect, float by,
                                    BorderFlags borders);

/// \param radii The radii of a rounded rectangle.
/// \param by How far inside it the wanted one lies.
/// \return The radii there; a square corner stays square.
[[nodiscard]] gfx::Radii inner_radii(const gfx::Radii& radii, float by);

/// Draws a line on each side of \a rect in \a borders.
/// \param canvas The canvas to draw on.
/// \param rect The rectangle; on return the area inside the lines.
/// \param color The lines' color.
/// \param borders The sides to draw.
void draw_lines(gfx::Canvas& canvas, gfx::Rect& rect, const gfx::Color& color,
                BorderFlags borders);

/// \param flags The state of a control.
/// \return Whether it shows the keyboard focus.
[[nodiscard]] bool shows_focus(ControlStateFlags flags);

/// Draws a surface with a border of its own color under a veil. Where a side is
/// not in \a borders the surface goes on in what lies beside it.
/// \param canvas The canvas to draw on.
/// \param shape The outline.
/// \param face The surface.
/// \param veil What the border has over the surface's color.
/// \param borders The sides with a border.
void draw_box(gfx::Canvas& canvas, const gfx::RRect& shape, const Face& face,
              const gfx::Color& veil,
              BorderFlags borders = ngui::look::all_borders);

/// The radii of a box: \a radius, but square at both ends of a side that is
/// not in \a borders.
/// \param radius The radius of the round corners.
/// \param borders The sides with a border.
/// \return The radii.
[[nodiscard]] gfx::Radii radii_of(float radius, BorderFlags borders);

/// Draws the sign of the keyboard focus: a ring at the inside of a control's
/// edge, and a gap in the color of documents between it and the surface.
/// \param canvas The canvas to draw on.
/// \param palette The palette drawn with.
/// \param shape The control's outline.
/// \param ring The ring's color.
/// \param face The control's surface; std::nullopt for none.
void draw_focused(gfx::Canvas& canvas, const Palette& palette,
                  const gfx::RRect& shape, const gfx::Color& ring,
                  const std::optional<Face>& face);

/// Draws Deepin's arrow, a filled triangle, in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's opaque color.
/// \param half Half the length of the arrow's base.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half);

/// The \a half of draw_arrow() in the theme's controls.
inline constexpr float arrow_half = 5.5F;

/// The width and height of a check box and a radio button in the theme.
inline constexpr float mark_size = 16;

/// Draws the theme's check mark.
/// \param canvas The canvas to draw on.
/// \param box The square of a check box; the mark sticks out at the right top.
/// \param color The mark's opaque color.
void draw_check(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color);

}  // namespace deepinlook::details
