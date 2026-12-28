// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmentalook/private/menta_control_look.hpp>

#include <libmentalook/menta_look.hpp>
#include <libmentalook/private/menta_colors.hpp>
#include <libmentalook/private/menta_drawing.hpp>
#include <libmentalook/private/menta_window_decorator.hpp>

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
#include <cmath>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

// The controls of the look Menta: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/menta-look.md.

namespace mentalook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons and text fields ---
// Around the border of both is a row of pixels for the light of the focus, and
// at rest below it for an edge that makes them raised or sunk.
constexpr float margin = 1;
constexpr float edge_width = margin + line_width;
constexpr float button_size = 34;
constexpr float button_side_inset = 8;
constexpr gfx::Color raised_edge = hex(0xC2C2C2);
constexpr gfx::Color sunk_edge = hex(0xE7E7E7);
constexpr Line rest_line{
    .side = hex(0x989898), .top = hex(0xA8A8A8), .bottom = hex(0x848484)};
constexpr Face hover_face{
    .first = hex(0xFFFFFF), .from = hex(0xFEFEFE), .to = hex(0xEBEBEB)};
constexpr Line on_line{
    .side = hex(0x858585), .top = hex(0x878787), .bottom = hex(0x828282)};
constexpr Face on_face{.first = hex(0x959595),
                       .from = hex(0xABABAB),
                       .to = hex(0xBEBEBE),
                       .last = hex(0xB2B2B2)};
constexpr Line disabled_line{
    .side = hex(0xB1B1B1), .top = hex(0xBDBDBD), .bottom = hex(0xA1A1A1)};
constexpr Face disabled_face{
    .first = hex(0xDEDEDE), .from = hex(0xCACACA), .to = hex(0xCACACA)};
constexpr Line disabled_on_line{
    .side = hex(0xACACAC), .top = hex(0xA1A1A1), .bottom = hex(0xBDBDBD)};
constexpr Face disabled_on_face{
    .first = hex(0xBABABA), .from = hex(0xC1C1C1), .to = hex(0xC9C9C9)};

// The ring of a button with the focus and of the default button: its line, a
// darker one inside it and the light around it
constexpr Tint ring_line{.own = hex(0x3AC5A0),
                         .tone = {.lightness = 0.743F, .saturation = 1.359F}};
constexpr Tint ring_inside{.own = hex(0x0A8752),
                           .tone = {.lightness = 0.423F, .saturation = 2.149F}};
constexpr float glow_opacity = 0.135F;

// The arrow of a drop-down: its middle from the button's right edge, and the
// room for it
constexpr float drop_down_inset = 13;
constexpr float drop_down_room = 24;
constexpr float spinner_sign = 14;

// --- Check boxes and radio buttons ---
constexpr float check_radius = 2;
constexpr float radio_radius = mark_size / 2;
// between the box and the sign of the focus, and the sign itself
constexpr float mark_room = 2;
constexpr Face mark_face{
    .first = hex(0xD8D8D8), .from = hex(0xD4D4D4), .to = hex(0xC0C0C0)};
constexpr Line check_line{
    .side = hex(0xA0A0A0), .top = hex(0xCACACA), .bottom = hex(0x979797)};
constexpr Line radio_line{
    .side = hex(0xA4A4A4), .top = hex(0xC8C8C8), .bottom = hex(0x8F8F8F)};
constexpr gfx::Color mark_disabled = hex(0xD3D3D3);
constexpr gfx::Color mark_disabled_line = hex(0xB0B0B0);
constexpr gfx::Color mark_disabled_sign = hex(0xA8A8A8);

// --- Sliders ---
constexpr float slider_thumb = 18;
constexpr float slider_groove = 5;
constexpr gfx::Color groove = hex(0xB0B0B0);
constexpr gfx::Color groove_line = hex(0x909090);
constexpr gfx::Color groove_first = hex(0xFFFFFF, 0.13F);
constexpr gfx::Color groove_last = hex(0x000000, 0.057F);
constexpr gfx::Color groove_disabled = hex(0xC2C2C2);
constexpr gfx::Color groove_disabled_line = hex(0xB4B4B4);
constexpr Tint groove_disabled_fill{
    .own = hex(0xC8E1AD), .tone = {.lightness = 1.16F, .saturation = 1.161F}};
