// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgreybirdlook/private/greybird_control_look.hpp>

#include <libgreybirdlook/greybird_look.hpp>
#include <libgreybirdlook/private/greybird_colors.hpp>
#include <libgreybirdlook/private/greybird_drawing.hpp>
#include <libgreybirdlook/private/greybird_window_decorator.hpp>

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

// The controls of the look Greybird: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/greybird-look.md.

namespace greybirdlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 28;
constexpr float button_side_inset = 8;
constexpr Shade rest_line_side{.light = hex(0x949494), .dark = hex(0x2B2C2D)};
constexpr Shade rest_line_top{.light = hex(0xA5A5A5), .dark = hex(0x2F3132)};
constexpr Shade rest_line_bottom{.light = hex(0x909090), .dark = hex(0x292B2B)};
constexpr FaceShade hover_face{
    .first = {.light = hex(0xF8F8F8), .dark = hex(0x464A4B)},
    .from = {.light = hex(0xECECEC), .dark = hex(0x3C4041)},
    .to = {.light = hex(0xDCDCDC), .dark = hex(0x313434)}};
constexpr FaceShade pressed_face{
    .first = {.light = hex(0xB8B8B8), .dark = hex(0x252727)},
    .from = {.light = hex(0xB8B8B8), .dark = hex(0x252727)},
    .to = {.light = hex(0xAAAAAA), .dark = hex(0x2F3132)}};
constexpr FaceShade disabled_on_face{
    .first = {.light = hex(0xD7D7D7), .dark = hex(0x333536)},
    .from = {.light = hex(0xD7D7D7), .dark = hex(0x333536)},
    .to = {.light = hex(0xE0E0E0), .dark = hex(0x353839)}};

// The default button, the theme's suggested action: from one tone of the
// accent to another
struct Tones {
  ToneShade from;
  ToneShade to;
};
constexpr Tones default_rest{
    .from = {.light = both(1.066F),
             .dark = {.lightness = 0.941F, .saturation = 1}},
    .to = {.light = both(0.99F),
           .dark = {.lightness = 0.839F, .saturation = 1}}};
constexpr Tones default_hover{
    .from = {.light = both(1.146F),
             .dark = {.lightness = 1.022F, .saturation = 1}},
    .to = {.light = both(1.072F),
           .dark = {.lightness = 0.909F, .saturation = 1}}};
constexpr Tones default_pressed{
    .from = {.light = both(0.89F),
             .dark = {.lightness = 0.753F, .saturation = 1}},
    .to = {.light = both(0.826F),
           .dark = {.lightness = 0.86F, .saturation = 1}}};
constexpr Tones default_disabled_on{
    .from = {.light = {.lightness = 0.976F, .saturation = 0.908F},
             .dark = {.lightness = 0.742F, .saturation = 0.923F}},
    .to = {.light = {.lightness = 1.021F, .saturation = 0.992F},
           .dark = {.lightness = 0.785F, .saturation = 0.925F}}};
constexpr ToneShade default_line{
    .light = {.lightness = 0.556F, .saturation = 1},
    .dark = {.lightness = 0.312F, .saturation = 1}};
// the white over its first row
constexpr Shade default_first{.light = hex(0xFFFFFF, 0.404F),
                              .dark = hex(0xFFFFFF, 0.047F)};
// what its label keeps of its color while disabled
constexpr float disabled_label = 0.55F;

// The arrow of a drop-down: its middle from the button's right edge, and the
// room for it
constexpr float drop_down_inset = 11;
constexpr float drop_down_room = 22;
constexpr float spinner_sign = 16;

// --- Check boxes and radio buttons ---
constexpr float check_radius = 3;
constexpr float radio_radius = mark_size / 2;
// between the box and the sign of the focus, and the sign itself
constexpr float mark_room = 2;
constexpr FaceShade mark_rest{
    .first = {.light = hex(0xFAFAFA), .dark = hex(0x494C4D)},
    .from = {.light = hex(0xE8E8E8), .dark = hex(0x404344)},
    .to = {.light = hex(0xDCDCDC), .dark = hex(0x393B3C)},
    .last = Shade{.light = hex(0xBCBCBC), .dark = hex(0x313434)}};
