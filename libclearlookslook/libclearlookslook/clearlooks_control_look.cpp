// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libclearlookslook/private/clearlooks_control_look.hpp>

#include <libclearlookslook/clearlooks_look.hpp>
#include <libclearlookslook/private/clearlooks_colors.hpp>
#include <libclearlookslook/private/clearlooks_drawing.hpp>
#include <libclearlookslook/private/clearlooks_window_decorator.hpp>

#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/glyph_run.hpp>
#include <libngui/gfx/linear_gradient.hpp>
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

// The controls of the look Clearlooks: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/clearlooks-look.md.

namespace clearlookslook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons and text fields ---
// Below the border of both is a row of pixels for the light that makes them
// sunk into the window.
constexpr float edge = 1;
constexpr float button_size = 33;
constexpr float button_side_inset = 8;
constexpr gfx::Color edge_light = hex(0xF8F7F7);
constexpr gfx::Color control_line = hex(0x918E8C);
constexpr gfx::Color disabled_line = hex(0xA9A5A2);
// the line inside the border
constexpr Line rest_shine{
    .side = hex(0xF6F5F4), .top = hex(0xFDFCFC), .bottom = hex(0xE9E8E7)};
constexpr Face hover_face =
    glossy_face(hex(0xFFFFFF), {.above = hex(0xFFFFFF), .below = hex(0xF6F5F5)},
                hex(0xEDECEC));
constexpr Line hover_shine{
    .side = hex(0xF8F7F7), .top = hex(0xFFFFFF), .bottom = hex(0xEDECEC)};
constexpr Face pressed_face{
    .first = hex(0xD1CECC),
    .from = hex(0xD8D6D4),
    .to = hex(0xC3C0BE),
    .step = Step{.above = hex(0xCECBC9), .below = hex(0xC8C6C3)}};
constexpr Line pressed_shine{
    .side = hex(0xC8C6C3), .top = hex(0xCDCBC8), .bottom = hex(0xCFCDCA)};
constexpr Face disabled_face =
    glossy_face(hex(0xF6F5F5), {.above = hex(0xEFEFEE), .below = hex(0xEAE9E8)},
                hex(0xE5E3E2));
constexpr Line disabled_shine{
    .side = hex(0xEAE9E8), .top = hex(0xF8F8F7), .bottom = hex(0xE5E4E3)};
constexpr Face disabled_on_face =
    glossy_face(hex(0xF3F3F2), {.above = hex(0xEFEFEE), .below = hex(0xEAE9E8)},
                hex(0xE5E3E2));
constexpr Line disabled_on_shine{
    .side = hex(0xEAE9E8), .top = hex(0xEAE9E8), .bottom = hex(0xE4E3E2)};
constexpr Tint focus_from{.own = hex(0xE7EEF6),
                          .tone = {.lightness = 1.359F, .saturation = 0.871F}};
constexpr Tint focus_above{.own = hex(0xDCE4ED),
                           .tone = {.lightness = 1.302F, .saturation = 0.614F}};
constexpr Tint focus_below{.own = hex(0xD7DFE8),
                           .tone = {.lightness = 1.274F, .saturation = 0.517F}};
constexpr Tint focus_to{.own = hex(0xD1DBE7),
                        .tone = {.lightness = 1.254F, .saturation = 0.602F}};
constexpr Tint focus_dots{.own = hex(0x869CB9),
                          .tone = {.lightness = 0.909F, .saturation = 0.512F}};
constexpr Tint focus_shine{.own = hex(0xCDDBED),
                           .tone = {.lightness = 1.259F, .saturation = 0.901F}};
constexpr Tint default_line{.own = hex(0x4B6E99),
                            .tone = {.lightness = 0.65F, .saturation = 0.655F}};
constexpr Tint default_shine{
    .own = hex(0xD1DFF0), .tone = {.lightness = 1.279F, .saturation = 0.974F}};

// The arrow of a drop-down: its middle from the button's right edge, and the
// room for it
constexpr float drop_down_inset = 13;
constexpr float drop_down_room = 24;
constexpr float spinner_sign = 14;

// --- Check boxes and radio buttons ---
constexpr float check_radius = 1.5F;
constexpr float radio_radius = mark_size / 2;
// between the box and the sign of the focus, and the sign itself
constexpr float mark_room = 2;
constexpr gfx::Color check_line = hex(0x787571);
constexpr gfx::Color radio_line = hex(0x7E7B78);
constexpr gfx::Color mark_fill = hex(0xFFFFFF);
constexpr Tint mark_hover{.own = hex(0xC9DAEF),
                          .tone = {.lightness = 1.254F, .saturation = 1.04F}};
