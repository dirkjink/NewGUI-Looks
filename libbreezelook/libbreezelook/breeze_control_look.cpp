// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbreezelook/private/breeze_control_look.hpp>

#include <libbreezelook/breeze_look.hpp>
#include <libbreezelook/private/breeze_colors.hpp>
#include <libbreezelook/private/breeze_drawing.hpp>
#include <libbreezelook/private/breeze_window_decorator.hpp>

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

// The controls of the Breeze look: labels, buttons, check boxes, text fields,
// sliders and switches. Menus and lists are in breeze_control_look_lists.cpp,
// tabs, frames and bars in breeze_control_look_containers.cpp. All sizes and
// colors: docs/breeze-look.md.

namespace breezelook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
// A button's frame is 32 high and stands in 34: the row below it is for the
// line of its shadow, the one above keeps it in the middle.
constexpr float button_size = 34;
constexpr float button_margin = 1;
constexpr float button_side_inset = 6;
constexpr Ink on_shade{0.125F};
constexpr gfx::Color shadow_line = hex(0x000000, 0.125F);
// the border of the default button: the accent over the usual one
constexpr Tint default_line{0.5F};
constexpr Shade disabled_on{.light = hex(0xE7E7E7), .dark = hex(0x303336)};
constexpr Shade disabled_flat_on{.light = hex(0xE6E7E8), .dark = hex(0x2A2D2F)};
constexpr Shade disabled_default{.light = hex(0xEEEEEE), .dark = hex(0x25282C)};
constexpr Shade disabled_default_line{.light = hex(0xE2E3E4),
                                      .dark = hex(0x2A2D30)};
// a drop-down's arrow: its middle from the frame's right edge
constexpr float drop_down_inset = 11;
constexpr float drop_down_room = 20;
// a spinner's buttons, inside its field
constexpr float spinner_sign = 16;

// --- Check boxes and radio buttons ---
constexpr float mark_size = 16;
constexpr float mark_side_room = 2;
constexpr float check_radius = 4.5F;
constexpr gfx::Color mark_pressed = hex(0x000000, 0.09F);
constexpr Shade mark_disabled_line{.light = hex(0xD6D7D9),
                                   .dark = hex(0x2D3033)};
constexpr Shade mark_disabled_on{.light = hex(0xECEDED), .dark = hex(0x24272B)};
constexpr Shade mark_disabled_on_line{.light = hex(0xE3E5E7),
                                      .dark = hex(0x1F2124)};
constexpr Shade mark_disabled{.light = hex(0xAAABAC), .dark = hex(0x606263)};
// the three dots of the mixed state: their left edges, their top, their side
constexpr std::array mixed_dots{3.0F, 7.0F, 11.0F};
constexpr float mixed_top = 7;
constexpr float mixed_side = 2;
constexpr float radio_dot = 6;

// --- Sliders and switches ---
constexpr float slider_thumb = 20;  // with a margin of 1 for its shadow
constexpr Ink groove{0.14F};
constexpr Shade disabled_groove{.light = hex(0xD9DCDD), .dark = hex(0x2A2B2E)};
constexpr Ink disabled_groove_line{0.08F};
constexpr float tick_length = 4;
constexpr gfx::Size switch_track{38, 20};
constexpr float switch_groove = 14;

// --- Text fields ---
constexpr float field_size = 32;
constexpr Shade disabled_field{.light = hex(0xF3F3F3), .dark = hex(0x131517)};
constexpr float text_side_inset = 8;
// what widgets::TextView keeps above and below its line
constexpr float text_view_inset = 1;

// The height a text field's text view needs for one line.
float text_view_height(const text::TextSystem& system) {
  const text::FontHeight height = system.height(text::FontRole::plain);
  return std::ceil(height.ascent + height.descent + height.leading + 1) +
         (2 * text_view_inset);
}

// Whether a control's border has the accent's color: the theme shows the
// mouse and the keyboard focus the same.
bool is_marked(ControlStateFlags flags) {
  return !flags.has(ControlState::disabled) &&
         flags.has_any(ControlState::hover | ControlState::focused |
                       ControlState::clicked);
}

bool is_on(ControlStateFlags flags) {
  return flags.has_any(ControlState::activated |
                       ControlState::partially_activated);
}

// The surface and the border of a control; what is empty is not drawn.
struct Box {
  std::optional<gfx::Color> fill;
  std::optional<gfx::Color> line;
};

