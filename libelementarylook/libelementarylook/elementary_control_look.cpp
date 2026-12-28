// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libelementarylook/private/elementary_control_look.hpp>

#include <libelementarylook/elementary_look.hpp>
#include <libelementarylook/private/elementary_colors.hpp>
#include <libelementarylook/private/elementary_drawing.hpp>
#include <libelementarylook/private/elementary_window_decorator.hpp>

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

// The controls of the elementary look: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/elementary-look.md.

namespace elementarylook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 25;
constexpr float menu_field_size = 27;
constexpr float button_side_inset = 7;
constexpr FaceShade pressed_face{
    .first = {.light = hex(0xD9D9D9), .dark = hex(0x272727)},
    .from = {.light = hex(0xEEEEEE), .dark = hex(0x2B2B2B)},
    .to = {.light = hex(0xEEEEEE), .dark = hex(0x2B2B2B)},
    .edge = Shade{.light = hex(0xE3E3E3), .dark = hex(0x292929)}};
constexpr FaceShade flat_on_face{
    .first = {.light = hex(0xC8C8C8), .dark = hex(0x474747)},
    .from = {.light = hex(0xDCDCDC), .dark = hex(0x4F4F4F)},
    .to = {.light = hex(0xDCDCDC), .dark = hex(0x4F4F4F)},
    .edge = Shade{.light = hex(0xD2D2D2), .dark = hex(0x4B4B4B)}};
constexpr FaceShade disabled_face{
    .first = {.light = hex(0xF8F8F8), .dark = hex(0x393939)},
    .from = {.light = hex(0xF7F7F7), .dark = hex(0x323232)},
    .to = {.light = hex(0xF7F7F7), .dark = hex(0x323232)}};

// How the theme derives the surfaces on the accent from it: the light ones let
// the window shine through, the dark ones are the accent darkened
constexpr float default_first = 0.13F;
constexpr float default_from = 0.2F;
constexpr float default_to = 0.25F;
constexpr float default_line_factor = 0.9F;
constexpr float default_line = 0.5F;
constexpr float default_pressed_line_factor = 0.7F;
constexpr float dark_default = 0.57F;
constexpr float dark_default_first = 0.13F;
constexpr float dark_default_from = 0.05F;
constexpr float dark_default_to = 0.02F;
constexpr float dark_default_pressed = 0.55F;
constexpr float dark_default_pressed_line = 0.28F;

// The arrow of a drop-down: its middle from the button's right edge, and the
// room for it
constexpr float drop_down_inset = 16;
constexpr float drop_down_room = 26;
constexpr float spinner_sign = 16;

// --- Check boxes and radio buttons ---
constexpr float mark_size = 15;
constexpr float check_radius = 3;
constexpr float radio_radius = 7.5F;
constexpr Shade mark_line{.light = hex(0xC8C8C8), .dark = hex(0x2D2D2D)};
constexpr FaceShade pressed_mark{
    .first = {.light = hex(0xEFEFEF), .dark = hex(0x4E4E4E)},
    .from = {.light = hex(0xEEEEEE), .dark = hex(0x434343)},
    .to = {.light = hex(0xEEEEEE), .dark = hex(0x404040)}};
constexpr Shade pressed_mark_line{.light = hex(0xBEBEBE),
                                  .dark = hex(0x2B2B2B)};
constexpr Shade disabled_mark_fill{.light = hex(0xF6F6F6),
                                   .dark = hex(0x313131)};
constexpr Shade disabled_mark_line{.light = hex(0xDEDEDE),
                                   .dark = hex(0x2A2A2A)};
constexpr Shade disabled_sign{.light = hex(0xC8C8C8), .dark = hex(0x646464)};
constexpr gfx::Color check_sign = hex(0xFFFFFF);
constexpr gfx::Rect mixed_line{3, 6, 12, 9};
constexpr float mixed_radius = 1;
// the border of what is filled with the accent in the light variant
constexpr float accent_line_factor = 0.8F;
constexpr gfx::Color pressed_veil = hex(0x000000, 0.05F);