constexpr gfx::Color mark_disabled = hex(0xEDECEB);
constexpr gfx::Color mark_disabled_line = hex(0xA7A3A0);
constexpr gfx::Color mark_disabled_sign = hex(0x84827E);
// around the box, dark at the left and above, light at the right and below
constexpr gfx::Color mark_shade = hex(0xE0DEDD);
constexpr gfx::Color mark_light = hex(0xFBFBFA);

// --- Sliders ---
// along the groove and across it
constexpr gfx::Size slider_thumb{21, 13};
constexpr float thumb_radius = 2;
constexpr float slider_groove = 5;
constexpr gfx::Color groove = hex(0xD7D5D3);
constexpr gfx::Color groove_line = hex(0x888481);
constexpr gfx::Color groove_disabled = hex(0xEDECEB);
constexpr gfx::Color groove_disabled_line = hex(0xBEBBB8);
constexpr Tint groove_fill{.own = hex(0x8EB2DF),
                           .tone = {.lightness = 1.04F, .saturation = 1.07F}};
constexpr Tint groove_fill_line{
    .own = hex(0x597BA6), .tone = {.lightness = 0.726F, .saturation = 0.579F}};
constexpr Tint groove_disabled_fill{
    .own = hex(0xE2EDFB), .tone = {.lightness = 1.359F, .saturation = 1.451F}};
constexpr Tint groove_disabled_fill_line{
    .own = hex(0x81A3CE), .tone = {.lightness = 0.954F, .saturation = 0.843F}};
constexpr Face thumb_face = falling_face(hex(0xF6F6F5), hex(0xE7E6E5));
constexpr gfx::Color thumb_line = hex(0x868482);
constexpr gfx::Color thumb_grips = hex(0x6D6A68);
constexpr gfx::Color thumb_disabled_line = hex(0xB8B8B5);
constexpr gfx::Color thumb_disabled_grips = hex(0xAAA8A6);
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{78, 26};
constexpr gfx::Color track_off = hex(0xEDECEB);
constexpr Tint track_from{.own = hex(0x4E709C),
                          .tone = {.lightness = 0.667F, .saturation = 0.639F}};
constexpr Tint track_to{.own = hex(0xC5D9F2),
                        .tone = {.lightness = 1.251F, .saturation = 1.214F}};
constexpr float switch_thumb_radius = 2;
constexpr Tint switch_thumb_line{
    .own = hex(0x6688B2), .tone = {.lightness = 0.798F, .saturation = 0.633F}};
constexpr Tint switch_thumb_grips{
    .own = hex(0x6C7D92), .tone = {.lightness = 0.724F, .saturation = 0.287F}};
constexpr Face switch_thumb_disabled =
    glossy_face(hex(0xF4F3F3), {.above = hex(0xEFEEED), .below = hex(0xEBEAE9)},
                hex(0xE6E5E3));
constexpr gfx::Color switch_thumb_disabled_line = hex(0xBEBBB8);
constexpr gfx::Color switch_thumb_disabled_grips = hex(0xCBC9C8);

// --- Text fields ---
constexpr float field_size = 30;
// the border and the shade inside it, which makes the field sunk; below, the
// light as well
constexpr Insets field_insets{.left = 2, .top = 2, .right = 2, .bottom = 3};
constexpr gfx::Color field_fill = hex(0xFFFFFF);
constexpr gfx::Color field_disabled = hex(0xEDECEB);
constexpr Line field_shade{
    .side = hex(0xFFFFFF), .top = hex(0xE4E3E1), .bottom = hex(0xFFFFFF)};
constexpr Line field_disabled_shade{
    .side = hex(0xEDECEB), .top = hex(0xE6E5E4), .bottom = hex(0xEDECEB)};
constexpr float text_side_inset = 6;
constexpr gfx::Color spinner_line = hex(0xA29E9B);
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
  std::optional<Face> face = std::nullopt;
  std::optional<gfx::Color> line = std::nullopt;
  // inside the border, or the sign of the focus in place of it
  std::optional<Line> shine = std::nullopt;
  std::optional<gfx::Color> dots = std::nullopt;
};

