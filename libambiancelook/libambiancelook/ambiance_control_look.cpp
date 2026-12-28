// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libambiancelook/private/ambiance_control_look.hpp>

#include <libambiancelook/ambiance_look.hpp>
#include <libambiancelook/private/ambiance_colors.hpp>
#include <libambiancelook/private/ambiance_drawing.hpp>
#include <libambiancelook/private/ambiance_window_decorator.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/glyph_run.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/flat_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

// The controls of the look Ambiance: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/ambiance-look.md.

namespace ambiancelook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons and text fields ---
// Around the border of both is a row of pixels for the light of the focus, and
// at rest below it for an edge that makes them raised or sunk.
constexpr float margin = 1;
constexpr float edge_width = margin + line_width;
constexpr float button_size = 31;
constexpr float button_side_inset = 8;
constexpr gfx::Color raised_edge = hex(0xEEEDEC);
constexpr gfx::Color sunk_edge = hex(0xF7F6F6);
constexpr Line rest_line{
    .side = hex(0xB7B7B7), .top = hex(0xB9B9B9), .bottom = hex(0x9D9D9D)};
constexpr Line hover_line{
    .side = hex(0xA1A1A1), .top = hex(0xB9B9B9), .bottom = hex(0x959595)};
constexpr Face pressed_face = falling_face(hex(0xE0E0E0), hex(0xF2F2F2));
constexpr Line on_line{
    .side = hex(0xA3A3A3), .top = hex(0x969696), .bottom = hex(0xBFBFBF)};
constexpr Face on_face{
    .first = hex(0xBFBFBF), .from = hex(0xCFCFCF), .to = hex(0xE2E2E2)};
constexpr Line disabled_line = plain_line(hex(0xCACACA));
constexpr Face disabled_face = plain_face(hex(0xEFEEEE));
constexpr Line disabled_on_line = plain_line(hex(0xC8C8C8));
constexpr Face disabled_on_face = falling_face(hex(0xE5E5E5), hex(0xF1F1F1));

// Drop-downs of widgets::MenuField, whose text has the color of the menu's
// items: dark like the open title of a menu bar
constexpr Face field_box_face{
    .first = hex(0x706C5F), .from = hex(0x53514A), .to = hex(0x43423D)};
constexpr Face field_box_hover{
    .first = hex(0x7F7B6D), .from = hex(0x626058), .to = hex(0x504F49)};
constexpr Face field_box_pressed = falling_face(hex(0x3B3A36), hex(0x464540));
constexpr Face field_box_disabled = plain_face(hex(0x504F4A));
constexpr Line field_box_line = plain_line(hex(0x2E2E2C));
constexpr Line field_box_disabled_line = plain_line(hex(0x474640));
constexpr gfx::Color field_box_disabled_text = hex(0x8E8B85);

// The light around a control with the focus, as strong as its border is drawn
constexpr float glow_opacity = 0.08F;

// The arrow of a drop-down: its middle from the button's right edge, and the
// room for it
constexpr float drop_down_inset = 13;
constexpr float drop_down_room = 24;
constexpr float spinner_sign = 14;

// --- Check boxes and radio buttons ---
constexpr float check_radius = 2.5F;
constexpr float radio_radius = mark_size / 2;
// between the box and the sign of the focus, and the sign itself
constexpr float mark_room = 2;
constexpr Face check_face = falling_face(hex(0xF2F2F2), hex(0xFEFEFE));
constexpr Line check_line{
    .side = hex(0xC4C4C4), .top = hex(0xB6B6B6), .bottom = hex(0xC8C8C8)};
constexpr Face radio_face = plain_face(hex(0xFFFFFF));
constexpr Line radio_line = plain_line(hex(0xC8C8C8));
constexpr Tint mark_from{.own = hex(0xC05327),
                         .tone = {.lightness = 0.745F, .saturation = 0.779F}};
constexpr Tint mark_to{.own = hex(0xDB7850),
                       .tone = {.lightness = 0.965F, .saturation = 0.775F}};
constexpr Tint mark_line{.own = hex(0xB55632),
                         .tone = {.lightness = 0.745F, .saturation = 0.667F}};