// --- Sliders and switches ---
// both keep the ring's room around them
constexpr float slider_thumb = 17;
constexpr float slider_groove = 6;
constexpr Shade groove{.light = hex(0xEEEEEE), .dark = hex(0x313131)};
constexpr Shade groove_line{.light = hex(0xBEBEBE), .dark = hex(0x222222)};
constexpr Shade groove_done{.light = hex(0x656565), .dark = hex(0xC2C2C2)};
constexpr Shade groove_done_line{.light = hex(0x414141), .dark = hex(0x222222)};
constexpr Shade disabled_done{.light = hex(0xBEBEBE), .dark = hex(0x646464)};
constexpr Shade disabled_done_line{.light = hex(0x9A9A9A),
                                   .dark = hex(0x222222)};
// the line around the thumb, over the groove, at its top and its bottom
constexpr Shade thumb_line_top{.light = hex(0x000000, 0.2F),
                               .dark = hex(0x000000, 0.27F)};
constexpr Shade thumb_line_bottom{.light = hex(0x000000, 0.28F),
                                  .dark = hex(0x000000, 0.38F)};
constexpr float tick_length = 4;
constexpr gfx::Size switch_area{52, 27};
constexpr Shade switch_off{.light = hex(0xEEEEEE), .dark = hex(0x2E2E2E)};
constexpr Shade switch_line{.light = hex(0xBEBEBE), .dark = hex(0x202020)};
constexpr Shade switch_thumb_top{.light = hex(0x000000, 0.24F),
                                 .dark = hex(0x000000, 0.37F)};
constexpr Shade switch_thumb_bottom{.light = hex(0x000000, 0.44F),
                                    .dark = hex(0x000000, 0.53F)};
// the accent of a switch that is on, disabled, over the window
constexpr Shade switch_disabled{.light = hex(0x000000, 0.55F),
                                .dark = hex(0x000000, 0.47F)};
constexpr float switch_disabled_line = 0.8F;

// --- Text fields ---
constexpr float field_size = 37;
constexpr FaceShade field_face{
    .first = {.light = hex(0xE8E8E8), .dark = hex(0x343434)},
    .from = {.light = hex(0xFFFFFF), .dark = hex(0x3A3A3A)},
    .to = {.light = hex(0xFFFFFF), .dark = hex(0x3A3A3A)},
    .edge = Shade{.light = hex(0xF3F3F3), .dark = hex(0x373737)}};
constexpr FaceShade disabled_field_face{
    .first = {.light = hex(0xE8E8E8), .dark = hex(0x2D2D2D)},
    .from = {.light = hex(0xF3F3F3), .dark = hex(0x2F2F2F)},
    .to = {.light = hex(0xF3F3F3), .dark = hex(0x2F2F2F)}};
constexpr Shade disabled_field_line{.light = hex(0xC2C2C2),
                                    .dark = hex(0x212121)};
constexpr float text_side_inset = 7;
constexpr Shade spinner_line{.light = hex(0xE6E6E6), .dark = hex(0x343434)};
constexpr Shade spinner_pressed{.light = hex(0xF3F3F3), .dark = hex(0x313131)};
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

// \a color with \a amount of white over it.
gfx::Color lit(const gfx::Color& color, float amount) {
  return over(hex(0xFFFFFF, amount), color);
}

// The surface and the border of a control; what is empty is not drawn.
struct Box {
  std::optional<Face> face;
  std::optional<gfx::Color> line;
};

