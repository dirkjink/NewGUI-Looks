// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liboxygenlook/private/oxygen_colors.hpp>
#include <liboxygenlook/private/oxygen_control_look.hpp>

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

namespace oxygenlook::details {

/// The width of the theme's lines.
inline constexpr float line_width = 1;
/// The radius of the corners of buttons and of what they lie on.
inline constexpr float corner_radius = 3.5F;
/// What a raised control keeps around its surface for its shadow, or for the
/// glow that takes its place.
inline constexpr float slab_room = 3;
/// What lies between the edge of a raised control and its content: that room
/// and the line of light.
inline constexpr float slab_inset = slab_room + line_width;

// Colors several controls share (docs/oxygen-look.md)
inline constexpr Shade disabled_text{.light = hex(0x908C8B),
                                     .dark = hex(0x6D6460)};
inline constexpr Shade disabled_label{.light = hex(0x969390),
                                      .dark = hex(0x786F6A)};
/// The bottom of grooves and of controls that are on.
inline constexpr Shade groove_fill{.light = hex(0xB2AAA6),
                                   .dark = hex(0x211F1E)};
/// The line of light below what is sunk into the window.
inline constexpr Shade edge_light{.light = hex(0xE9E6E5),
                                  .dark = hex(0x3A3735)};
/// The light below arrows and signs.
inline constexpr Shade sign_light{.light = hex(0xFCFBFB),
                                  .dark = hex(0x524C48)};
/// What glows under the mouse and with the keyboard focus.
inline constexpr Tint hover_glow{
    .own = {.light = hex(0x6ED6FF), .dark = hex(0xFFE5D0)},
    .light = {.lightness = 1.221F, .saturation = 1.279F},
    .dark = {.lightness = 1.407F, .saturation = 1.097F}};
inline constexpr Tint focus_glow{
    .own = {.light = hex(0x3AA7DD), .dark = hex(0xF0D5C2)},
    .light = {.lightness = 0.933F, .saturation = 0.902F},
    .dark = {.lightness = 1.319F, .saturation = 0.664F}};

/// A surface: a gradient, which may end before the surface does.
struct Face {
  gfx::Color from{};  ///< Where it begins.
  gfx::Color to{};    ///< Where the gradient ends.
  float end = 1;      ///< Where that is, 0 to 1.
};

/// The line of light around a raised surface, just inside its edge.
struct Shine {
  gfx::Color top{};     ///< Above.
  gfx::Color side{};    ///< At the sides.
  gfx::Color bottom{};  ///< Below.
};

/// A raised control: its surface and the light around that.
struct Slab {
  Face face;    ///< The surface.
  Shine shine;  ///< The line of light.
};

/// A Slab in Oxygen's light and dark variant.
struct SlabShade {
  Shade from{};    ///< Face::from.
  Shade to{};      ///< Face::to.
  Shade top{};     ///< Shine::top.
  Shade side{};    ///< Shine::side.
  Shade bottom{};  ///< Shine::bottom.
  float end = 1;   ///< Face::end.