constexpr Face thumb_face = falling_face(hex(0xA5A5A5), hex(0x7C7C7C));
constexpr Line thumb_line{
    .side = hex(0x6E6E6E), .top = hex(0x959595), .bottom = hex(0x707070)};
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{48, 26};
// the row of light below the track, for which there is room above too
constexpr float switch_room = 1;
constexpr gfx::Color switch_edge = hex(0xE4E4E4);
constexpr float switch_thumb_inset = 2;
constexpr Face track_off{
    .first = hex(0xB1B1B1), .from = hex(0xC0C0C0), .to = hex(0xCECECE)};
constexpr Line track_off_line{
    .side = hex(0x8B8B8B), .top = hex(0xA3A3A3), .bottom = hex(0xAAAAAA)};
constexpr Tint track_on{.own = hex(0x5A7D60),
                        .tone = {.lightness = 0.627F, .saturation = 0.406F}};
constexpr Tint track_on_inside{
    .own = hex(0x546C3C), .tone = {.lightness = 0.49F, .saturation = 0.712F}};
constexpr Tint track_on_line{
    .own = hex(0x2E3F1C), .tone = {.lightness = 0.265F, .saturation = 0.959F}};
constexpr gfx::Color track_disabled = hex(0xCBCBCB);
constexpr gfx::Color track_disabled_line = hex(0xC0C0C0);
constexpr Face switch_thumb = falling_face(hex(0xEDEDED), hex(0xDCDCDC));
constexpr gfx::Color switch_thumb_line = hex(0x7C7C7C);
constexpr Tint switch_thumb_on{
    .own = hex(0xDEE0DB), .tone = {.lightness = 1.292F, .saturation = 0.186F}};
constexpr gfx::Color switch_thumb_disabled = hex(0xEAEAEA);
constexpr gfx::Color switch_thumb_disabled_line = hex(0xB4B4B4);

// --- Text fields ---
constexpr float field_size = 32;
// the border and the shade inside it, which makes the field sunk
constexpr float field_edge = edge_width + line_width;
constexpr gfx::Color field_fill = hex(0xEFEFEF);
constexpr gfx::Color field_disabled = hex(0xCACACA);
constexpr Line field_line{
    .side = hex(0x8C8C8C), .top = hex(0x8D8D8D), .bottom = hex(0x8A8A8A)};
constexpr Line field_shade{
    .side = hex(0xD1D1D1), .top = hex(0xB9B9B9), .bottom = hex(0xD6D6D6)};
constexpr Line field_disabled_line{
    .side = hex(0xB3B3B3), .top = hex(0xA6A6A6), .bottom = hex(0xC2C2C2)};
constexpr Line field_disabled_shade{
    .side = hex(0xC8C8C8), .top = hex(0xC4C4C4), .bottom = hex(0xC8C8C8)};
constexpr float text_side_inset = 5;
constexpr gfx::Color spinner_line = hex(0xCDCDCD);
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
  if (flags.has(ControlState::disabled)) {
    if (on) {
      return {.face = disabled_on_face,
              .line = disabled_on_line,
              .edge = sunk_edge};
    }
    if (flags.has(ControlState::flat)) {
      return {};
    }
    return {.face = disabled_face, .line = disabled_line, .edge = raised_edge};
  }
  if (on || flags.has(ControlState::clicked)) {
    return {.face = on_face, .line = on_line, .edge = sunk_edge};
  }
  const bool hovered = flags.has(ControlState::hover);
  const bool flat = flags.has(ControlState::flat);
  if (flat && !hovered) {
    return {};
  }
  // a flat button under the mouse looks like another one at rest
  return {.face = hovered && !flat ? hover_face : button_face,
          .line = rest_line,
          .edge = raised_edge};
}