// The default button: the theme's suggested action, in tones of the accent.
Box default_box(const Palette& palette, bool pressed) {
  const gfx::Color accent = accent_of(palette);
  if (palette.is_dark()) {
    if (pressed) {
      return {.face = plain_face(darker(accent, dark_default_pressed)),
              .line = darker(accent, dark_default_pressed_line)};
    }
    const gfx::Color base = darker(accent, dark_default);
    return {.face = Face{.first = lit(base, dark_default_first),
                         .from = lit(base, dark_default_from),
                         .to = lit(base, dark_default_to)},
            .line = border_shade.dark};
  }
  const gfx::Color window = palette.get(ColorRole::panel_background);
  const auto tone = [&](float opacity) {
    return over(accent.with_alpha(opacity), window);
  };
  if (pressed) {
    return {.face = plain_face(tone(default_to)),
            .line = over(darker(accent, default_pressed_line_factor)
                             .with_alpha(default_line),
                         window)};
  }
  return {
      .face = Face{.first = tone(default_first),
                   .from = tone(default_from),
                   .to = tone(default_to)},
      .line = over(darker(accent, default_line_factor).with_alpha(default_line),
                   window)};
}

Box flat_box(const Palette& palette, ControlStateFlags flags) {
  if (is_on(flags)) {
    const Face face = flat_on_face.for_palette(palette);
    return {.face = face, .line = face.edge};
  }
  if (flags.has(ControlState::clicked)) {
    const Face face = pressed_face.for_palette(palette);
    return {.face = face, .line = face.edge};
  }
  return {};
}

// The theme does not mark a button under the mouse.
Box button_box(const Palette& palette, ControlStateFlags flags) {
  const bool flat = flags.has(ControlState::flat);
  if (flags.has(ControlState::disabled)) {
    if (flat && !is_on(flags)) {
      return {};
    }
    return {.face = disabled_face.for_palette(palette),
            .line = disabled_border.for_palette(palette)};
  }
  if (flat) {
    return flat_box(palette, flags);
  }
  const bool pressed = flags.has(ControlState::clicked) || is_on(flags);
  if (flags.has(ControlState::default_button)) {
    return default_box(palette, pressed);
  }
  if (pressed) {
    return {.face = pressed_face.for_palette(palette),
            .line = pressed_border.for_palette(palette)};
  }
  return {.face = button_face.for_palette(palette),
          .line = palette.get(ColorRole::control_border)};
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
             ArrowDirection::down, arrow_color(context.palette, flags), half);
}

// The ring of the focus inside the edge \a rect of a control that has no room
// for it outside, over its surface.
void draw_inner_ring(DrawContext& context, const gfx::RRect& edge,
                     float width) {
  draw_focus_ring(context.canvas, context.palette,
                  {.rect = edge.rect.inset_by_copy(width, width),
                   .radii = inner_radii(edge.radii, width)},
                  width);
}

// The box of a check box or radio button that is on: the accent, a little
// lighter towards its top.
Box marked_box(const Palette& palette, bool pressed) {
  constexpr float dark_first = 0.08F;
  constexpr float first = 0.44F;
  constexpr float edge = 0.28F;
  constexpr float from = 0.19F;
  constexpr float to = 0.04F;
  gfx::Color accent = accent_of(palette);
  if (pressed) {
    accent = over(pressed_veil, accent);
  }
  if (palette.is_dark()) {
    return {.face = Face{.first = lit(accent, dark_first),
                         .from = accent,
                         .to = accent},
            .line = border_shade.dark};
  }
  return {.face = Face{.first = lit(accent, first),
                       .from = lit(accent, from),
                       .to = lit(accent, to),
                       .edge = lit(accent, edge)},
          .line = darker(accent, accent_line_factor)};
}

Box mark_box(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return {.face = plain_face(disabled_mark_fill.for_palette(palette)),
            .line = disabled_mark_line.for_palette(palette)};
  }
  const bool pressed = flags.has(ControlState::clicked);
  // a mixed one keeps the box of one that is off
  if (flags.has(ControlState::activated) &&
      !flags.has(ControlState::partially_activated)) {
    return marked_box(palette, pressed);
  }
  return pressed ? Box{.face = pressed_mark.for_palette(palette),
                       .line = pressed_mark_line.for_palette(palette)}
                 : Box{.face = button_face.for_palette(palette),
                       .line = mark_line.for_palette(palette)};
}