// The surface of a button in a state, without its border.
Box button_surface(const gfx::Color& accent, ControlStateFlags flags) {
  const bool on = is_on(flags);
  if (flags.has(ControlState::disabled)) {
    return on ? Box{.face = disabled_on_face, .shine = disabled_on_shine}
              : Box{.face = disabled_face, .shine = disabled_shine};
  }
  if (on || flags.has(ControlState::clicked)) {
    return {.face = pressed_face, .shine = pressed_shine};
  }
  if (flags.has(ControlState::hover)) {
    return {.face = hover_face, .shine = hover_shine};
  }
  if (flags.has(ControlState::focused)) {
    return {.face = glossy_face(focus_from.of(accent),
                                {.above = focus_above.of(accent),
                                 .below = focus_below.of(accent)},
                                focus_to.of(accent))};
  }
  return {.face = button_face, .shine = rest_shine};
}

Box button_box(const Palette& palette, ControlStateFlags flags) {
  const bool disabled = flags.has(ControlState::disabled);
  const bool flat = flags.has(ControlState::flat);
  const bool shown =
      is_on(flags) ||
      (!disabled && flags.has_any(ControlState::clicked | ControlState::hover |
                                  ControlState::focused));
  if (flat && !shown) {
    return {};
  }
  const gfx::Color accent = accent_of(palette);
  Box box = button_surface(accent, flags);
  box.line = disabled ? disabled_line : control_line;
  if (disabled) {
    return box;
  }
  if (flags.has(ControlState::default_button)) {
    box.line = default_line.of(accent);
    box.shine = plain_line(default_shine.of(accent));
  }
  if (flags.has(ControlState::focused)) {
    if (flat) {
      box.line = focus_line.of(accent);
      box.shine = plain_line(focus_shine.of(accent));
    } else {
      box.dots = focus_dots.of(accent);
    }
  }
  return box;
}

// The color of a button's label.
gfx::Color label_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? disabled_text
             : palette.get(ColorRole::control_text);
}

// The area of a control in \a rect up to its border, above the light.
gfx::Rect body_of(const gfx::Rect& rect, BorderFlags borders) {
  return inset_sides(rect, edge, borders & BorderFlags(Border::bottom));
}

// The light below the border of a control in \a rect whose border is \a body.
void draw_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
               const gfx::RRect& body) {
  if (!(rect.y1 > body.rect.y1)) {
    return;
  }
  canvas.save();
  canvas.clip_rect(rect);
  canvas.fill_rrect(
      {.rect = body.rect.offset_by_copy(0, edge), .radii = body.radii},
      {.color = edge_light});
  canvas.restore();
}

// What is inside the border of \a box, \a inside.
void draw_surface(gfx::Canvas& canvas, const gfx::RRect& inside, const Box& box,
                  BorderFlags borders) {
  if (!has_area(inside.rect) || !box.face.has_value()) {
    return;
  }
  if (box.shine.has_value()) {
    draw_box(canvas, inside, box.face, *box.shine, borders);
  } else {
    draw_face(canvas, inside, *box.face);
  }
  if (box.dots.has_value()) {
    draw_focus_line(canvas, inside.rect, *box.dots);
  }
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
                const Box& box, BorderFlags borders) {
  const gfx::RRect body{.rect = body_of(rect, borders), .radii = radii};
  const gfx::Rect inside = inset_sides(body.rect, line_width, borders);
  if (has_area(rect) && has_area(body.rect) && box.line.has_value()) {
    gfx::Canvas& canvas = context.canvas;
    draw_edge(canvas, rect, body);
    canvas.fill_rrect(body, {.color = *box.line});
    draw_surface(canvas,
                 {.rect = inside, .radii = inner_radii(radii, line_width)}, box,
                 borders);
  }
  rect = inside;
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
// of its box.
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
  gfx::Color fill = mark_fill;
  gfx::Color line = on == Sign::dot ? radio_line : check_line;
  if (disabled) {
    fill = mark_disabled;
    line = mark_disabled_line;
  } else if (flags.has_any(ControlState::hover | ControlState::clicked)) {
    fill = mark_hover.of(accent);
    line = focus_line.of(accent);
  }
  const gfx::Radii radii =
      gfx::Radii::uniform(radius * square.width() / mark_size);
  // the shade and the light around the box, which meet at two of its corners
  const gfx::Rect around = square.inset_by_copy(-line_width, -line_width);
  canvas.fill_rrect({.rect = around, .radii = inner_radii(radii, -line_width)},
                    {.gradient = gfx::LinearGradient{
                         .p0 = {around.x0, around.y0},
                         .p1 = {around.x1, around.y1},
                         .stops = {{{.offset = 0, .color = mark_shade},
                                    {.offset = 0.5F, .color = mark_shade},
                                    {.offset = 0.5F, .color = mark_light},
                                    {.offset = 1, .color = mark_light}}},
                         .count = 4}});
  draw_box(canvas, {.rect = square, .radii = radii}, plain_face(fill),
           plain_line(line));
  if (is_on(flags)) {
    draw_sign(
        canvas, square,
        flags.has(ControlState::partially_activated) ? Sign::bar : on,
        disabled ? mark_disabled_sign : palette.get(ColorRole::control_mark));
  }
  if (shows_focus(flags)) {
    // \a rect has the room of mark_focus_insets() around it
    draw_focus_line(canvas, square.inset_by_copy(-mark_room, -mark_room),
                    focus_line.of(accent));
  }
  return square;
}