// Whether a button has the ring of the focus, which marks the default button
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
               const gfx::RRect& body, const gfx::Color& color) {
  const auto outer = [](float radius) {
    return radius > 0 ? radius + margin : 0;
  };
  canvas.fill_ring({.rect = rect,
                    .radii = {.tl = outer(body.radii.tl),
                              .tr = outer(body.radii.tr),
                              .br = outer(body.radii.br),
                              .bl = outer(body.radii.bl)}},
                   body, {.color = color.with_alpha(glow_opacity)});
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

// A button in \a rect, which on return is the area inside its border.
void draw_frame(DrawContext& context, gfx::Rect& rect, const gfx::Radii& radii,
                ControlStateFlags flags, BorderFlags borders) {
  const gfx::RRect body{.rect = inset_sides(rect, margin, borders),
                        .radii = radii};
  if (has_area(rect) && has_area(body.rect)) {
    gfx::Canvas& canvas = context.canvas;
    const Box box = button_box(flags);
    const bool ring = has_ring(flags);
    const gfx::Color color = ring_line.of(accent_of(context.palette));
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
                  const gfx::Radii& radii, ControlStateFlags flags,
                  BorderFlags borders) {
  if (!has_area(rect)) {
    return;
  }
  const gfx::RRect shape{.rect = rect, .radii = inner_radii(radii, line_width)};
  if (const Box box = button_box(flags); box.face.has_value()) {
    draw_face(context.canvas, shape, *box.face);
  }
  if (has_ring(flags)) {
    draw_box(context.canvas, shape, std::nullopt,
             plain_line(ring_inside.of(accent_of(context.palette))), borders);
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
                    ControlStateFlags flags) {
  const float x = rect.x1 + line_width - scaled(drop_down_inset, context.text);
  const float half = scaled(2 * arrow_half, context.text) / 2;
  if (x - half < rect.x0) {
    return;
  }
  draw_arrow(context.canvas, {x - half, rect.y0, x + half, rect.y1},
             ArrowDirection::down, label_color(context.palette, flags), half);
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
  const Line line = on == Sign::dot ? radio_line : check_line;
  draw_box(canvas,
           {.rect = square,
            .radii = gfx::Radii::uniform(radius * square.width() / mark_size)},
           disabled ? plain_face(mark_disabled) : mark_face,
           disabled ? plain_line(mark_disabled_line) : line);
  if (is_on(flags)) {
    draw_sign(
        canvas, square,
        flags.has(ControlState::partially_activated) ? Sign::bar : on,
        disabled ? mark_disabled_sign : palette.get(ColorRole::control_mark));
  }
  if (shows_focus(flags)) {
    // \a rect has the room of mark_focus_insets() around it
    draw_focus_line(canvas, square.inset_by_copy(-mark_room, -mark_room),
                    palette.get(ColorRole::panel_text));
  }
  return square;
}

// The groove of a slider, or a part of it.
void draw_groove(DrawContext& context, const gfx::Rect& rect, const Face& face,
                 const gfx::Color& line) {
  if (has_area(rect)) {
    draw_box(context.canvas, capsule_of(rect), face, plain_line(line));
  }
}

// The groove of a slider where it is not filled.
void draw_empty_groove(DrawContext& context, const gfx::Rect& rect,
                       const gfx::Color& fill, bool disabled) {
  if (disabled) {
    draw_groove(context, rect, plain_face(groove_disabled),
                groove_disabled_line);
    return;
  }
  draw_groove(context, rect,
              {.first = over(groove_first, fill),
               .from = fill,
               .to = fill,
               .last = over(groove_last, fill)},
              groove_line);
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
    return {.line = plain_line(palette.get(ColorRole::keyboard_navigation)),
            .glow = true};
  }
  return {.line = field_line};
}

}  // namespace

MentaControlLook::MentaControlLook() : base_(ngui::look::create_flat_look()) {}

LookInfo MentaControlLook::info() const {
  // The theme shows the font of the desktop's settings.
  return {.id = menta_look_id,
          .display_name = "Menta",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> MentaControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<MentaWindowDecorator>(text);
}

std::optional<Palette> MentaControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return menta_palette(dark, accent);
}

// --- Labels ---

layout::Alignment MentaControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float MentaControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float MentaControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: disabled in Menta's gray instead of the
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

void MentaControlLook::draw_label(DrawContext& context, std::string_view label,
                                  gfx::Rect rect, const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void MentaControlLook::draw_label(DrawContext& context, std::string_view label,
                                  gfx::Rect rect, const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const layout::Alignment& alignment,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void MentaControlLook::draw_label(DrawContext& context, std::string_view label,
                                  const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const gfx::Point& where,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void MentaControlLook::draw_label(DrawContext& context, std::string_view label,
                                  gfx::ImageHandle icon, gfx::Rect rect,
                                  const gfx::Color& base,
                                  ControlStateFlags flags,
                                  const layout::Alignment& alignment,
                                  const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.text_color());
}

// --- Sizes ---

Insets MentaControlLook::frame_insets(const text::TextSystem& text,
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

Insets MentaControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> MentaControlLook::control_height(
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

Insets MentaControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(field_edge, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets MentaControlLook::mark_focus_insets(const text::TextSystem& text) const {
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

text::FontRole MentaControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> MentaControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{
      .left = 0, .top = edge_width, .right = edge_width, .bottom = edge_width};
}

std::optional<gfx::Size> MentaControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation /*orientation*/) const {
  const float side = scaled(slider_thumb, text);
  return gfx::Size{side, side};
}

gfx::Size MentaControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text) + (2 * switch_room),
          scaled(switch_area.h, text) + (2 * switch_room)};
}

// --- Buttons and drop-downs ---

void MentaControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void MentaControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders), flags, borders);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void MentaControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders), flags, borders);
  if (has_area(rect)) {
    draw_drop_down(context, rect, flags);
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void MentaControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // widgets::MenuField leaves a pixel between the frame and its bar, which
  // draws the background: the surface and the inner line of the ring lie below
  // both
  const gfx::Radii corners = button_radii(radii, borders);
  draw_frame(context, rect, corners, flags, borders);
  draw_surface(context, rect, corners, flags, borders);
}