constexpr Shade mark_rest_line{.light = hex(0x9B9B9B), .dark = hex(0x0A0A0A)};
// a mark or a slider's thumb under the mouse
constexpr FaceShade raised_hover{
    .first = {.light = hex(0xF5F5F5), .dark = hex(0x444748)},
    .from = {.light = hex(0xE5E5E5), .dark = hex(0x3B3E3F)},
    .to = {.light = hex(0xDBDBDB), .dark = hex(0x343637)},
    .last = Shade{.light = hex(0xB5B5B5), .dark = hex(0x2C2E2F)}};
constexpr FaceShade mark_disabled{
    .first = {.light = hex(0xE8E8E8), .dark = hex(0x404344)},
    .from = {.light = hex(0xE8E8E8), .dark = hex(0x404344)},
    .to = {.light = hex(0xDBDBDB), .dark = hex(0x393B3C)}};

// --- Sliders ---
// a thumb keeps the row of its shadow around it
constexpr float drop_room = 1;
constexpr float slider_thumb = 15;
constexpr float slider_groove = 5;
constexpr Shade groove{.light = hex(0xB3B3B3), .dark = hex(0x313334)};
constexpr gfx::Color groove_shade = hex(0x000000, 0.1F);  // on its first row
constexpr ToneShade groove_from{.light = both(1.066F), .dark = both(0.964F)};
constexpr ToneShade groove_to{.light = both(0.934F), .dark = both(0.964F)};
constexpr ToneShade groove_line{in_both(both(0.7F))};
constexpr FaceShade thumb_rest{
    .first = {.light = hex(0xFCFCFC), .dark = hex(0x5B6163)},
    .from = {.light = hex(0xFDFDFD), .dark = hex(0x52585A)},
    .to = {.light = hex(0xEFEFEF), .dark = hex(0x434749)}};
constexpr Shade thumb_line{.light = hex(0x7C7C7C), .dark = hex(0x161717)};
constexpr ToneShade thumb_pressed_line{
    .light = {.lightness = 0.514F, .saturation = 0.966F},
    .dark = {.lightness = 0.495F, .saturation = 1}};
constexpr float tick_length = 4;

// --- Switches ---
constexpr gfx::Size switch_area{42, 22};
constexpr Shade switch_off{.light = hex(0xAFAFAF), .dark = hex(0x2F3232)};
constexpr gfx::Color switch_shade = hex(0x000000, 0.1F);  // on its first row
constexpr ToneShade switch_from{in_both(both(1.092F))};
constexpr ToneShade switch_line{
    .light = {.lightness = 0.514F, .saturation = 1.103F},
    .dark = {.lightness = 0.495F, .saturation = 1.108F}};
constexpr Shade switch_last{.light = hex(0xAFAFAF), .dark = hex(0x252727)};
// the sign of the focus on its thumb: from the thumb's edge, and paler than a
// dashed line, since it has no gaps
constexpr float switch_focus_inset = 2;
constexpr float switch_focus_opacity = 0.2F;

// --- Text fields ---
constexpr float field_size = 30;
constexpr gfx::Color invalid_veil = hex(0xCC0000, 0.1F);
constexpr float text_side_inset = 5;
constexpr Shade spinner_line{.light = hex(0xD8D8D8), .dark = hex(0x28292B)};
constexpr Shade spinner_pressed{.light = hex(0x000000, 0.1F),
                                .dark = hex(0xFFFFFF, 0.1F)};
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

// The surface and the border of a control; what is empty is not drawn.
struct Box {
  std::optional<Face> face;
  std::optional<Line> line;
};

// The surface of the default button in \a tones of the accent.
Face default_face(const Palette& palette, const Tones& tones, bool lit) {
  const gfx::Color accent = accent_of(palette);
  Face face = falling_face(tones.from.of(accent, palette),
                           tones.to.of(accent, palette));
  if (lit) {
    face.first = over(default_first.for_palette(palette), face.from);
  }
  return face;
}