// A check box or radio button in the middle of \a rect, rounded by \a radius
// at the theme's size, with its sign; gives the square of its box.
gfx::Rect draw_mark(DrawContext& context, const gfx::Rect& rect, float radius,
                    ControlStateFlags flags) {
  const gfx::Rect square =
      square_in(rect, std::max(rect.width(), rect.height()));
  if (!has_area(square)) {
    return square;
  }
  const float unit = square.width() / mark_size;
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const gfx::RRect box{.rect = square,
                       .radii = gfx::Radii::uniform(radius * unit)};
  const Box look = mark_box(palette, flags);
  const bool mixed = flags.has(ControlState::partially_activated);
  const bool checked = flags.has(ControlState::activated) && !mixed;
  gfx::Color line = look.line.value_or(mark_line.for_palette(palette));
  if (shows_focus(flags)) {
    // \a rect has the room of mark_focus_insets() around it
    draw_focus_ring(canvas, palette, box);
    line = checked ? line : focused_line(palette, line);
  }
  draw_box(canvas, box, look.face, line);
  const bool disabled = flags.has(ControlState::disabled);
  if (mixed) {
    const gfx::Rect bar{
        square.x0 + (mixed_line.x0 * unit), square.y0 + (mixed_line.y0 * unit),
        square.x0 + (mixed_line.x1 * unit), square.y0 + (mixed_line.y1 * unit)};
    canvas.fill_rrect(
        {.rect = bar, .radii = gfx::Radii::uniform(mixed_radius * unit)},
        {.color = disabled ? disabled_sign.for_palette(palette)
                           : palette.get(ColorRole::control_mark)});
  } else if (checked) {
    draw_check_mark(canvas, square,
                    disabled ? disabled_sign.for_palette(palette) : check_sign);
  }
  return square;
}

// The groove of a slider, or a part of it.
void draw_groove(DrawContext& context, const gfx::Rect& rect,
                 const gfx::Color& fill, const gfx::Color& line) {
  if (has_area(rect)) {
    draw_box(context.canvas, capsule_of(rect), plain_face(fill), line);
  }
}

// A round thumb in the theme's surface with a line of falling opacity around
// it, over what lies below. \a rect is the line's outer edge.
void draw_round_thumb(DrawContext& context, const gfx::Rect& rect,
                      const gfx::Paint& line, const Face& face) {
  const gfx::Rect body = rect.inset_by_copy(line_width, line_width);
  if (!has_area(rect) || !has_area(body)) {
    return;
  }
  context.canvas.fill_ring(capsule_of(rect), capsule_of(body), line);
  draw_face(context.canvas, capsule_of(body), face);
}

// The surface of a text field in a state.
Face field_colors(const Palette& palette, ControlStateFlags flags) {
  return (flags.has(ControlState::disabled) ? disabled_field_face : field_face)
      .for_palette(palette);
}

}  // namespace

ElementaryControlLook::ElementaryControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo ElementaryControlLook::info() const {
  // The theme shows the font of the desktop's settings, Inter unless the user
  // chose another one.
  return {.id = elementary_look_id,
          .display_name = "elementary",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> ElementaryControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<ElementaryWindowDecorator>(text);
}

std::optional<Palette> ElementaryControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return elementary_palette(dark, accent);
}

// --- Labels ---