void MentaControlLook::do_draw_menu_field_background(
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
  if (const Box box = button_box(flags); box.face.has_value()) {
    context.canvas.fill_rrect(
        {.rect = rect, .radii = inside},
        falling_paint(rect, box.face->from, box.face->to));
  }
  if (popup_indicator) {
    draw_drop_down(context, rect, flags);
  }
}

void MentaControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  draw_surface(context, rect, button_radii(std::nullopt, borders), flags,
               borders);
}

// --- Check boxes and radio buttons ---

void MentaControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags) const {
  rect = draw_mark(context, rect, check_radius, Sign::check, flags);
}

void MentaControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags flags) const {
  rect = draw_mark(context, rect, radio_radius, Sign::dot, flags);
}

// --- Text fields ---

std::optional<gfx::Color> MentaControlLook::text_control_background(
    const Palette& /*palette*/, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  return field_color(flags);
}

void MentaControlLook::draw_text_control_border(DrawContext& context,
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

void MentaControlLook::draw_spinner_button(DrawContext& context,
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
    Face face = button_face;
    if (flags.has(ControlState::disabled)) {
      face = plain_face(field_disabled);
    } else if (pressed) {
      face = on_face;
    } else if (flags.has(ControlState::hover)) {
      face = hover_face;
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

std::optional<gfx::Color> MentaControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the theme keeps the selection's color without the focus
  return accent_of(palette);
}

// --- Sliders ---

gfx::Color MentaControlLook::slider_bar_color(
    const Palette& /*palette*/, const gfx::Color& /*base*/) const {
  return groove;
}

void MentaControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_groove, orientation);
  if (!has_area(bar)) {
    return;
  }
  const Palette& palette = context.palette;
  const bool disabled = flags.has(ControlState::disabled);
  draw_empty_groove(context, bar, right_fill_color, disabled);
  // widgets::Slider gives another color for the part before the thumb only
  // when the application asked for one; the theme always fills it
  const gfx::Color done = left_fill_color == right_fill_color
                              ? accent_of(palette)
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
  canvas.save();
  canvas.clip_rect(before);
  draw_groove(context, bar,
              plain_face(disabled ? groove_disabled_fill.of(done) : done),
              disabled ? groove_disabled_line : groove_line);
  canvas.restore();
}

void MentaControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                       const gfx::Color& /*base*/,
                                       gfx::Color fill_color,
                                       ControlStateFlags flags,
                                       layout::Orientation orientation) const {
  draw_empty_groove(context, band_of(rect, slider_groove, orientation),
                    fill_color, flags.has(ControlState::disabled));
}

void MentaControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  const gfx::Rect circle =
      square_in(rect, std::max(rect.width(), rect.height()));
  if (!has_area(rect) || !has_area(circle)) {
    return;
  }
  // the theme shows neither the mouse over it nor a click
  draw_box(context.canvas, capsule_of(circle), thumb_face,
           shows_focus(flags)
               ? plain_line(context.palette.get(ColorRole::keyboard_navigation))
               : thumb_line);
}

void MentaControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the theme has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void MentaControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void MentaControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = groove_line;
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

void MentaControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                   const gfx::Color& /*base*/,
                                   ControlStateFlags flags) const {
  const gfx::Rect area = rect.inset_by_copy(switch_room, switch_room);
  if (!has_area(rect) || !has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color accent = accent_of(context.palette);
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  const gfx::RRect track = capsule_of(area);

  if (shows_focus(flags)) {
    draw_glow(canvas, rect, track,
              context.palette.get(ColorRole::keyboard_navigation));
  }
  draw_edge(canvas, rect, track, switch_edge);
  Face thumb = switch_thumb;
  gfx::Color thumb_edge = switch_thumb_line;
  if (disabled) {
    draw_box(canvas, track, plain_face(track_disabled),
             plain_line(track_disabled_line));
    thumb = plain_face(switch_thumb_disabled);
    thumb_edge = switch_thumb_disabled_line;
  } else if (on) {
    const Face face = plain_face(track_on.of(accent));
    draw_box(canvas, track, face, plain_line(track_on_line.of(accent)));
    if (const gfx::Rect inside = area.inset_by_copy(line_width, line_width);
        has_area(inside)) {
      draw_box(canvas, capsule_of(inside), face,
               plain_line(track_on_inside.of(accent)));
    }
    thumb = plain_face(switch_thumb_on.of(accent));
    thumb_edge = track_on_line.of(accent);
  } else {
    draw_box(canvas, track, track_off, track_off_line);
  }

  const gfx::Rect room =
      area.inset_by_copy(switch_thumb_inset, switch_thumb_inset);
  if (!has_area(room)) {
    return;
  }
  const float side = std::min(room.width(), room.height());
  const float x = on ? room.x1 - side : room.x0;
  draw_box(canvas, capsule_of({x, room.y0, x + side, room.y0 + side}), thumb,
           plain_line(thumb_edge));
}

// --- Arrows ---

void MentaControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ArrowDirection direction,
                                        ControlStateFlags flags,
                                        float /*tint*/) const {
  // the theme draws every arrow in the text's color, not in a tint of what
  // lies below it
  draw_arrow(context.canvas, rect, direction,
             arrow_color(context.palette, flags),
             scaled(2 * arrow_half, context.text) / 2);
}

}  // namespace mentalook::details

namespace mentalook {

std::shared_ptr<const ngui::look::ControlLook> create_menta_look() {
  return std::make_shared<const details::MentaControlLook>();
}

std::expected<void, ngui::Error> register_menta_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(menta_look_id), create_menta_look);
}

}  // namespace mentalook