// The border of a button at rest.
Line rest_line(const Palette& palette) {
  return {.side = rest_line_side.for_palette(palette),
          .top = rest_line_top.for_palette(palette),
          .bottom = rest_line_bottom.for_palette(palette)};
}

Box default_box(const Palette& palette, ControlStateFlags flags) {
  const Line line = plain_line(default_line.of(accent_of(palette), palette));
  const bool on = is_on(flags);
  if (flags.has(ControlState::disabled)) {
    return {.face = default_face(
                palette, on ? default_disabled_on : default_rest, false),
            .line = line};
  }
  if (on || flags.has(ControlState::clicked)) {
    return {.face = default_face(palette, default_pressed, false),
            .line = line};
  }
  if (flags.has(ControlState::hover)) {
    return {.face = default_face(palette, default_hover, true), .line = line};
  }
  return {.face = default_face(palette, default_rest, true),
          .line = rest_line(palette)};
}

Box button_box(const Palette& palette, ControlStateFlags flags) {
  const bool on = is_on(flags);
  const bool disabled = flags.has(ControlState::disabled);
  const bool pressed = !disabled && (on || flags.has(ControlState::clicked));
  const bool hovered = !disabled && flags.has(ControlState::hover);
  if (flags.has(ControlState::flat) && !on && !pressed && !hovered) {
    return {};
  }
  if (flags.has(ControlState::default_button)) {
    return default_box(palette, flags);
  }
  const Line line = plain_line(border_shade.for_palette(palette));
  if (disabled) {
    // as at rest, without the light of its first row
    const Face rest = button_face.for_palette(palette);
    return {.face = on ? disabled_on_face.for_palette(palette)
                       : falling_face(rest.from, rest.to),
            .line = line};
  }
  if (pressed) {
    return {.face = pressed_face.for_palette(palette), .line = line};
  }
  if (hovered) {
    return {.face = hover_face.for_palette(palette), .line = line};
  }
  return {.face = button_face.for_palette(palette), .line = rest_line(palette)};
}

// The color of a button's label.
gfx::Color label_color(const Palette& palette, ControlStateFlags flags) {
  const bool disabled = flags.has(ControlState::disabled);
  if (flags.has(ControlState::default_button)) {
    const gfx::Color accent = accent_of(palette);
    const gfx::Color text = text_on(accent);
    return disabled ? over(text.with_alpha(disabled_label), accent) : text;
  }
  return disabled ? disabled_text.for_palette(palette)
                  : palette.get(ColorRole::control_text);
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
  const Box box = button_box(context.palette, flags);
  if (has_area(rect) && box.line.has_value()) {
    draw_box(context.canvas, {.rect = rect, .radii = radii}, box.face,
             *box.line, borders);
  }
  rect = inset_sides(rect, line_width, borders);
}

// The surface inside draw_frame()'s border once more, since NewGUI draws the
// two apart. \a radii are the button's outer ones.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  const gfx::Radii& radii, ControlStateFlags flags) {
  const Box box = button_box(context.palette, flags);
  if (has_area(rect) && box.face.has_value()) {
    draw_face(context.canvas,
              {.rect = rect, .radii = inner_radii(radii, line_width)},
              *box.face);
  }
  if (shows_focus(flags)) {
    draw_focus_line(context.canvas, rect.inset_by_copy(line_width, line_width),
                    label_color(context.palette, flags));
  }
}

// The color of an arrow on a control.
gfx::Color arrow_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? disabled_text.for_palette(palette)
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