constexpr gfx::Color mark_disabled = hex(0xEBEBEB);
constexpr gfx::Color mark_disabled_line = hex(0xD7D7D7);
constexpr gfx::Color mark_disabled_sign = hex(0xAAAAAA);

// --- Sliders ---
// The thumb points to the values; along the groove it is as long as wide.
constexpr gfx::Size slider_thumb{12, 16};
constexpr float slider_groove = 4;
constexpr float groove_radius = 1.5F;
constexpr gfx::Color groove = hex(0xDDDDDD);
constexpr Line groove_line{
    .side = hex(0xC1C1C1), .top = hex(0x9E9E9E), .bottom = hex(0xC8C8C8)};
constexpr Tint groove_fill{.own = hex(0xDF784E),
                           .tone = {.lightness = 0.971F, .saturation = 0.816F}};
constexpr gfx::Color groove_filled_top = hex(0xA6A6A6);
constexpr gfx::Color groove_disabled_fill = hex(0xB0B0B0);
constexpr Face thumb_face = falling_face(hex(0xFAFAFA), hex(0xEEEEEE));
constexpr gfx::Color thumb_line = hex(0x9D9D9D);
constexpr Tint thumb_focus_line{
    .own = hex(0xCA704B), .tone = {.lightness = 0.894F, .saturation = 0.641F}};
constexpr Face thumb_disabled = plain_face(hex(0xE9E9E9));
constexpr gfx::Color thumb_disabled_line = hex(0xCBCBCB);
// The outline of the thumb of a horizontal slider, as parts of its size: round
// shoulders above, a tip below
constexpr auto thumb_points = std::to_array<gfx::Point>({{0.0F, 0.16F},
                                                         {0.06F, 0.05F},
                                                         {0.2F, 0.0F},
                                                         {0.8F, 0.0F},
                                                         {0.94F, 0.05F},
                                                         {1.0F, 0.16F},
                                                         {1.0F, 0.56F},
                                                         {0.92F, 0.7F},
                                                         {0.62F, 0.96F},
                                                         {0.5F, 1.0F},
                                                         {0.38F, 0.96F},
                                                         {0.08F, 0.7F},
                                                         {0.0F, 0.56F}});
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{80, 24};
// around it, for the light of the focus
constexpr float switch_room = 1;
constexpr float switch_radius = 5;
constexpr float switch_thumb_width = 39;
constexpr Face track_off{
    .first = hex(0xBCBCBC), .from = hex(0xCFCFCF), .to = hex(0xE5E5E5)};
constexpr Line track_off_line{
    .side = hex(0xABABAB), .top = hex(0x8F8F8F), .bottom = hex(0xB5B5B5)};
constexpr Tint track_from{.own = hex(0xE76B3A),
                          .tone = {.lightness = 0.932F, .saturation = 0.921F}};
constexpr Tint track_to{.own = hex(0xEE7442),
                        .tone = {.lightness = 0.981F, .saturation = 0.982F}};
constexpr Tint track_on_line{
    .own = hex(0x873A20), .tone = {.lightness = 0.539F, .saturation = 0.726F}};
constexpr Tint switch_thumb_on_line{
    .own = hex(0x7E3A22), .tone = {.lightness = 0.516F, .saturation = 0.676F}};
constexpr Face track_disabled = falling_face(hex(0xE3E2E0), hex(0xEDECEB));
constexpr gfx::Color track_disabled_line = hex(0xC9C9C9);
constexpr Line switch_thumb_line{
    .side = hex(0x919191), .top = hex(0x808080), .bottom = hex(0xADADAD)};
constexpr Face switch_thumb_disabled = plain_face(hex(0xF6F5F4));
constexpr gfx::Color switch_thumb_disabled_line = hex(0xB4B4B4);
// the theme does not mark a switch with the focus
constexpr float switch_glow_opacity = 0.5F;

// --- Text fields ---
constexpr float field_size = 31;
// the border and the shade inside it, which makes the field sunk
constexpr float field_edge = edge_width + line_width;
constexpr gfx::Color field_fill = hex(0xFAFAFA);
constexpr gfx::Color field_disabled = hex(0xF4F4F4);
constexpr Line field_line{
    .side = hex(0xAFAFAF), .top = hex(0x9C9C9C), .bottom = hex(0xBDBDBD)};