Box disabled_button(const Palette& palette, ControlStateFlags flags) {
  const bool flat = flags.has(ControlState::flat);
  if (is_on(flags) || flags.has(ControlState::clicked)) {
    return {
        .fill = (flat ? disabled_flat_on : disabled_on).for_palette(palette),
        .line = disabled_border.for_palette(palette)};
  }
  if (flat) {
    return {};
  }
  if (flags.has(ControlState::default_button)) {
    return {.fill = disabled_default.for_palette(palette),
            .line = disabled_default_line.for_palette(palette)};
  }
  return {.fill = disabled_fill.for_palette(palette),
          .line = disabled_border.for_palette(palette)};
}

Box button_box(const Palette& palette, ControlStateFlags flags) {
  if (flags.has(ControlState::disabled)) {
    return disabled_button(palette, flags);
  }
  const bool flat = flags.has(ControlState::flat);
  const ColorRole below =
      flat ? ColorRole::panel_background : ColorRole::control_background;
  const gfx::Color accent = accent_of(palette);
  const gfx::Color border = palette.get(ColorRole::control_border);
  const bool marked = is_marked(flags);
  if (flags.has(ControlState::clicked)) {
    return {.fill = pressed_tint.on(palette, below), .line = accent};
  }
  if (is_on(flags)) {
    return {.fill = on_shade.on(palette, below),
            .line = marked ? accent : border};
  }
  if (flat) {
    return {.fill = std::nullopt,
            .line = marked ? std::optional(accent) : std::nullopt};
  }
  if (flags.has(ControlState::default_button)) {
    return {.fill = hover_tint.on(palette, below),
            .line = marked
                        ? accent
                        : default_line.on(palette, ColorRole::control_border)};
  }
  return {.fill = palette.get(below), .line = marked ? accent : border};
}

// Whether the line of a shadow lies below a button: not when it is pressed.
bool throws_shadow(ControlStateFlags flags) {
  return !flags.has_any(ControlState::flat | ControlState::disabled |
                        ControlState::clicked) &&
         !is_on(flags);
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

// The part of a button's area its frame takes.
gfx::Rect frame_in(const gfx::Rect& rect, BorderFlags borders) {
  return {rect.x0, rect.y0 + (borders.has(Border::top) ? button_margin : 0),
          rect.x1, rect.y1 - (borders.has(Border::bottom) ? button_margin : 0)};
}

// A button in \a rect, which on return is the area inside its border.
void draw_frame(DrawContext& context, gfx::Rect& rect, const gfx::Radii& radii,
                ControlStateFlags flags, BorderFlags borders) {
  const gfx::RRect frame{.rect = frame_in(rect, borders), .radii = radii};
  const Box box = button_box(context.palette, flags);
  if (has_area(frame.rect) && box.line.has_value()) {
    if (throws_shadow(flags) && borders.has(Border::bottom)) {
      gfx::RRect shadow = frame;
      shadow.rect.y0 += line_width;
      shadow.rect.y1 += line_width;
      context.canvas.fill_rrect(shadow, {.color = shadow_line});
    }
    draw_box(context.canvas, frame, box.fill, *box.line, borders);
  }
  rect = inset_sides(frame.rect, line_width, borders);
}

// The surface inside draw_frame()'s border once more, since NewGUI draws the
// two apart. \a radii are the button's outer ones.
void draw_surface(DrawContext& context, const gfx::Rect& rect,
                  const gfx::Radii& radii, ControlStateFlags flags) {
  const Box box = button_box(context.palette, flags);
  if (has_area(rect) && box.fill.has_value()) {
    context.canvas.fill_rrect(
        {.rect = rect, .radii = inner_radii(radii, line_width)},
        {.color = *box.fill});
  }
}

// The color of an arrow on a control.
gfx::Color arrow_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? disabled_text.for_palette(palette)
             : arrow_shade.on(palette, ColorRole::control_background);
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

// The surface and border of a check box or radio button.
Box mark_box(const Palette& palette, ControlStateFlags flags) {
  const bool on = is_on(flags);
  if (flags.has(ControlState::disabled)) {
    return {
        .fill = (on ? mark_disabled_on : disabled_fill).for_palette(palette),
        .line = (on ? mark_disabled_on_line : mark_disabled_line)
                    .for_palette(palette)};
  }
  gfx::Color fill = palette.get(ColorRole::control_background);
  if (flags.has(ControlState::clicked)) {
    fill = over(mark_pressed, fill);
  }
  if (on) {
    return {.fill = over(pressed_tint.translucent(palette), fill),
            .line = accent_of(palette)};
  }
  // the focus is a line below the label (draw_label())
  const bool marked =
      flags.has_any(ControlState::hover | ControlState::clicked);
  return {
      .fill = fill,
      .line = marked ? accent_of(palette) : border_shade.for_palette(palette)};
}

gfx::Color mark_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? mark_disabled.for_palette(palette)
             : palette.get(ColorRole::control_mark);
}