Box mark_box(const Palette& palette, ControlStateFlags flags) {
  const Line line = plain_line(border_shade.for_palette(palette));
  if (flags.has(ControlState::disabled)) {
    return {.face = mark_disabled.for_palette(palette), .line = line};
  }
  if (flags.has(ControlState::clicked)) {
    return {.face = pressed_face.for_palette(palette), .line = line};
  }
  if (flags.has(ControlState::hover)) {
    return {.face = raised_hover.for_palette(palette), .line = line};
  }
  return {.face = mark_rest.for_palette(palette),
          .line = plain_line(mark_rest_line.for_palette(palette))};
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
  const gfx::RRect box{
      .rect = square,
      .radii = gfx::Radii::uniform(radius * square.width() / mark_size)};
  const Box look = mark_box(palette, flags);
  if (!flags.has_any(ControlState::disabled | ControlState::clicked)) {
    draw_drop(canvas, box);
  }
  draw_box(canvas, box, look.face, look.line.value_or(Line{}));
  if (is_on(flags)) {
    draw_sign(canvas, square,
              flags.has(ControlState::partially_activated) ? Sign::bar : on,
              flags.has(ControlState::disabled)
                  ? disabled_text.for_palette(palette)
                  : palette.get(ColorRole::control_mark));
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
  const Palette& palette = context.palette;
  Face face = plain_face(disabled ? disabled_fill.for_palette(palette) : fill);
  if (!disabled) {
    face.first = over(groove_shade, fill);
  }
  draw_groove(context, rect, face, border_shade.for_palette(palette));
}

// The surface of a text field in a state.
gfx::Color field_color(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return disabled_fill.for_palette(palette);
  }
  if (flags.has(ControlState::invalid)) {
    return over(invalid_veil, palette.get(ColorRole::panel_background));
  }
  return palette.get(ColorRole::document_background);
}

}  // namespace

GreybirdControlLook::GreybirdControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo GreybirdControlLook::info() const {
  // The theme shows the font of the desktop's settings.
  return {.id = greybird_look_id,
          .display_name = "Greybird",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> GreybirdControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<GreybirdWindowDecorator>(text);
}

std::optional<Palette> GreybirdControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return greybird_palette(dark, accent);
}

// --- Labels ---

layout::Alignment GreybirdControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float GreybirdControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float GreybirdControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: disabled in Greybird's gray instead of the
// base's own.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags given,
             const gfx::Color* text_color)
      : flags(given) {
    if (given.has(ControlState::disabled)) {
      color = label_color(palette, given);
      flags = given & ~ControlStateFlags(ControlState::disabled);
    } else if (given.has(ControlState::default_button)) {
      color = label_color(palette, given);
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

void GreybirdControlLook::draw_label(DrawContext& context,
                                     std::string_view label, gfx::Rect rect,
                                     const gfx::Color& base,
                                     ControlStateFlags flags,
                                     const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void GreybirdControlLook::draw_label(DrawContext& context,
                                     std::string_view label, gfx::Rect rect,
                                     const gfx::Color& base,
                                     ControlStateFlags flags,
                                     const layout::Alignment& alignment,
                                     const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void GreybirdControlLook::draw_label(DrawContext& context,
                                     std::string_view label,
                                     const gfx::Color& base,
                                     ControlStateFlags flags,
                                     const gfx::Point& where,
                                     const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void GreybirdControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.text_color());
}

// --- Sizes ---

Insets GreybirdControlLook::frame_insets(const text::TextSystem& text,
                                         FrameType frame_type,
                                         ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
    case FrameType::menu_field:
    case FrameType::text_control:
    case FrameType::scroll_view:
    case FrameType::group:
      return even(line_width);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets GreybirdControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> GreybirdControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs and the border of the page below them
  constexpr float tab_bar_height = 29;
  switch (kind) {
    case ControlKind::button:
    case ControlKind::menu_field:
      return scaled(button_size, text);
    case ControlKind::text_control:
      // the line never lies on the border
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * line_width));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets GreybirdControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(line_width, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets GreybirdControlLook::mark_focus_insets(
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

text::FontRole GreybirdControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> GreybirdControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{
      .left = 0, .top = line_width, .right = line_width, .bottom = line_width};
}

std::optional<gfx::Size> GreybirdControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation /*orientation*/) const {
  const float side = scaled(slider_thumb, text) + (2 * drop_room);
  return gfx::Size{side, side};
}

gfx::Size GreybirdControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text) + (2 * drop_room),
          scaled(switch_area.h, text) + (2 * drop_room)};
}