constexpr Line field_shade{
    .side = hex(0xF2F2F2), .top = hex(0xE7E7E7), .bottom = hex(0xF4F4F4)};
constexpr Line field_disabled_line = plain_line(hex(0xCFCFCF));
constexpr Line field_disabled_shade = plain_line(hex(0xF0F0F0));
constexpr Tint field_focus_line{
    .own = hex(0xE49F84), .tone = {.lightness = 1.161F, .saturation = 0.753F}};
constexpr float text_side_inset = 6;
constexpr gfx::Color spinner_line = hex(0xD8D6D4);
// what widgets::TextView keeps above and below its line
constexpr float text_view_inset = 1;

// The height a text field's text view needs for one line.
float text_view_height(const text::TextSystem& system) {
  const text::FontHeight height = system.height(text::FontRole::plain);
  return std::ceil(height.ascent + height.descent + height.leading + 1) +
         (2 * text_view_inset);
}

bool is_on(ControlStateFlags flags) {
  return flags.has_any(ControlState::activated |
                       ControlState::partially_activated);
}

// A control as the theme draws it; what is empty is not drawn.
struct Box {
  std::optional<Face> face;
  std::optional<Line> line;
  gfx::Color edge{};  // the row below its border
};

Box button_box(ControlStateFlags flags) {
  const bool on = is_on(flags);
  const bool flat = flags.has(ControlState::flat);
  if (flags.has(ControlState::disabled)) {
    if (on) {
      return {.face = disabled_on_face,
              .line = disabled_on_line,
              .edge = sunk_edge};
    }
    if (flat) {
      return {};
    }
    return {.face = disabled_face, .line = disabled_line, .edge = raised_edge};
  }
  if (flags.has(ControlState::clicked)) {
    return {.face = pressed_face, .line = hover_line, .edge = sunk_edge};
  }
  if (on) {
    return {.face = on_face, .line = on_line, .edge = sunk_edge};
  }
  const bool hovered = flags.has(ControlState::hover);
  if (flat && !hovered) {
    return {};
  }
  // the mouse changes the border only
  return {.face = button_face,
          .line = hovered ? hover_line : rest_line,
          .edge = raised_edge};
}

// What a drop-down of widgets::MenuField shows.
Box menu_field_box(ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return {.face = field_box_disabled,
            .line = field_box_disabled_line,
            .edge = raised_edge};
  }
  Face face = field_box_face;
  if (flags.has(ControlState::clicked) || is_on(flags)) {
    face = field_box_pressed;
  } else if (flags.has(ControlState::hover)) {
    face = field_box_hover;
  }
  return {.face = face, .line = field_box_line, .edge = raised_edge};
}

// Whether a button has the border of the focus, which marks the default button
// too.
bool has_ring(ControlStateFlags flags) {
  return flags.has_any(ControlState::focused | ControlState::default_button) &&
         !flags.has(ControlState::disabled);
}

// The color of a button's label.
gfx::Color label_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? disabled_text
             : palette.get(ColorRole::control_text);
}

// The row below the border of a control in \a rect whose border is \a body.
void draw_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::RRect& body, const gfx::Color& color) {
  if (!(rect.y1 > body.rect.y1)) {
    return;
  }
  canvas.save();
  canvas.clip_rect(rect);
  canvas.fill_rrect(
      {.rect = body.rect.offset_by_copy(0, margin), .radii = body.radii},
      {.color = color});
  canvas.restore();
}

// The light of \a color between \a rect and the border \a body in it.
void draw_glow(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::RRect& body, const gfx::Color& color,
               float opacity = glow_opacity) {
  const auto outer = [](float radius) {
    return radius > 0 ? radius + margin : 0;
  };
  canvas.fill_ring({.rect = rect,
                    .radii = {.tl = outer(body.radii.tl),
                              .tr = outer(body.radii.tr),
                              .br = outer(body.radii.br),
                              .bl = outer(body.radii.bl)}},
                   body, {.color = color.with_alpha(opacity)});
}