// The box of a check box or radio button in the middle of \a rect, rounded by
// \a radius at the theme's size; gives the box.
gfx::Rect draw_mark_box(DrawContext& context, const gfx::Rect& rect,
                        float radius, ControlStateFlags flags) {
  const gfx::Rect square =
      square_in(rect, std::max(rect.width(), rect.height()));
  if (has_area(square)) {
    const Box box = mark_box(context.palette, flags);
    draw_box(
        context.canvas,
        {.rect = square,
         .radii = gfx::Radii::uniform(radius * square.width() / mark_size)},
        box.fill, box.line.value_or(gfx::Color{}));
  }
  return square;
}

// The thumb of a slider or switch, a round button; \a circle has the margin
// for its shadow around it.
void draw_thumb(DrawContext& context, const gfx::Rect& circle,
                ControlStateFlags flags) {
  const gfx::Rect frame = circle.inset_by_copy(button_margin, button_margin);
  if (!has_area(circle) || !has_area(frame)) {
    return;
  }
  const Palette& palette = context.palette;
  const bool disabled = flags.has(ControlState::disabled);
  if (!disabled && !flags.has(ControlState::clicked)) {
    context.canvas.fill_ellipse(
        {frame.x0, frame.y0 + line_width, frame.x1, frame.y1 + line_width},
        {.color = shadow_line});
  }
  gfx::Color line = palette.get(ColorRole::control_border);
  if (disabled) {
    line = disabled_border.for_palette(palette);
  } else if (is_marked(flags)) {
    line = accent_of(palette);
  }
  draw_box(context.canvas, capsule_of(frame),
           disabled ? disabled_fill.for_palette(palette)
                    : palette.get(ColorRole::control_background),
           line);
}

// The groove of a slider or switch, empty.
void draw_empty_groove(DrawContext& context, const gfx::Rect& rect,
                       const gfx::Color& fill, ControlStateFlags flags) {
  const bool disabled = flags.has(ControlState::disabled);
  draw_groove(context.canvas, rect,
              disabled ? disabled_groove.for_palette(context.palette) : fill,
              (disabled ? disabled_groove_line : border_shade)
                  .translucent(context.palette));
}

// The surface of a text field in a state.
gfx::Color field_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? disabled_field.for_palette(palette)
             : palette.get(ColorRole::document_background);
}

}  // namespace

BreezeControlLook::BreezeControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo BreezeControlLook::info() const {
  // The theme shows the font of Plasma's settings, Noto Sans unless the user
  // chose another one.
  return {.id = breeze_look_id,
          .display_name = "Breeze",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> BreezeControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<BreezeWindowDecorator>(text);
}

std::optional<Palette> BreezeControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return breeze_palette(dark, accent);
}

// --- Labels ---