layout::Alignment ElementaryControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float ElementaryControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float ElementaryControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: disabled in elementary's gray instead of the
// base's own.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags given,
             const gfx::Color* text_color)
      : flags(given) {
    if (given.has(ControlState::disabled)) {
      color = disabled_text.for_palette(palette);
      flags = given & ~ControlStateFlags(ControlState::disabled);
    } else if (given.has(ControlState::default_button)) {
      color = accent_text(palette);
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

void ElementaryControlLook::draw_label(DrawContext& context,
                                       std::string_view label, gfx::Rect rect,
                                       const gfx::Color& base,
                                       ControlStateFlags flags,
                                       const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void ElementaryControlLook::draw_label(DrawContext& context,
                                       std::string_view label, gfx::Rect rect,
                                       const gfx::Color& base,
                                       ControlStateFlags flags,
                                       const layout::Alignment& alignment,
                                       const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void ElementaryControlLook::draw_label(DrawContext& context,
                                       std::string_view label,
                                       const gfx::Color& base,
                                       ControlStateFlags flags,
                                       const gfx::Point& where,
                                       const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void ElementaryControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.text_color());
}

// --- Sizes ---

Insets ElementaryControlLook::frame_insets(const text::TextSystem& text,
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

Insets ElementaryControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> ElementaryControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs, 23 with their border, in the bar's own
  constexpr float tab_bar_height = 28;
  switch (kind) {
    case ControlKind::button:
      return scaled(button_size, text);
    case ControlKind::menu_field:
      return scaled(menu_field_size, text);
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

Insets ElementaryControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(line_width, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets ElementaryControlLook::mark_focus_insets(
    const text::TextSystem& text) const {
  // widgets::CheckBox puts its box this far from its top but its label in the
  // middle of its height, which is the font's and 7 pixels: the room centers
  // the box beside the label
  constexpr float label_room = 7;
  const text::FontHeight font = text.height(text::FontRole::plain);
  const float height = std::ceil(font.ascent + font.descent) + label_room;
  const float room =
      std::max(focus_width, std::floor((height - scaled(mark_size, text)) / 2));
  return {
      .left = focus_width, .top = room, .right = focus_width, .bottom = room};
}

Insets ElementaryControlLook::button_focus_insets(
    const text::TextSystem& /*text*/, ControlStateFlags /*flags*/) const {
  return {.left = focus_width,
          .top = focus_width,
          .right = focus_width,
          .bottom = focus_width};
}

std::optional<gfx::Color> ElementaryControlLook::group_background(
    const Palette& palette) const {
  // The window's color, so that nothing is filled to see. With it
  // widgets::GroupBox asks for the label's place (group_label_insets()).
  return palette.get(ColorRole::panel_background);
}

std::optional<Insets> ElementaryControlLook::group_label_insets(
    const text::TextSystem& /*text*/) const {
  // inside the border, which the theme does not open for the label
  constexpr float margin = 4;
  return Insets{.left = line_width + margin,
                .top = line_width + margin,
                .right = line_width + margin,
                .bottom = margin};
}

text::FontRole ElementaryControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> ElementaryControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{
      .left = 0, .top = line_width, .right = line_width, .bottom = line_width};
}

std::optional<gfx::Size> ElementaryControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation /*orientation*/) const {
  const float side = scaled(slider_thumb, text) + (2 * focus_width);
  return gfx::Size{side, side};
}

gfx::Size ElementaryControlLook::switch_size(
    const text::TextSystem& text) const {
  return {scaled(switch_area.w, text) + (2 * focus_width),
          scaled(switch_area.h, text) + (2 * focus_width)};
}

// --- Buttons and drop-downs ---

void ElementaryControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void ElementaryControlLook::draw_button_focus_ring(
    DrawContext& context, const gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  const gfx::RRect button{.rect = rect.inset_by_copy(focus_width, focus_width),
                          .radii = gfx::Radii::uniform(corner_radius)};
  if (!shows_focus(flags) || !has_area(button.rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  if (flags.has(ControlState::flat) && !flags.has(ControlState::clicked) &&
      !is_on(flags)) {
    // a button without a border has the pale accent instead of the ring
    canvas.fill_rrect(button,
                      {.color = pale_accent(
                           palette, palette.get(ColorRole::panel_background))});
    return;
  }
  draw_focus_ring(canvas, palette, button);
  if (!palette.is_dark() && !flags.has(ControlState::default_button)) {
    draw_box(canvas, button, std::nullopt, accent_of(palette));
  }
}

void ElementaryControlLook::do_draw_button_background(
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

void ElementaryControlLook::do_draw_button_with_pop_up_background(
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

void ElementaryControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // widgets::MenuField leaves a pixel between the frame and its bar, which
  // draws the background: the frame's surface lies below both
  const gfx::RRect outer{.rect = rect, .radii = button_radii(radii, borders)};
  draw_frame(context, rect, outer.radii, flags, borders);
  if (shows_focus(flags) && has_area(rect)) {
    const Palette& palette = context.palette;
    const gfx::Color line = palette.get(ColorRole::control_border);
    draw_box(context.canvas, outer, std::nullopt, focused_line(palette, line),
             borders);
    draw_inner_ring(
        context, {.rect = rect, .radii = inner_radii(outer.radii, line_width)},
        focus_width);
  }
}

void ElementaryControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // Without the first row and the edge, which are the frame's: the bar begins a
  // pixel inside it.
  const gfx::Radii inside =
      inner_radii(button_radii(radii, ngui::look::all_borders), 2 * line_width);
  if (const Box box = button_box(context.palette, flags);
      has_area(rect) && box.face.has_value()) {
    context.canvas.fill_rrect(
        {.rect = rect, .radii = inside},
        falling_paint(rect, box.face->from, box.face->to));
  }
  if (shows_focus(flags) && has_area(rect)) {
    // what is left of the frame's ring
    draw_inner_ring(context, {.rect = rect, .radii = inside},
                    focus_width - line_width);
  }
  if (popup_indicator && has_area(rect)) {
    draw_drop_down(context, rect, flags);
  }
}

void ElementaryControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  draw_surface(context, rect, button_radii(std::nullopt, borders), flags);
}

// --- Check boxes and radio buttons ---

void ElementaryControlLook::draw_check_box(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags flags) const {
  rect = draw_mark(context, rect, check_radius, flags);
}

void ElementaryControlLook::draw_radio_button(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags) const {
  rect = draw_mark(context, rect, radio_radius, flags);
}

// --- Text fields ---

std::optional<gfx::Color> ElementaryControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  return field_colors(palette, flags).from;
}

void ElementaryControlLook::draw_text_control_border(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  const Palette& palette = context.palette;
  const gfx::RRect outer{.rect = rect,
                         .radii = radii_of(corner_radius, borders)};
  gfx::Color line = border_shade.for_palette(palette);
  if (flags.has(ControlState::disabled)) {
    line = disabled_field_line.for_palette(palette);
  } else if (flags.has(ControlState::invalid)) {
    line = palette.get(ColorRole::failure);
  } else if (shows_focus(flags)) {
    line = focused_line(palette, line);
  }
  draw_box(context.canvas, outer, field_colors(palette, flags), line, borders);
  if (shows_focus(flags)) {
    // the field has no room around it: the ring lies inside its border
    draw_inner_ring(context,
                    {.rect = inset_sides(rect, line_width, borders),
                     .radii = inner_radii(outer.radii, line_width)},
                    focus_width);
  }
  rect = inset_sides(rect, line_width, borders);
}

void ElementaryControlLook::draw_spinner_button(DrawContext& context,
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

std::optional<gfx::Color> ElementaryControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the theme keeps the selection's color without the focus
  return pale_accent(palette, palette.get(ColorRole::document_background));
}

// --- Sliders ---

gfx::Color ElementaryControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return groove.for_palette(palette);
}

void ElementaryControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_groove, orientation);
  if (!has_area(bar)) {
    return;
  }
  const Palette& palette = context.palette;
  const bool disabled = flags.has(ControlState::disabled);
  draw_groove(context, bar,
              disabled ? groove.for_palette(palette) : right_fill_color,
              groove_line.for_palette(palette));
  // widgets::Slider gives another color for the part before the thumb only
  // when the application asked for one; the theme always fills it, in gray
  gfx::Color done = left_fill_color;
  gfx::Color done_line = darker(done, accent_line_factor);
  if (disabled) {
    done = disabled_done.for_palette(palette);
    done_line = disabled_done_line.for_palette(palette);
  } else if (left_fill_color == right_fill_color) {
    done = groove_done.for_palette(palette);
    done_line = groove_done_line.for_palette(palette);
  }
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
  draw_groove(context, bar, done, done_line);
  canvas.restore();
}

void ElementaryControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color fill_color, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_groove(context, band_of(rect, slider_groove, orientation),
              flags.has(ControlState::disabled)
                  ? groove.for_palette(context.palette)
                  : fill_color,
              groove_line.for_palette(context.palette));
}

void ElementaryControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  // a disabled slider has none; the rectangle keeps the ring's room
  const gfx::Rect circle =
      square_in(rect, std::max(rect.width(), rect.height()))
          .inset_by_copy(focus_width, focus_width);
  if (flags.has(ControlState::disabled) || !has_area(rect) ||
      !has_area(circle)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Paint line = falling_paint(circle, thumb_line_top.for_palette(palette),
                                  thumb_line_bottom.for_palette(palette));
  if (shows_focus(flags)) {
    draw_focus_ring(context.canvas, palette, capsule_of(circle));
    if (!palette.is_dark()) {
      line = {.color = accent_of(palette)};
    }
  }
  draw_round_thumb(context, circle, line, button_face.for_palette(palette));
}

void ElementaryControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the theme has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void ElementaryControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void ElementaryControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = groove_line.for_palette(context.palette);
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

void ElementaryControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const gfx::Rect track = rect.inset_by_copy(focus_width, focus_width);
  if (!has_area(track)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const bool on = flags.has(ControlState::activated);
  const bool disabled = flags.has(ControlState::disabled);
  const bool focused = shows_focus(flags);
  if (focused) {
    draw_focus_ring(canvas, palette, capsule_of(track));
  }

  gfx::Color line = switch_line.for_palette(palette);
  Face face = plain_face(switch_off.for_palette(palette));
  if (on) {
    constexpr float light_from = 0.18F;
    constexpr float dark_from = 0.03F;
    gfx::Color accent = accent_of(palette);
    line = palette.is_dark() ? border_shade.dark
                             : darker(accent, accent_line_factor);
    if (disabled) {
      const float opacity = switch_disabled.for_palette(palette).a;
      accent = over(accent.with_alpha(opacity),
                    palette.get(ColorRole::panel_background));
    }
    const gfx::Color from =
        lit(accent, palette.is_dark() ? dark_from : light_from);
    face = {.first = from, .from = from, .to = accent};
  }
  if (focused) {
    line = focused_line(palette, line);
  }
  if (disabled) {
    line = over(line.with_alpha(switch_disabled_line),
                palette.get(ColorRole::panel_background));
  }
  draw_box(canvas, capsule_of(track), face, line);

  // the thumb is as high as the track, its line over the track's
  const float side = std::min(track.width(), track.height());
  const float x = on ? track.x1 - side : track.x0;
  const gfx::Rect thumb{x, track.y0, x + side, track.y0 + side};
  const float faded = disabled ? switch_disabled_line : 1;
  const auto line_end = [&](const Shade& shade) {
    const gfx::Color color = shade.for_palette(palette);
    return color.with_alpha(color.a * faded);
  };
  const gfx::Paint thumb_line =
      focused && !palette.is_dark()
          ? gfx::Paint{.color = accent_of(palette)}
          : falling_paint(thumb, line_end(switch_thumb_top),
                          line_end(switch_thumb_bottom));
  draw_round_thumb(
      context, thumb, thumb_line,
      (disabled ? disabled_face : button_face).for_palette(palette));
}

// --- Arrows ---

void ElementaryControlLook::draw_arrow_shape(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ArrowDirection direction, ControlStateFlags flags, float /*tint*/) const {
  // the theme draws every arrow in the text's color, not in a tint of what
  // lies below it
  draw_arrow(context.canvas, rect, direction,
             arrow_color(context.palette, flags),
             scaled(2 * arrow_half, context.text) / 2);
}

}  // namespace elementarylook::details

namespace elementarylook {

std::shared_ptr<const ngui::look::ControlLook> create_elementary_look() {
  return std::make_shared<const details::ElementaryControlLook>();
}

std::expected<void, ngui::Error> register_elementary_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(elementary_look_id), create_elementary_look);
}

}  // namespace elementarylook