// The radii of a button: the theme's, or the ones the caller asks for; square
// where a side not in \a borders joins another button.
gfx::Radii button_radii(const std::optional<gfx::Radii>& radii,
                        BorderFlags borders) {
  if (!radii.has_value()) {
    return radii_of(corner_radius, borders);
  }
  const gfx::Radii joined = radii_of(1, borders);
  return {.tl = radii->tl * joined.tl,
          .tr = radii->tr * joined.tr,
          .br = radii->br * joined.br,
          .bl = radii->bl * joined.bl};
}

// The button \a box in \a rect, which on return is the area inside its border.
void draw_frame(DrawContext& context, gfx::Rect& rect, const gfx::Radii& radii,
                const Box& box, ControlStateFlags flags, BorderFlags borders) {
  const gfx::RRect body{.rect = inset_sides(rect, margin, borders),
                        .radii = radii};
  if (has_area(rect) && has_area(body.rect)) {
    gfx::Canvas& canvas = context.canvas;
    const bool ring = has_ring(flags);
    const gfx::Color color =
        context.palette.get(ColorRole::keyboard_navigation);
    if (ring) {
      draw_glow(canvas, rect, body, color);
    } else if (box.line.has_value()) {
      draw_edge(canvas, rect, body, box.edge);
    }
    if (ring || box.line.has_value()) {
      draw_box(canvas, body, box.face,
               ring ? plain_line(color) : box.line.value_or(Line{}), borders);
    }
  }
  rect = inset_sides(rect, edge_width, borders);
}

// The surface inside draw_frame()'s border once more, since NewGUI draws the
// two apart. \a radii are the border's outer ones.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  const gfx::Radii& radii, const Box& box) {
  if (!has_area(rect)) {
    return;
  }
  const gfx::RRect shape{.rect = rect, .radii = inner_radii(radii, line_width)};
  if (box.face.has_value()) {
    draw_face(context.canvas, shape, *box.face);
  }
}

// The color of an arrow on a control.
gfx::Color arrow_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? disabled_text
             : palette.get(ColorRole::control_text);
}

// The arrow of a drop-down whose surface, inside its border, is \a rect.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    const gfx::Color& color) {
  const float x = rect.x1 + line_width - scaled(drop_down_inset, context.text);
  const float half = scaled(2 * arrow_half, context.text) / 2;
  if (x - half < rect.x0) {
    return;
  }
  draw_arrow(context.canvas, {x - half, rect.y0, x + half, rect.y1},
             ArrowDirection::down, color, half);
}

// A check box or radio button in the middle of \a rect, rounded by \a radius
// at the theme's size, with \a on as its sign when it is on; gives the square
// of its box. The theme shows neither the mouse over it nor a click.
gfx::Rect draw_mark(DrawContext& context, const gfx::Rect& rect, float radius,
                    Sign on, ControlStateFlags flags) {
  const gfx::Rect square =
      square_in(rect, std::max(rect.width(), rect.height()));
  if (!has_area(square)) {
    return square;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const bool disabled = flags.has(ControlState::disabled);
  const gfx::Color accent = accent_of(palette);
  const bool radio = on == Sign::dot;
  Face face = radio ? radio_face : check_face;
  Line line = radio ? radio_line : check_line;
  if (disabled) {
    face = plain_face(mark_disabled);
    line = plain_line(mark_disabled_line);
  } else if (is_on(flags)) {
    face = falling_face(mark_from.of(accent), mark_to.of(accent));
    line = plain_line(mark_line.of(accent));
  }
  draw_box(canvas,
           {.rect = square,
            .radii = gfx::Radii::uniform(radius * square.width() / mark_size)},
           face, line);
  if (is_on(flags)) {
    draw_sign(
        canvas, square,
        flags.has(ControlState::partially_activated) ? Sign::bar : on,
        disabled ? mark_disabled_sign : palette.get(ColorRole::control_mark));
  }
  if (shows_focus(flags)) {
    // \a rect has the room of mark_focus_insets() around it
    draw_focus_line(canvas, square.inset_by_copy(-mark_room, -mark_room),
                    accent);
  }
  return square;
}

// The groove of a slider, or a part of it.
void draw_groove(DrawContext& context, const gfx::Rect& rect,
                 const gfx::Color& fill, const Line& line) {
  if (has_area(rect)) {
    draw_box(context.canvas,
             {.rect = rect, .radii = gfx::Radii::uniform(groove_radius)},
             plain_face(fill), line);
  }
}

// The thumb of a slider in \a rect. Its points turn with \a orientation: the
// tip lies below, or at the right.
void draw_shield(DrawContext& context, const gfx::Rect& rect,
                 layout::Orientation orientation, const gfx::Paint& paint) {
  std::array<gfx::Point, thumb_points.size()> points{};
  std::ranges::transform(
      thumb_points, points.begin(), [&](const gfx::Point& point) {
        const bool horizontal = orientation == layout::Orientation::horizontal;
        const float x = horizontal ? point.x : point.y;
        const float y = horizontal ? point.y : point.x;
        return gfx::Point{rect.x0 + (x * rect.width()),
                          rect.y0 + (y * rect.height())};
      });
  context.canvas.fill_convex_polygon(points, paint);
}

// The surface of a text field in a state.
gfx::Color field_color(ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? field_disabled : field_fill;
}

// The border of a text field in a state, and whether it has a light around it.
struct FieldLine {
  Line line;
  bool glow = false;
};

FieldLine field_line_of(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return {.line = field_disabled_line};
  }
  if (flags.has(ControlState::invalid)) {
    return {.line = plain_line(palette.get(ColorRole::failure)), .glow = true};
  }
  if (shows_focus(flags)) {
    return {.line = plain_line(field_focus_line.of(accent_of(palette))),
            .glow = true};
  }
  return {.line = field_line};
}

}  // namespace