layout::Alignment BreezeControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float BreezeControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float BreezeControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: disabled in Breeze's gray instead of the
// base's own.
struct LabelStyle {
  LabelStyle(const Palette& palette, ControlStateFlags given,
             const gfx::Color* text_color)
      : flags(given) {
    if (given.has(ControlState::disabled)) {
      color = disabled_text.for_palette(palette);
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

// The focus of a check box or radio button: a line below the label, which
// begins at the left of \a rect and stands in the middle of its height.
void draw_label_focus(DrawContext& context, std::string_view label,
                      const gfx::Rect& rect) {
  constexpr float gap = 1;
  const text::FontHeight font = context.text.height(text::FontRole::plain);
  const float width = std::min(
      rect.width(),
      std::ceil(context.text.string_width(label, text::FontRole::plain)));
  const float bottom =
      std::ceil(((rect.y0 + rect.y1) + font.ascent + font.descent) / 2);
  const float y = std::min(bottom + gap, rect.y1 - line_width);
  const gfx::Rect line{rect.x0, y, rect.x0 + width, y + line_width};
  if (has_area(rect) && has_area(line)) {
    context.canvas.fill_rect(line, {.color = accent_of(context.palette)});
  }
}

}  // namespace

void BreezeControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::Rect rect, const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void BreezeControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::Rect rect, const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const layout::Alignment& alignment,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void BreezeControlLook::draw_label(DrawContext& context, std::string_view label,
                                   const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const gfx::Point& where,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void BreezeControlLook::draw_label(DrawContext& context, std::string_view label,
                                   gfx::ImageHandle icon, gfx::Rect rect,
                                   const gfx::Color& base,
                                   ControlStateFlags flags,
                                   const layout::Alignment& alignment,
                                   const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.text_color());
  // Of the controls that draw their label this way only check boxes and radio
  // buttons have it at the left; buttons show the focus by their border.
  if (shows_focus(flags) &&
      alignment.horizontal == layout::HorizontalAlignment::left) {
    draw_label_focus(context, label, rect);
  }
}

// --- Sizes ---

Insets BreezeControlLook::frame_insets(const text::TextSystem& text,
                                       FrameType frame_type,
                                       ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
    case FrameType::menu_field:
      return {.left = line_width,
              .top = button_margin + line_width,
              .right = line_width,
              .bottom = button_margin + line_width};
    case FrameType::text_control:
    case FrameType::scroll_view:
      return even(line_width);
    case FrameType::group:
      // the theme's margin inside a group
      return even(6);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets BreezeControlLook::background_insets(const text::TextSystem& text,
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

std::optional<float> BreezeControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  // the tabs, and the border of their page
  constexpr float tab_bar_height = 31;
  switch (kind) {
    case ControlKind::button:
      return scaled(button_size, text);
    case ControlKind::menu_field:
      return scaled(field_size, text);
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

Insets BreezeControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room =
      std::max(line_width, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets BreezeControlLook::mark_focus_insets(
    const text::TextSystem& text) const {
  // widgets::CheckBox puts its box this far from its top but its label in the
  // middle of its height, which is the font's and 7 pixels: the room centers
  // the box beside the label
  constexpr float label_room = 7;
  const text::FontHeight font = text.height(text::FontRole::plain);
  const float height = std::ceil(font.ascent + font.descent) + label_room;
  const float room =
      std::max(0.0F, std::floor((height - scaled(mark_size, text)) / 2));
  return {.left = mark_side_room,
          .top = room,
          .right = mark_side_room,
          .bottom = room};
}

text::FontRole BreezeControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<gfx::Color> BreezeControlLook::group_background(
    const Palette& palette) const {
  return page_fill.for_palette(palette);
}

std::optional<Insets> BreezeControlLook::group_label_insets(
    const text::TextSystem& /*text*/) const {
  // inside the border, as far from it as the content
  constexpr float margin = 6;
  return Insets{.left = margin, .top = margin, .right = margin, .bottom = 4};
}

std::optional<Insets> BreezeControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{
      .left = 0, .top = line_width, .right = line_width, .bottom = line_width};
}

std::optional<gfx::Size> BreezeControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation /*orientation*/) const {
  const float side = scaled(slider_thumb, text);
  return gfx::Size{side, side};
}

gfx::Size BreezeControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_track.w, text), scaled(switch_track.h, text)};
}

// --- Buttons and drop-downs ---

void BreezeControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void BreezeControlLook::do_draw_button_background(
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

void BreezeControlLook::do_draw_button_with_pop_up_background(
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

void BreezeControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  // widgets::MenuField leaves a pixel between the frame and its bar, which
  // draws the background: the frame's surface lies below both
  draw_frame(context, rect, button_radii(radii, borders), flags, borders);
}

void BreezeControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& radii, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  draw_surface(context, rect, button_radii(radii, ngui::look::all_borders),
               flags);
  if (popup_indicator && has_area(rect)) {
    draw_drop_down(context, rect, flags);
  }
}

void BreezeControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders) const {
  draw_surface(context, rect, button_radii(std::nullopt, borders), flags);
}

// --- Check boxes and radio buttons ---

void BreezeControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags flags) const {
  const gfx::Rect box = draw_mark_box(context, rect, check_radius, flags);
  rect = box;
  if (!has_area(box)) {
    return;
  }
  const gfx::Color mark = mark_color(context.palette, flags);
  if (flags.has(ControlState::partially_activated)) {
    const float unit = box.width() / mark_size;
    for (const float left : mixed_dots) {
      context.canvas.fill_rect(
          {box.x0 + (left * unit), box.y0 + (mixed_top * unit),
           box.x0 + ((left + mixed_side) * unit),
           box.y0 + ((mixed_top + mixed_side) * unit)},
          {.color = mark});
    }
  } else if (flags.has(ControlState::activated)) {
    draw_check_mark(context.canvas, box, mark);
  }
}

void BreezeControlLook::draw_radio_button(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags) const {
  const gfx::Rect box = draw_mark_box(context, rect, mark_size / 2, flags);
  rect = box;
  if (is_on(flags) && has_area(box)) {
    context.canvas.fill_ellipse(
        square_in(box, radio_dot * box.width() / mark_size),
        {.color = mark_color(context.palette, flags)});
  }
}

// --- Text fields ---

std::optional<gfx::Color> BreezeControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  return field_color(palette, flags);
}