  /// \param palette The palette drawn with.
  /// \return The slab of the variant \a palette belongs to.
  [[nodiscard]] Slab for_palette(const Palette& palette) const;
};

/// The surface of a round thumb: a slider's and a switch's.
inline constexpr SlabShade thumb_slab{
    .from = {.light = hex(0xF8F7F7), .dark = hex(0x5D5751)},
    .to = {.light = hex(0xD3CFCC), .dark = hex(0x45403C)},
    .top = {.light = hex(0xFFFFFF), .dark = hex(0x5D5751)},
    .side = {.light = hex(0xEDECEA), .dark = hex(0x554F4B)},
    .bottom = {.light = hex(0xD9D6D3), .dark = hex(0x46403D)}};

/// The shade at the edges of what is sunk into the window, as opacities of
/// black.
struct Hole {
  float top;          ///< The first row.
  float below_top;    ///< The second one.
  float side;         ///< The first column on both sides.
  float beside_side;  ///< The second ones.
  float bottom;       ///< The last row.
};

/// The edges of fields, frames and pressed flat buttons.
inline constexpr Hole frame_hole{.top = 0.33F,
                                 .below_top = 0.135F,
                                 .side = 0.16F,
                                 .beside_side = 0.03F,
                                 .bottom = 0.05F};
/// The edges of wide grooves: of progress bars, scroll bars and switches.
inline constexpr Hole groove_hole{.top = 0.33F,
                                  .below_top = 0.16F,
                                  .side = 0.15F,
                                  .beside_side = 0.04F,
                                  .bottom = 0.05F};

/// Fills a shape with a gradient.
/// \param canvas The canvas to draw on.
/// \param shape The outline.
/// \param face The surface.
/// \param side The side the gradient begins at.
void draw_face(gfx::Canvas& canvas, const gfx::RRect& shape, const Face& face,
               Border side = Border::top);

/// Draws what lies around a raised control: its shadow or a glow.
/// \param context What to draw with.
/// \param body The control's surface, slab_room inside the control.
/// \param glow The glow's color; std::nullopt for the shadow.
void draw_around(DrawContext& context, const gfx::RRect& body,
                 const std::optional<gfx::Color>& glow);

/// Draws a raised surface without its shadow.
/// \param canvas The canvas to draw on.
/// \param body The surface's outline.
/// \param slab Its colors.
/// \param borders The sides with a line of light.
void draw_slab(gfx::Canvas& canvas, const gfx::RRect& body, const Slab& slab,
               BorderFlags borders = ngui::look::all_borders);

/// Draws the shade at the edges of what is sunk into the window.
/// \param canvas The canvas to draw on.
/// \param shape Its outline.
/// \param hole The shade.
/// \param borders The sides with an edge.
void draw_hole(gfx::Canvas& canvas, const gfx::RRect& shape, const Hole& hole,
               BorderFlags borders = ngui::look::all_borders);

/// Draws a glow along the edges of what is sunk into the window, inwards.
/// \param canvas The canvas to draw on.
/// \param shape Its outline.
/// \param glow The glow's color.
/// \param borders The sides with an edge.
void draw_inner_glow(gfx::Canvas& canvas, const gfx::RRect& shape,
                     const gfx::Color& glow,
                     BorderFlags borders = ngui::look::all_borders);

/// Draws a groove: its bottom, the shade at its edges and the light below it.
/// \param context What to draw with.
/// \param shape The outline, line_width above the end of the room for it.
/// \param fill The bottom's color.
/// \param hole The shade.
void draw_groove(DrawContext& context, const gfx::RRect& shape,
                 const gfx::Color& fill, const Hole& hole = groove_hole);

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

/// The radii of a box: \a radius, but square at both ends of a side that is
/// not in \a borders.
/// \param radius The radius of the round corners.
/// \param borders The sides with a border.
/// \return The radii.
[[nodiscard]] gfx::Radii radii_of(float radius, BorderFlags borders);

/// Draws Oxygen's arrow, an open angle, in the middle of \a rect.
/// \param canvas The canvas to draw on.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points; diagonal ones point into the
/// corner.
/// \param color The arrow's color.
/// \param half Half the length of the arrow, across its direction.
void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half);

/// Draws an arrow with the light the theme has below it on the window.
/// \param context What to draw with.
/// \param rect Where to draw; the arrow is not larger.
/// \param direction Where the arrow points.
/// \param color The arrow's color.
/// \param half Half the length of the arrow, across its direction.
void draw_lit_arrow(DrawContext& context, const gfx::Rect& rect,
                    ArrowDirection direction, const gfx::Color& color,
                    float half);

/// The \a half of draw_arrow() in the theme's controls.
inline constexpr float arrow_half = 4;

/// The width and height of a check box and a radio button in the theme, with
/// the room for their shadow.
inline constexpr float mark_size = 23;

/// The signs in check boxes and radio buttons.
enum class Sign : std::uint8_t {
  check,  ///< The check mark.
  dot,    ///< The disk in a radio button.
  dashes  ///< The dashed check mark of a check box between on and off.
};

/// Draws the sign of a check box or radio button.
/// \param canvas The canvas to draw on.
/// \param box The control, mark_size wide in the theme.
/// \param sign What to draw.
/// \param color The sign's color.
void draw_sign(gfx::Canvas& canvas, const gfx::Rect& box, Sign sign,
               const gfx::Color& color);

/// The shadow of a window and a menu: how far it reaches at most.
inline constexpr float window_shadow_reach = 38;

/// Draws the shadow of a window or a menu, or the glow the active window has
/// instead.
/// \param canvas The canvas to draw on.
/// \param shape The window's outline; the caller draws it over the shadow.
/// \param active Whether to draw the active window's glow.
void draw_window_shadow(gfx::Canvas& canvas, const gfx::RRect& shape,
                        bool active);

}  // namespace oxygenlook::details