// The groove of a slider, or a part of it.
void draw_groove(DrawContext& context, const gfx::Rect& rect,
                 const gfx::Color& fill, const gfx::Color& line) {
  if (has_area(rect)) {
    draw_box(context.canvas, {.rect = rect, .radii = {}}, plain_face(fill),
             plain_line(line));
  }
}

// The surface of a text field in a state.
gfx::Color field_color(ControlStateFlags flags) {
  return flags.has(ControlState::disabled) ? field_disabled : field_fill;
}

// The border of a text field in a state and the shade inside it.
struct FieldLines {
  Line line;
  Line shade;
};

FieldLines field_lines_of(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return {.line = plain_line(disabled_line), .shade = field_disabled_shade};
  }
  if (flags.has(ControlState::invalid)) {
    return {.line = plain_line(palette.get(ColorRole::failure)),
            .shade = field_shade};
  }
  if (shows_focus(flags)) {
    const gfx::Color accent = accent_of(palette);
    return {.line = plain_line(focus_line.of(accent)),
            .shade = plain_line(focus_shine.of(accent))};
  }
  return {.line = plain_line(control_line), .shade = field_shade};
}

}  // namespace

ClearlooksControlLook::ClearlooksControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo ClearlooksControlLook::info() const {
  // The theme shows the font of the desktop's settings.
  return {.id = clearlooks_look_id,
          .display_name = "Clearlooks",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> ClearlooksControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<ClearlooksWindowDecorator>(text);
}

std::optional<Palette> ClearlooksControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return clearlooks_palette(dark, accent);
}

// --- Labels ---

layout::Alignment ClearlooksControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float ClearlooksControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float ClearlooksControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: disabled in Clearlooks's gray instead of the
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

void ClearlooksControlLook::draw_label(DrawContext& context,
                                       std::string_view label, gfx::Rect rect,
                                       const gfx::Color& base,
                                       ControlStateFlags flags,
                                       const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void ClearlooksControlLook::draw_label(DrawContext& context,
                                       std::string_view label, gfx::Rect rect,
                                       const gfx::Color& base,
                                       ControlStateFlags flags,
                                       const layout::Alignment& alignment,
                                       const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void ClearlooksControlLook::draw_label(DrawContext& context,
                                       std::string_view label,
                                       const gfx::Color& base,
                                       ControlStateFlags flags,
                                       const gfx::Point& where,
                                       const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void ClearlooksControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.text_color());
}

// --- Sizes ---

Insets ClearlooksControlLook::frame_insets(const text::TextSystem& text,
                                           FrameType frame_type,
                                           ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
    case FrameType::menu_field:
      return {.left = line_width,
              .top = line_width,
              .right = line_width,
              .bottom = line_width + edge};
    case FrameType::text_control:
      return field_insets;
    case FrameType::scroll_view:
    case FrameType::group:
      return even(line_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets ClearlooksControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> ClearlooksControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs and the border of the page below them
  constexpr float tab_bar_height = 32;
  switch (kind) {
    case ControlKind::button:
    case ControlKind::menu_field:
      return scaled(button_size, text);
    case ControlKind::text_control:
      // the line never lies on the border
      return std::max(
          scaled(field_size, text),
          text_view_height(text) + field_insets.top + field_insets.bottom);
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets ClearlooksControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  // in the middle of the field above its light
  const float free = height - text_view_height(text);
  const float top = std::max(field_insets.top, std::floor((free - edge) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side,
          .top = top,
          .right = side,
          .bottom = std::max(field_insets.bottom, free - top)};
}

Insets ClearlooksControlLook::mark_focus_insets(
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

text::FontRole ClearlooksControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> ClearlooksControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{.left = 0,
                .top = line_width,
                .right = line_width,
                .bottom = line_width + edge};
}

std::optional<gfx::Size> ClearlooksControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const float width = scaled(slider_thumb.w, text);
  const float length = scaled(slider_thumb.h, text);
  return orientation == layout::Orientation::horizontal
             ? gfx::Size{width, length}
             : gfx::Size{length, width};
}

gfx::Size ClearlooksControlLook::switch_size(
    const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text) + edge};
}

// --- Buttons and drop-downs ---

void ClearlooksControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, button_radii(radii, borders),
             button_box(context.palette, flags), borders);
}

void ClearlooksControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context.canvas,
               {.rect = rect,
                .radii = inner_radii(button_radii(radii, borders), line_width)},
               button_box(context.palette, flags), borders);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void ClearlooksControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context.canvas,
               {.rect = rect,
                .radii = inner_radii(button_radii(radii, borders), line_width)},
               button_box(context.palette, flags), borders);
  if (has_area(rect)) {
    draw_drop_down(context, rect, label_color(context.palette, flags));
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void ClearlooksControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // widgets::MenuField leaves a pixel between the frame and its bar, which
  // draws the background: the frame's surface lies below both
  draw_frame(context, rect, button_radii(radii, borders),
             button_box(context.palette, flags), borders);
}

void ClearlooksControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // The bar begins a pixel inside the frame's border and ends on its light: it
  // shows its part of the frame's surface.
  const gfx::Rect inside{rect.x0 - line_width, rect.y0 - line_width,
                         rect.x1 + line_width, rect.y1};
  context.canvas.save();
  context.canvas.clip_rect(rect);
  draw_surface(context.canvas,
               {.rect = inside,
                .radii = inner_radii(
                    button_radii(radii, ngui::look::all_borders), line_width)},
               button_box(context.palette, flags), ngui::look::all_borders);
  context.canvas.restore();
  if (popup_indicator) {
    draw_drop_down(context, rect, label_color(context.palette, flags));
  }
}

void ClearlooksControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  draw_surface(
      context.canvas,
      {.rect = rect,
       .radii = inner_radii(button_radii(std::nullopt, borders), line_width)},
      button_box(context.palette, flags), borders);
}

// --- Check boxes and radio buttons ---

void ClearlooksControlLook::draw_check_box(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags) const {
  rect = draw_mark(context, rect, check_radius, Sign::check, flags);
}

void ClearlooksControlLook::draw_radio_button(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags) const {
  rect = draw_mark(context, rect, radio_radius, Sign::dot, flags);
}

// --- Text fields ---

std::optional<gfx::Color> ClearlooksControlLook::text_control_background(
    const Palette& /*palette*/, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  return field_color(flags);
}

void ClearlooksControlLook::draw_text_control_border(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  const gfx::RRect body{.rect = body_of(rect, borders),
                        .radii = radii_of(corner_radius, borders)};
  if (has_area(rect) && has_area(body.rect)) {
    gfx::Canvas& canvas = context.canvas;
    const FieldLines lines = field_lines_of(context.palette, flags);
    const Face face = plain_face(field_color(flags));
    draw_edge(canvas, rect, body);
    draw_box(canvas, body, face, lines.line, borders);
    draw_box(canvas,
             {.rect = inset_sides(body.rect, line_width, borders),
              .radii = inner_radii(body.radii, line_width)},
             face, lines.shade, borders);
  }
  rect = {rect.x0 + (borders.has(Border::left) ? field_insets.left : 0),
          rect.y0 + (borders.has(Border::top) ? field_insets.top : 0),
          rect.x1 - (borders.has(Border::right) ? field_insets.right : 0),
          rect.y1 - (borders.has(Border::bottom) ? field_insets.bottom : 0)};
}

void ClearlooksControlLook::draw_spinner_button(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags flags,
                                                BorderFlags borders) const {
  if (!has_area(rect)) {
    return;
  }
  // a button's surface inside the border of the field, with a line at its left
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, spinner_line, Border::left);
  if (has_area(inside)) {
    // NewGUI's spinner says activated for a button the mouse holds
    const gfx::Radii corners =
        inner_radii(radii_of(corner_radius, borders), line_width);
    draw_surface(
        context.canvas,
        {.rect = inside,
         .radii = {.tl = 0, .tr = corners.tr, .br = corners.br, .bl = 0}},
        button_surface(accent_of(context.palette), flags),
        ngui::look::all_borders);
  }
  rect = square_in(inside, std::min({scaled(spinner_sign, context.text),
                                     inside.width(), inside.height()}));
}