AmbianceControlLook::AmbianceControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo AmbianceControlLook::info() const {
  // The theme shows the font of the desktop's settings.
  return {.id = ambiance_look_id,
          .display_name = "Ambiance",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> AmbianceControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<AmbianceWindowDecorator>(text);
}

std::optional<Palette> AmbianceControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return ambiance_palette(dark, accent);
}

// --- Labels ---

layout::Alignment AmbianceControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float AmbianceControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float AmbianceControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: disabled in Ambiance's gray instead of the
// base's own.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags given,
             const gfx::Color* text_color)
      : flags(given) {
    if (given.has(ControlState::disabled)) {
      color = label_color(palette, given);
      flags = given & ~ControlStateFlags(ControlState::disabled);
    } else if (text_color != nullptr) {
      color = *text_color;
    }
  }

  [[nodiscard]] const gfx::Color* text_color() const {
    return color.has_value() ? &*color : nullptr;
  }

  ControlStateFlags flags;
  std::optional<gfx::Color> color;
};

}  // namespace

void AmbianceControlLook::draw_label(DrawContext& context,
                                     std::string_view label, gfx::Rect rect,
                                     const gfx::Color& base,
                                     ControlStateFlags flags,
                                     const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void AmbianceControlLook::draw_label(DrawContext& context,
                                     std::string_view label, gfx::Rect rect,
                                     const gfx::Color& base,
                                     ControlStateFlags flags,
                                     const layout::Alignment& alignment,
                                     const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void AmbianceControlLook::draw_label(DrawContext& context,
                                     std::string_view label,
                                     const gfx::Color& base,
                                     ControlStateFlags flags,
                                     const gfx::Point& where,
                                     const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void AmbianceControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.text_color());
}

// --- Sizes ---

Insets AmbianceControlLook::frame_insets(const text::TextSystem& text,
                                         FrameType frame_type,
                                         ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
    case FrameType::menu_field:
      return even(edge_width);
    case FrameType::text_control:
      return even(field_edge);
    case FrameType::scroll_view:
    case FrameType::group:
      return even(line_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets AmbianceControlLook::background_insets(const text::TextSystem& text,
                                              BackgroundType background_type,
                                              ControlStateFlags flags) const {
  Insets insets = base_->background_insets(text, background_type, flags);
  if (background_type == BackgroundType::button ||
      background_type == BackgroundType::button_with_pop_up) {
    insets.left = insets.right = scaled(button_side_inset, text);
  }
  if (background_type == BackgroundType::button_with_pop_up) {
    insets.right = scaled(drop_down_room, text);
  }
  return insets;
}

std::optional<float> AmbianceControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs and the border of the page below them
  constexpr float tab_bar_height = 30;
  switch (kind) {
    case ControlKind::button:
    case ControlKind::menu_field:
      return scaled(button_size, text);
    case ControlKind::text_control:
      // the line never lies on the border
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * field_edge));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets AmbianceControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(field_edge, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets AmbianceControlLook::mark_focus_insets(
    const text::TextSystem& text) const {
  // widgets::CheckBox puts its box this far from its top but its label in the
  // middle of its height, which is the font's and 7 pixels: the room centers
  // the box beside the label
  constexpr float label_room = 7;
  const text::FontHeight font = text.height(text::FontRole::plain);
  const float height = std::ceil(font.ascent + font.descent) + label_room;
  const float room =
      std::max(mark_room, std::floor((height - scaled(mark_size, text)) / 2));
  return {.left = mark_room, .top = room, .right = mark_room, .bottom = room};
}

text::FontRole AmbianceControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> AmbianceControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{
      .left = 0, .top = edge_width, .right = edge_width, .bottom = edge_width};
}

std::optional<gfx::Size> AmbianceControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const float width = scaled(slider_thumb.w, text);
  const float length = scaled(slider_thumb.h, text);
  return orientation == layout::Orientation::horizontal
             ? gfx::Size{width, length}
             : gfx::Size{length, width};
}

gfx::Size AmbianceControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text) + (2 * switch_room),
          scaled(switch_area.h, text) + (2 * switch_room)};
}