void BreezeControlLook::draw_text_control_border(DrawContext& context,
                                                 gfx::Rect& rect,
                                                 const gfx::Color& base,
                                                 ControlStateFlags flags,
                                                 BorderFlags borders) const {
  const Palette& palette = context.palette;
  gfx::Color line = over(border_shade.translucent(palette), base);
  if (flags.has(ControlState::disabled)) {
    line = mark_disabled_line.for_palette(palette);
  } else if (flags.has(ControlState::invalid)) {
    line = palette.get(ColorRole::failure);
  } else if (is_marked(flags)) {
    line = accent_of(palette);
  }
  draw_box(context.canvas,
           {.rect = rect, .radii = radii_of(corner_radius, borders)},
           field_color(palette, flags), line, borders);
  rect = inset_sides(rect, line_width, borders);
}

void BreezeControlLook::draw_spinner_button(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags,
                                            BorderFlags borders) const {
  if (!has_area(rect)) {
    return;
  }
  // The field shows through; the button lies in the round of its corners, one
  // pixel inside them.
  // NewGUI's spinner says activated for a button the mouse holds.
  const bool pressed = flags.has(ControlState::clicked) || is_on(flags);
  if (!flags.has(ControlState::disabled) &&
      (pressed || flags.has(ControlState::hover))) {
    context.canvas.fill_rrect(
        {.rect = rect,
         .radii = inner_radii(radii_of(corner_radius, borders), line_width)},
        {.color = (pressed ? pressed_tint : hover_tint)
                      .translucent(context.palette)});
  }
  rect = square_in(rect, std::min({scaled(spinner_sign, context.text),
                                   rect.width(), rect.height()}));
}

std::optional<gfx::Color> BreezeControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  // the theme keeps the selection's color without the focus
  return accent_of(palette);
}

// --- Sliders ---

gfx::Color BreezeControlLook::slider_bar_color(
    const Palette& palette, const gfx::Color& /*base*/) const {
  return groove.for_palette(palette);
}

void BreezeControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags flags, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, groove_thickness, orientation);
  if (!has_area(bar)) {
    return;
  }
  draw_empty_groove(context, bar, right_fill_color, flags);
  if (flags.has(ControlState::disabled)) {
    return;
  }
  // widgets::Slider gives another color for the part before the thumb only
  // when the application asked for one; the theme always fills it
  const gfx::Color done = left_fill_color == right_fill_color
                              ? accent_of(context.palette)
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
  draw_filled_groove(context, bar, done);
  canvas.restore();
}

void BreezeControlLook::draw_slider_bar(DrawContext& context, gfx::Rect rect,
                                        const gfx::Color& /*base*/,
                                        gfx::Color fill_color,
                                        ControlStateFlags flags,
                                        layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, groove_thickness, orientation);
  if (has_area(bar)) {
    draw_empty_groove(context, bar, fill_color, flags);
  }
}

void BreezeControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/) const {
  draw_thumb(context, square_in(rect, std::max(rect.width(), rect.height())),
             flags);
}

void BreezeControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the theme has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void BreezeControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void BreezeControlLook::draw_slider_hash_marks(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    std::int32_t count, HashMarkLocation location, ControlStateFlags flags,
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
  const gfx::Color color =
      (flags.has(ControlState::disabled) ? disabled_groove_line : border_shade)
          .translucent(context.palette);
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

void BreezeControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    ControlStateFlags flags) const {
  // The theme's widgets have no switch: this one is made of the parts of its
  // slider.
  if (!has_area(rect)) {
    return;
  }
  const bool on = flags.has(ControlState::activated);
  const float thumb = std::min(rect.width(), rect.height());
  const float inset = thumb * (1 - (switch_groove / switch_track.h)) / 2;
  const gfx::Rect bar = rect.inset_by_copy(inset, inset);
  if (has_area(bar)) {
    draw_empty_groove(context, bar, groove.for_palette(context.palette), flags);
    if (on && !flags.has(ControlState::disabled)) {
      draw_filled_groove(context, bar, accent_of(context.palette));
    }
  }
  const float x = on ? rect.x1 - thumb : rect.x0;
  draw_thumb(context, {x, rect.y0, x + thumb, rect.y0 + thumb}, flags);
}

// --- Arrows ---

void BreezeControlLook::draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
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

}  // namespace breezelook::details

namespace breezelook {

std::shared_ptr<const ngui::look::ControlLook> create_breeze_look() {
  return std::make_shared<const details::BreezeControlLook>();
}

std::expected<void, ngui::Error> register_breeze_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(breeze_look_id), create_breeze_look);
}

}  // namespace breezelook