std::optional<gfx::Color> ClearlooksControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the theme keeps the selection's color without the focus
  return accent_of(palette);
}

// --- Sliders ---

gfx::Color ClearlooksControlLook::slider_bar_color(
    const Palette& /*palette*/, const gfx::Color& /*base*/) const {
  return groove;
}

void ClearlooksControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_groove, orientation);
  if (!has_area(bar)) {
    return;
  }
  const Palette& palette = context.palette;
  const bool disabled = flags.has(ControlState::disabled);
  draw_groove(context, bar, disabled ? groove_disabled : right_fill_color,
              disabled ? groove_disabled_line : groove_line);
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
  draw_groove(
      context, bar, (disabled ? groove_disabled_fill : groove_fill).of(done),
      (disabled ? groove_disabled_fill_line : groove_fill_line).of(done));
  canvas.restore();
}

void ClearlooksControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color fill_color, ControlStateFlags flags,
    layout::Orientation orientation) const {
  const bool disabled = flags.has(ControlState::disabled);
  draw_groove(context, band_of(rect, slider_groove, orientation),
              disabled ? groove_disabled : fill_color,
              disabled ? groove_disabled_line : groove_line);
}

void ClearlooksControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // the theme shows neither the mouse over it nor a click
  const bool disabled = flags.has(ControlState::disabled);
  gfx::Color line = disabled ? thumb_disabled_line : thumb_line;
  if (shows_focus(flags)) {
    line = focus_line.of(accent_of(context.palette));
  }
  draw_box(context.canvas,
           {.rect = rect, .radii = gfx::Radii::uniform(thumb_radius)},
           thumb_face, plain_line(line));
  draw_grips(context.canvas, rect, orientation,
             disabled ? thumb_disabled_grips : thumb_grips);
}

void ClearlooksControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the theme has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void ClearlooksControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void ClearlooksControlLook::draw_slider_hash_marks(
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

void ClearlooksControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags) const {
  const gfx::RRect track{.rect = body_of(rect, ngui::look::all_borders),
                         .radii = gfx::Radii::uniform(corner_radius)};
  const gfx::Rect inside = track.rect.inset_by_copy(line_width, line_width);
  if (!has_area(rect) || !has_area(inside)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  const gfx::Color accent = accent_of(palette);
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);

  Face face = plain_face(track_off);
  gfx::Color line = control_line;
  Face thumb_fill = accent_face(accent);
  gfx::Color thumb_edge = switch_thumb_line.of(accent);
  gfx::Color grips = switch_thumb_grips.of(accent);
  if (disabled) {
    line = disabled_line;
    thumb_fill = switch_thumb_disabled;
    thumb_edge = switch_thumb_disabled_line;
    grips = switch_thumb_disabled_grips;
  } else if (on) {
    face = falling_face(track_from.of(accent), track_to.of(accent));
  }
  if (shows_focus(flags)) {
    line = focus_line.of(accent);
  }
  draw_edge(canvas, rect, track);
  draw_box(canvas, track, face, plain_line(line));

  // the thumb takes one half and the sign of the state the other one
  const float width = inside.width() / 2;
  const gfx::Rect left{inside.x0, inside.y0, inside.x0 + width, inside.y1};
  const gfx::Rect right{inside.x0 + width, inside.y0, inside.x1, inside.y1};
  const gfx::Rect& thumb = on ? right : left;
  draw_box(canvas,
           {.rect = thumb, .radii = gfx::Radii::uniform(switch_thumb_radius)},
           thumb_fill, plain_line(thumb_edge));
  draw_grips(canvas, thumb, layout::Orientation::horizontal, grips);
  const float unit = track.rect.height() / switch_area.h;
  draw_sign(canvas, square_in(on ? left : right, mark_size * unit),
            on ? Sign::line : Sign::ring,
            disabled ? disabled_text : palette.get(ColorRole::control_text));
}

// --- Arrows ---

void ClearlooksControlLook::draw_arrow_shape(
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

}  // namespace clearlookslook::details

namespace clearlookslook {

std::shared_ptr<const ngui::look::ControlLook> create_clearlooks_look() {
  return std::make_shared<const details::ClearlooksControlLook>();
}

std::expected<void, ngui::Error> register_clearlooks_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(clearlooks_look_id), create_clearlooks_look);
}

}  // namespace clearlookslook