// --- Buttons and drop-downs ---

void AmbianceControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, button_radii(radii, borders), button_box(flags),
             flags, borders);
}

void AmbianceControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders), button_box(flags));
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void AmbianceControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders), button_box(flags));
  if (has_area(rect)) {
    draw_drop_down(context, rect, label_color(context.palette, flags));
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void AmbianceControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // widgets::MenuField leaves a pixel between the frame and its bar, which
  // draws the background: the frame's surface lies below both
  draw_frame(context, rect, button_radii(radii, borders), menu_field_box(flags),
             flags, borders);
}

void AmbianceControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // Without the first row, which is the frame's: the bar begins a pixel inside
  // it.
  const gfx::Radii inside =
      inner_radii(button_radii(radii, ngui::look::all_borders), 2 * line_width);
  if (const Box box = menu_field_box(flags); box.face.has_value()) {
    context.canvas.fill_rrect(
        {.rect = rect, .radii = inside},
        falling_paint(rect, box.face->from, box.face->to));
  }
  if (popup_indicator) {
    draw_drop_down(context, rect,
                   flags.has(ControlState::disabled)
                       ? field_box_disabled_text
                       : context.palette.get(ColorRole::menu_item_text));
  }
}

void AmbianceControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  draw_surface(context, rect, button_radii(std::nullopt, borders),
               menu_field_box(flags));
}

// --- Check boxes and radio buttons ---

void AmbianceControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags flags) const {
  rect = draw_mark(context, rect, check_radius, Sign::check, flags);
}

void AmbianceControlLook::draw_radio_button(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags) const {
  rect = draw_mark(context, rect, radio_radius, Sign::dot, flags);
}

// --- Text fields ---

std::optional<gfx::Color> AmbianceControlLook::text_control_background(
    const Palette& /*palette*/, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  return field_color(flags);
}

void AmbianceControlLook::draw_text_control_border(DrawContext& context,
                                                   gfx::Rect& rect,
                                                   const gfx::Color& /*base*/,
                                                   ControlStateFlags flags,
                                                   BorderFlags borders) const {
  const gfx::RRect body{.rect = inset_sides(rect, margin, borders),
                        .radii = radii_of(corner_radius, borders)};
  if (has_area(rect) && has_area(body.rect)) {
    gfx::Canvas& canvas = context.canvas;
    const FieldLine line = field_line_of(context.palette, flags);
    if (line.glow) {
      draw_glow(canvas, rect, body, line.line.side);
    } else {
      draw_edge(canvas, rect, body, sunk_edge);
    }
    const Face face = plain_face(field_color(flags));
    draw_box(canvas, body, face, line.line, borders);
    draw_box(
        canvas,
        {.rect = inset_sides(body.rect, line_width, borders),
         .radii = inner_radii(body.radii, line_width)},
        face,
        flags.has(ControlState::disabled) ? field_disabled_shade : field_shade,
        borders);
  }
  rect = inset_sides(rect, field_edge, borders);
}