// --- Buttons and drop-downs ---

void GreybirdControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void GreybirdControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders), flags);
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void GreybirdControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_surface(context, rect, button_radii(radii, borders), flags);
  if (has_area(rect)) {
    draw_drop_down(context, rect, flags);
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void GreybirdControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // widgets::MenuField leaves a pixel between the frame and its bar, which
  // draws the background: the frame's surface lies below both
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void GreybirdControlLook::do_draw_menu_field_background(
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
  if (const Box box = button_box(context.palette, flags);
      box.face.has_value()) {
    context.canvas.fill_rrect(
        {.rect = rect, .radii = inside},
        falling_paint(rect, box.face->from, box.face->to));
  }
  if (shows_focus(flags)) {
    draw_focus_line(context.canvas, rect, label_color(context.palette, flags));
  }
  if (popup_indicator) {
    draw_drop_down(context, rect, flags);
  }
}

void GreybirdControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  draw_surface(context, rect, button_radii(std::nullopt, borders), flags);
}

// --- Check boxes and radio buttons ---

void GreybirdControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags flags) const {
  rect = draw_mark(context, rect, check_radius, Sign::check, flags);
}

void GreybirdControlLook::draw_radio_button(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags) const {
  rect = draw_mark(context, rect, radio_radius, Sign::dot, flags);
}

// --- Text fields ---

std::optional<gfx::Color> GreybirdControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  return field_color(palette, flags);
}

void GreybirdControlLook::draw_text_control_border(DrawContext& context,
                                                   gfx::Rect& rect,
                                                   const gfx::Color& /*base*/,
                                                   ControlStateFlags flags,
                                                   BorderFlags borders) const {
  const Palette& palette = context.palette;
  gfx::Color line = border_shade.for_palette(palette);
  if (!flags.has(ControlState::disabled)) {
    if (flags.has(ControlState::invalid)) {
      line = palette.get(ColorRole::failure);
    } else if (shows_focus(flags)) {
      line = accent_of(palette);
    }
  }
  draw_box(context.canvas,
           {.rect = rect, .radii = radii_of(corner_radius, borders)},
           plain_face(field_color(palette, flags)), plain_line(line), borders);
  rect = inset_sides(rect, line_width, borders);
}

void GreybirdControlLook::draw_spinner_button(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags,
                                              BorderFlags borders) const {
  if (!has_area(rect)) {
    return;
  }
  // the field's surface goes on below it, with a line at its left; the focus is
  // the field's
  const Palette& palette = context.palette;
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, spinner_line.for_palette(palette),
             Border::left);
  // NewGUI's spinner says activated for a button the mouse holds
  const bool pressed = flags.has(ControlState::clicked) || is_on(flags);
  if (pressed && !flags.has(ControlState::disabled) && has_area(inside)) {
    const gfx::Radii corners =
        inner_radii(radii_of(corner_radius, borders), line_width);
    context.canvas.fill_rrect(
        {.rect = inside,
         .radii = {.tl = 0, .tr = corners.tr, .br = corners.br, .bl = 0}},
        {.color = spinner_pressed.for_palette(palette)});
  }
  rect = square_in(inside, std::min({scaled(spinner_sign, context.text),
                                     inside.width(), inside.height()}));
}

std::optional<gfx::Color> GreybirdControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the theme keeps the selection's color without the focus
  return accent_of(palette);
}

// --- Sliders ---

gfx::Color GreybirdControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return groove.for_palette(palette);
}

void GreybirdControlLook::draw_slider_bar(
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
  draw_groove(
      context, bar,
      falling_face(groove_from.of(done, palette), groove_to.of(done, palette)),
      disabled ? border_shade.for_palette(palette)
               : groove_line.of(done, palette));
  canvas.restore();
}

void GreybirdControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color fill_color, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_empty_groove(context, band_of(rect, slider_groove, orientation),
                    fill_color, flags.has(ControlState::disabled));
}

void GreybirdControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  // the rectangle keeps the room of the thumb's shadow
  const gfx::Rect circle =
      square_in(rect, std::max(rect.width(), rect.height()))
          .inset_by_copy(drop_room, drop_room);
  if (!has_area(rect) || !has_area(circle)) {
    return;
  }
  const Palette& palette = context.palette;
  const bool disabled = flags.has(ControlState::disabled);
  const bool pressed = !disabled && flags.has(ControlState::clicked);
  const bool raised = pressed || (!disabled && flags.has(ControlState::hover));
  gfx::Color line =
      (raised || disabled ? border_shade : thumb_line).for_palette(palette);
  if (pressed || shows_focus(flags)) {
    line = thumb_pressed_line.of(accent_of(palette), palette);
  }
  if (raised) {
    draw_drop(context.canvas, capsule_of(circle));
  }
  draw_box(context.canvas, capsule_of(circle),
           (raised ? raised_hover : thumb_rest).for_palette(palette),
           plain_line(line));
}

void GreybirdControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the theme has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void GreybirdControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void GreybirdControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = border_shade.for_palette(context.palette);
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

void GreybirdControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags) const {
  const gfx::Rect track = rect.inset_by_copy(drop_room, drop_room);
  if (!has_area(rect) || !has_area(track)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);

  gfx::Color line = border_shade.for_palette(palette);
  Face face = plain_face(disabled_fill.for_palette(palette));
  if (!disabled) {
    const gfx::Color accent = accent_of(palette);
    face = plain_face(switch_off.for_palette(palette));
    if (on) {
      face = falling_face(switch_from.of(accent, palette), accent);
      line = switch_line.of(accent, palette);
    }
    face.first = over(switch_shade, face.from);
  }
  draw_box(canvas, capsule_of(track), face, plain_line(line));

  // the thumb is as high as the track, its line over the track's
  const float side = std::min(track.width(), track.height());
  const float x = on ? track.x1 - side : track.x0;
  const gfx::RRect thumb = capsule_of({x, track.y0, x + side, track.y0 + side});
  Face surface = button_face.for_palette(palette);
  if (disabled) {
    surface = falling_face(surface.from, surface.to);
  } else {
    draw_drop(canvas, thumb);
    surface = flags.has(ControlState::hover) ? raised_hover.for_palette(palette)
                                             : surface;
    surface.last = switch_last.for_palette(palette);
  }
  draw_box(canvas, thumb, surface, plain_line(line));
  if (shows_focus(flags)) {
    const gfx::Rect outer =
        thumb.rect.inset_by_copy(switch_focus_inset, switch_focus_inset);
    const gfx::Rect inner = outer.inset_by_copy(line_width, line_width);
    if (has_area(outer) && has_area(inner)) {
      canvas.fill_ring(capsule_of(outer), capsule_of(inner),
                       {.color = palette.get(ColorRole::panel_text)
                                     .with_alpha(switch_focus_opacity)});
    }
  }
}

// --- Arrows ---

void GreybirdControlLook::draw_arrow_shape(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ArrowDirection direction, ControlStateFlags flags, float /*tint*/) const {
  // the theme draws every arrow in the text's color, not in a tint of what
  // lies below it
  draw_arrow(context.canvas, rect, direction,
             arrow_color(context.palette, flags),
             scaled(2 * arrow_half, context.text) / 2);
}

}  // namespace greybirdlook::details

namespace greybirdlook {

std::shared_ptr<const ngui::look::ControlLook> create_greybird_look() {
  return std::make_shared<const details::GreybirdControlLook>();
}

std::expected<void, ngui::Error> register_greybird_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(greybird_look_id), create_greybird_look);
}

}  // namespace greybirdlook