void AmbianceControlLook::draw_spinner_button(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags,
                                              BorderFlags borders) const {
  if (!has_area(rect)) {
    return;
  }
  // a button's surface inside the border of the field, with a line at its left;
  // the focus is the field's
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, spinner_line, Border::left);
  if (has_area(inside)) {
    // NewGUI's spinner says activated for a button the mouse holds
    const bool pressed = flags.has(ControlState::clicked) || is_on(flags);
    Face face = plain_face(context.palette.get(ColorRole::panel_background));
    if (flags.has(ControlState::disabled)) {
      face = plain_face(field_disabled);
    } else if (pressed) {
      face = pressed_face;
    } else if (flags.has(ControlState::hover)) {
      face = button_face;
    }
    const gfx::Radii corners =
        inner_radii(radii_of(corner_radius, borders), line_width);
    draw_face(context.canvas,
              {.rect = inside,
               .radii = {.tl = 0, .tr = corners.tr, .br = corners.br, .bl = 0}},
              face);
  }
  rect = square_in(inside, std::min({scaled(spinner_sign, context.text),
                                     inside.width(), inside.height()}));
}

std::optional<gfx::Color> AmbianceControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the theme keeps the selection's color without the focus
  return accent_of(palette);
}

// --- Sliders ---

gfx::Color AmbianceControlLook::slider_bar_color(
    const Palette& /*palette*/, const gfx::Color& /*base*/) const {
  return groove;
}

void AmbianceControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_groove, orientation);
  if (!has_area(bar)) {
    return;
  }
  const Palette& palette = context.palette;
  const bool disabled = flags.has(ControlState::disabled);
  draw_groove(context, bar, right_fill_color, groove_line);
  // widgets::Slider gives another color for the part before the thumb only
  // when the application asked for one; the theme always fills it
  const gfx::Color done = left_fill_color == right_fill_color
                              ? groove_fill.of(accent_of(palette))
                              : left_fill_color;
  const float scale =
      std::isfinite(slider_scale) ? std::clamp(slider_scale, 0.0F, 1.0F) : 0;
  gfx::Rect before = bar;
  if (orientation == layout::Orientation::horizontal) {
    before.x1 = bar.x0 + (bar.width() * scale);
  } else {
    before.y0 = bar.y1 - (bar.height() * scale);
  }
  if (!has_area(before)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color fill = disabled ? groove_disabled_fill : done;
  canvas.save();
  canvas.clip_rect(before);
  draw_groove(context, bar, fill,
              {.side = fill, .top = groove_filled_top, .bottom = fill});
  canvas.restore();
}

void AmbianceControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color fill_color, ControlStateFlags /*flags*/,
    layout::Orientation orientation) const {
  // the empty groove does not change while disabled
  draw_groove(context, band_of(rect, slider_groove, orientation), fill_color,
              groove_line);
}

void AmbianceControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // the theme shows neither the mouse over it nor a click
  const bool disabled = flags.has(ControlState::disabled);
  gfx::Color line = disabled ? thumb_disabled_line : thumb_line;
  if (shows_focus(flags)) {
    line = thumb_focus_line.of(accent_of(context.palette));
  }
  draw_shield(context, rect, orientation, {.color = line});
  const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  if (has_area(inside)) {
    const Face& face = disabled ? thumb_disabled : thumb_face;
    draw_shield(context, inside, orientation,
                falling_paint(inside, face.from, face.to));
  }
}

void AmbianceControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the theme has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void AmbianceControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void AmbianceControlLook::draw_slider_hash_marks(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    std::int32_t count, HashMarkLocation location, ControlStateFlags /*flags*/,
    layout::Orientation orientation) const {
  // \a rect is the bar with the marks' length on either side
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const float start = horizontal ? rect.x0 : rect.y0;
  const float length = (horizontal ? rect.width() : rect.height()) - line_width;
  if (!has_area(rect) || !(length > 0) || !std::isfinite(length)) {
    return;
  }
  // at least the two ends, at most every other pixel: the application's count
  // is unbounded
  constexpr float most = 4096;
  const auto fit =
      static_cast<std::int32_t>(std::min(std::floor(length / 2) + 1, most));
  const std::int32_t marks =
      std::clamp(count, std::int32_t{2}, std::max(fit, std::int32_t{2}));
  const float step = length / static_cast<float>(marks - 1);
  const gfx::Color color = groove_line.side;
  const auto draw_row = [&](float across) {
    for (std::int32_t i = 0; i < marks; i++) {
      const float along = std::round(start + (static_cast<float>(i) * step));
      context.canvas.fill_rect(
          horizontal ? gfx::Rect{along, across, along + line_width,
                                 across + tick_length}
                     : gfx::Rect{across, along, across + tick_length,
                                 along + line_width},
          {.color = color});
    }
  };
  const auto has = [location](HashMarkLocation wanted) {
    return (static_cast<std::uint32_t>(location) &
            static_cast<std::uint32_t>(wanted)) != 0;
  };
  if (has(HashMarkLocation::top_or_left)) {
    draw_row(horizontal ? rect.y0 : rect.x0);
  }
  if (has(HashMarkLocation::bottom_or_right)) {
    draw_row((horizontal ? rect.y1 : rect.x1) - tick_length);
  }
}

// --- Switches ---

void AmbianceControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags) const {
  const gfx::Rect area = rect.inset_by_copy(switch_room, switch_room);
  if (!has_area(rect) || !has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  const gfx::Color accent = accent_of(palette);
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  const float unit = area.height() / switch_area.h;
  const gfx::RRect track{.rect = area,
                         .radii = gfx::Radii::uniform(switch_radius)};

  if (shows_focus(flags)) {
    draw_glow(canvas, rect, track, accent, switch_glow_opacity);
  }
  Face face = track_off;
  Line line = track_off_line;
  Line thumb_edge = switch_thumb_line;
  gfx::Color sign = palette.get(ColorRole::control_text);
  if (disabled) {
    face = track_disabled;
    line = plain_line(track_disabled_line);
    thumb_edge = plain_line(switch_thumb_disabled_line);
    sign = disabled_text;
  } else if (on) {
    face = falling_face(track_from.of(accent), track_to.of(accent));
    line = plain_line(track_on_line.of(accent));
    thumb_edge = plain_line(switch_thumb_on_line.of(accent));
    sign = palette.get(ColorRole::control_mark);
  }
  draw_box(canvas, track, face, line);

  // the thumb is as high as the track and has a sign beside it
  const float width = std::min(switch_thumb_width * unit, area.width() / 2);
  const gfx::Rect thumb =
      on ? gfx::Rect{area.x1 - width, area.y0, area.x1, area.y1}
         : gfx::Rect{area.x0, area.y0, area.x0 + width, area.y1};
  if (!has_area(thumb)) {
    return;
  }
  draw_box(canvas, {.rect = thumb, .radii = track.radii},
           disabled ? switch_thumb_disabled : button_face, thumb_edge);
  const gfx::Rect rest = on ? gfx::Rect{area.x0, area.y0, thumb.x0, area.y1}
                            : gfx::Rect{thumb.x1, area.y0, area.x1, area.y1};
  draw_sign(canvas, square_in(rest, mark_size * unit),
            on ? Sign::line : Sign::ring, sign);
}

// --- Arrows ---

void AmbianceControlLook::draw_arrow_shape(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ArrowDirection direction, ControlStateFlags flags, float tint) const {
  // The theme draws every arrow in the text's color, not in a tint of what lies
  // below it. A menu item's arrow has its text's as \a base and asks for a
  // darker one.
  const bool in_menu =
      direction == ArrowDirection::right && tint < ngui::look::no_tint;
  draw_arrow(context.canvas, rect, direction,
             in_menu ? base : arrow_color(context.palette, flags),
             scaled(2 * arrow_half, context.text) / 2);
}

}  // namespace ambiancelook::details

namespace ambiancelook {

std::shared_ptr<const ngui::look::ControlLook> create_ambiance_look() {
  return std::make_shared<const details::AmbianceControlLook>();
}

std::expected<void, ngui::Error> register_ambiance_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(ambiance_look_id), create_ambiance_look);
}

}  // namespace ambiancelook
