// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnextsteplook/private/nextstep_control_look.hpp>

#include <libnextsteplook/nextstep_look.hpp>
#include <libnextsteplook/private/nextstep_colors.hpp>
#include <libnextsteplook/private/nextstep_drawing.hpp>
#include <libnextsteplook/private/nextstep_window_decorator.hpp>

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
#include <array>
#include <cmath>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

// The controls of the look NeXTSTEP: labels, buttons, check boxes, text
// fields, sliders and switches. All sizes and colors: docs/nextstep-look.md.

namespace nextsteplook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Buttons ---
constexpr float button_size = 23;
constexpr float field_size = 24;
// NewGUI sets the text of a drop-down lower than that of a field
constexpr float menu_field_size = 28;
constexpr float button_side_inset = 6;
// The sign of the return key at the right of a default button, and the room
// it takes from the label
constexpr gfx::Size return_sign{15, 9};
constexpr float return_inset = 5;
constexpr float return_room = 24;

// The sign of a drop-down: a raised bar with a shadow, this far from the
// button's edge
constexpr gfx::Size drop_down_bar{9, 6};
constexpr float drop_down_shadow = 2;
constexpr float drop_down_inset = 4;
constexpr float drop_down_room = 22;

// --- Check boxes and radio buttons, in a square with the focus' dots ---
constexpr float mark_size = 19;
constexpr float check_size = 15;
constexpr float radio_size = 16;

// --- Sliders ---
constexpr gfx::Size slider_thumb{19, 14};
constexpr float slider_groove = 18;
constexpr float tick_length = 4;

// --- Switches: a slider's groove and thumb, since NeXTSTEP has none ---
constexpr gfx::Size switch_area{38, 18};

// --- Text fields ---
constexpr float text_side_inset = 5;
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

// Whether the mouse holds a control down.
bool is_pressed(ControlStateFlags flags) {
  return flags.has(ControlState::clicked) && !flags.has(ControlState::disabled);
}

// Whether a button shows its surface: a flat one only when there is something
// to say.
bool has_surface(ControlStateFlags flags) {
  return !flags.has(ControlState::flat) || is_on(flags) || is_pressed(flags) ||
         (flags.has(ControlState::hover) && !flags.has(ControlState::disabled));
}

// The color of a button's label.
gfx::Color label_color(const Palette& palette, ControlStateFlags flags) {
  return flags.has(ControlState::disabled)
             ? dark_gray
             : palette.get(ColorRole::control_text);
}

// The focus: dots along the inside of \a rect.
void draw_focus(DrawContext& context, const gfx::Rect& rect,
                ControlStateFlags flags) {
  if (shows_focus(flags)) {
    draw_dotted(context.canvas, rect,
                context.palette.get(ColorRole::keyboard_navigation));
  }
}

// What is pressed or on is white; disabled it is neither.
gfx::Color button_fill(const Palette& palette, ControlStateFlags flags) {
  return is_pressed(flags) || is_on(flags)
             ? white
             : palette.get(ColorRole::control_background);
}

// A button in \a rect, which on return is the area inside its edge. Held by the
// mouse it is sunken, on it stays raised.
void draw_button(DrawContext& context, gfx::Rect& rect, ControlStateFlags flags,
                 BorderFlags borders) {
  if (has_area(rect) && has_surface(flags)) {
    draw_control(context.canvas, rect,
                 is_pressed(flags) ? Relief::sunken : Relief::raised,
                 button_fill(context.palette, flags), borders);
    return;
  }
  rect = inset_sides(rect, control_inset, borders);
}

// The surface inside the edge draw_button() drew, with the focus: NewGUI draws
// the two apart.
void draw_button_inside(DrawContext& context, const gfx::Rect& rect,
                        ControlStateFlags flags) {
  if (has_surface(flags)) {
    fill(context.canvas, rect, button_fill(context.palette, flags));
  }
  draw_focus(context, rect, flags);
}

// The sign of the return key at the right of \a rect: an arrow to the left
// whose shaft is bent up, as an edge.
void draw_return(DrawContext& context, const gfx::Rect& rect,
                 ControlStateFlags flags) {
  const float width = scaled(return_sign.w, context.text);
  const float end = rect.x1 - scaled(return_inset, context.text);
  const gfx::Rect box = box_in({end - width, rect.y0, end, rect.y1},
                               {width, scaled(return_sign.h, context.text)});
  if (!has_area(rect) || !has_area(box) || end - width < rect.x0) {
    return;
  }
  // in parts of the sign: its tip at the left, the head, the shaft, the bend
  const auto at = [&box](float x, float y) -> gfx::Point {
    // the lines run through the middle of their pixels
    constexpr float half = line_width / 2;
    return {box.x0 + std::floor(x * (box.width() - line_width)) + half,
            box.y0 + std::floor(y * (box.height() - line_width)) + half};
  };
  const auto upper = std::to_array<gfx::Point>(
      {at(0.33F, 1), at(0, 0.6F), at(0.33F, 0.2F), at(0.33F, 0.4F),
       at(0.7F, 0.4F), at(0.7F, 0), at(1, 0)});
  const auto lower = std::to_array<gfx::Point>(
      {at(1, 0), at(1, 0.8F), at(0.33F, 0.8F), at(0.33F, 1)});
  const bool off = flags.has(ControlState::disabled);
  gfx::Canvas& canvas = context.canvas;
  canvas.stroke_polyline(lower, false,
                         {.color = white, .stroke_width = line_width});
  canvas.stroke_polyline(
      upper, false,
      {.color = off ? dark_gray : black, .stroke_width = line_width});
}

// The sign of a drop-down, whose surface inside its edge is \a rect.
void draw_drop_down(DrawContext& context, const gfx::Rect& rect,
                    ControlStateFlags flags) {
  const float shadow = scaled(drop_down_shadow, context.text);
  const float end = rect.x1 - scaled(drop_down_inset, context.text) - shadow;
  const float width = scaled(drop_down_bar.w, context.text);
  if (end - width < rect.x0) {
    return;
  }
  gfx::Rect bar = box_in({end - width, rect.y0, end, rect.y1},
                         {width, scaled(drop_down_bar.h, context.text)});
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const bool off = flags.has(ControlState::disabled);
  fill(canvas, bar.offset_by_copy(shadow, shadow),
       off ? groove_gray : dark_gray);
  draw_surface(
      canvas, bar,
      {.surface = light_gray, .light = white, .dark = off ? dark_gray : black},
      Relief::raised, light_gray);
}

// The square of a check box or radio button in \a rect, with its focus.
gfx::Rect begin_mark(DrawContext& context, const gfx::Rect& rect,
                     ControlStateFlags flags) {
  const float side = std::min(rect.width(), rect.height());
  const gfx::Rect square = box_in(rect, {side, side});
  if (has_area(square)) {
    draw_focus(context, square, flags);
  }
  return square;
}

// The groove of a slider in \a bar: outlined in black.
void draw_slider_groove(DrawContext& context, gfx::Rect bar,
                        const gfx::Color& color) {
  if (has_area(bar)) {
    fill(context.canvas, bar, color);
    draw_lines(context.canvas, bar, black);
  }
}

// The thumb of a slider or switch in \a rect, with the line in its middle.
void draw_thumb(gfx::Canvas& canvas, const gfx::Rect& rect,
                layout::Orientation orientation) {
  gfx::Rect inside = rect;
  draw_control(canvas, inside, Relief::raised, light_gray);
  if (!has_area(inside)) {
    return;
  }
  // the edges of two halves
  if (orientation == layout::Orientation::horizontal) {
    const float x = std::floor((rect.x0 + rect.x1) / 2);
    fill(canvas, {x - line_width, inside.y0, x, inside.y1}, dark_gray);
    fill(canvas, {x, inside.y0, x + line_width, inside.y1}, white);
  } else {
    const float y = std::floor((rect.y0 + rect.y1) / 2);
    fill(canvas, {inside.x0, y - line_width, inside.x1, y}, dark_gray);
    fill(canvas, {inside.x0, y, inside.x1, y + line_width}, white);
  }
}

}  // namespace

NextstepControlLook::NextstepControlLook()
    : base_(ngui::look::create_flat_look()) {}

LookInfo NextstepControlLook::info() const {
  // NeXTSTEP takes the font of the desktop's settings.
  return {.id = nextstep_look_id,
          .display_name = "NeXTSTEP",
          .version = 1,
          .required = ngui::look::ConformanceLevel::c1,
          .extended_caps = {},
          .fonts = {},
          .system_fonts = true};
}

std::unique_ptr<WindowDecorator> NextstepControlLook::create_window_decorator(
    const text::TextSystem& text) const {
  return std::make_unique<NextstepWindowDecorator>(text);
}

std::optional<Palette> NextstepControlLook::colors(
    bool dark, const std::optional<gfx::Color>& accent) const {
  return nextstep_palette(dark, accent);
}

// --- Labels ---

layout::Alignment NextstepControlLook::default_label_alignment() const {
  return base_->default_label_alignment();
}

float NextstepControlLook::default_label_spacing(
    const text::TextSystem& text) const {
  return base_->default_label_spacing(text);
}

float NextstepControlLook::default_item_spacing(
    const text::TextSystem& text) const {
  return base_->default_item_spacing(text);
}

namespace {

// How the base look draws a label: disabled in NeXTSTEP's gray instead of the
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

void NextstepControlLook::draw_label(DrawContext& context,
                                     std::string_view label, gfx::Rect rect,
                                     const gfx::Color& base,
                                     ControlStateFlags flags,
                                     const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags,
                    style.text_color());
}

void NextstepControlLook::draw_label(DrawContext& context,
                                     std::string_view label, gfx::Rect rect,
                                     const gfx::Color& base,
                                     ControlStateFlags flags,
                                     const layout::Alignment& alignment,
                                     const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, rect, base, style.flags, alignment,
                    style.text_color());
}

void NextstepControlLook::draw_label(DrawContext& context,
                                     std::string_view label,
                                     const gfx::Color& base,
                                     ControlStateFlags flags,
                                     const gfx::Point& where,
                                     const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, base, style.flags, where,
                    style.text_color());
}

void NextstepControlLook::draw_label(
    DrawContext& context, std::string_view label, gfx::ImageHandle icon,
    gfx::Rect rect, const gfx::Color& base, ControlStateFlags flags,
    const layout::Alignment& alignment, const gfx::Color* text_color) const {
  const LabelStyle style(context.palette, flags, text_color);
  base_->draw_label(context, label, icon, rect, base, style.flags, alignment,
                    style.text_color());
}

// --- Sizes ---

Insets NextstepControlLook::frame_insets(const text::TextSystem& text,
                                         FrameType frame_type,
                                         ControlStateFlags flags) const {
  const auto even = [](float inset) {
    return Insets{.left = inset, .top = inset, .right = inset, .bottom = inset};
  };
  switch (frame_type) {
    case FrameType::button:
    case FrameType::menu_field:
    case FrameType::group:
    case FrameType::text_control:
    case FrameType::scroll_view:
      return even(control_inset);
  }
  return base_->frame_insets(text, frame_type, flags);
}

Insets NextstepControlLook::background_insets(const text::TextSystem& text,
                                              BackgroundType background_type,
                                              ControlStateFlags flags) const {
  Insets insets = base_->background_insets(text, background_type, flags);
  if (background_type == BackgroundType::button ||
      background_type == BackgroundType::button_with_pop_up) {
    insets.left = insets.right = scaled(button_side_inset, text);
    if (flags.has(ControlState::default_button)) {
      insets.right = scaled(return_room, text);
    }
  }
  if (background_type == BackgroundType::button_with_pop_up) {
    insets.right = scaled(drop_down_room, text);
  }
  return insets;
}

std::optional<float> NextstepControlLook::control_height(
    ControlKind kind, const text::TextSystem& text) const {
  constexpr float tab_bar_height = 24;
  switch (kind) {
    case ControlKind::button:
      return scaled(button_size, text);
    case ControlKind::menu_field:
      return scaled(menu_field_size, text);
    case ControlKind::text_control:
      // the line never lies on the border
      return std::max(scaled(field_size, text),
                      text_view_height(text) + (2 * control_inset));
    case ControlKind::tab_bar:
      return scaled(tab_bar_height, text);
    case ControlKind::check_box:
    case ControlKind::radio_button:
      return scaled(mark_size, text);
  }
  return std::nullopt;
}

Insets NextstepControlLook::text_control_insets(
    const text::TextSystem& text) const {
  const float height =
      control_height(ControlKind::text_control, text).value_or(field_size);
  const float room = std::max(
      control_inset, std::floor((height - text_view_height(text)) / 2));
  const float side = scaled(text_side_inset, text);
  return {.left = side, .top = room, .right = side, .bottom = room};
}

Insets NextstepControlLook::mark_focus_insets(
    const text::TextSystem& text) const {
  // widgets::CheckBox puts its box this far from its top but its label in the
  // middle of its height, which is the font's and 7 pixels: the room centers
  // the box beside the label
  constexpr float label_room = 7;
  const text::FontHeight font = text.height(text::FontRole::plain);
  const float height = std::ceil(font.ascent + font.descent) + label_room;
  const float room =
      std::max(0.0F, std::floor((height - scaled(mark_size, text)) / 2));
  return {.left = 0, .top = room, .right = 0, .bottom = room};
}

text::FontRole NextstepControlLook::group_label_font_role() const {
  return text::FontRole::plain;
}

std::optional<Insets> NextstepControlLook::spinner_button_insets(
    const text::TextSystem& /*text*/) const {
  return Insets{.left = 0,
                .top = control_inset,
                .right = control_inset,
                .bottom = control_inset};
}

std::optional<gfx::Size> NextstepControlLook::slider_thumb_size(
    const text::TextSystem& text, layout::Orientation orientation) const {
  const float along = scaled(slider_thumb.w, text);
  const float across = scaled(slider_thumb.h, text);
  return orientation == layout::Orientation::horizontal
             ? gfx::Size{along, across}
             : gfx::Size{across, along};
}

gfx::Size NextstepControlLook::switch_size(const text::TextSystem& text) const {
  return {scaled(switch_area.w, text), scaled(switch_area.h, text)};
}

// --- Buttons and drop-downs ---

void NextstepControlLook::do_draw_button_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void NextstepControlLook::do_draw_button_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags borders,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags);
  if (flags.has(ControlState::default_button)) {
    draw_return(context, rect, flags);
  }
  // the label's room
  const Insets insets =
      background_insets(context.text, BackgroundType::button, flags);
  rect.x0 += borders.has(Border::left) ? insets.left : 0;
  rect.y0 += borders.has(Border::top) ? insets.top : 0;
  rect.x1 -= borders.has(Border::right) ? insets.right : 0;
  rect.y1 -= borders.has(Border::bottom) ? insets.bottom : 0;
}

void NextstepControlLook::do_draw_button_with_pop_up_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/,
    layout::Orientation /*orientation*/) const {
  draw_button_inside(context, rect, flags);
  if (has_area(rect)) {
    draw_drop_down(context, rect, flags);
  }
  const Insets insets = background_insets(
      context.text, BackgroundType::button_with_pop_up, flags);
  rect = {rect.x0 + insets.left, rect.y0 + insets.top, rect.x1 - insets.right,
          rect.y1 - insets.bottom};
}

void NextstepControlLook::do_draw_menu_field_frame(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    const gfx::Color& /*background*/, ControlStateFlags flags,
    BorderFlags borders) const {
  draw_button(context, rect, flags, borders);
}

void NextstepControlLook::do_draw_menu_field_background(
    DrawContext& context, gfx::Rect& rect,
    const std::optional<gfx::Radii>& /*radii*/, const gfx::Color& /*base*/,
    bool popup_indicator, ControlStateFlags flags) const {
  // widgets::MenuField's bar, which draws this, lies just inside the edge
  draw_button_inside(context, rect, flags);
  if (popup_indicator && has_area(rect)) {
    draw_drop_down(context, rect, flags);
  }
}

void NextstepControlLook::do_draw_plain_menu_field_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  draw_button_inside(context, rect, flags);
}

// --- Check boxes and radio buttons ---

void NextstepControlLook::draw_check_box(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags flags) const {
  rect = begin_mark(context, rect, flags);
  const float side = std::round(rect.width() * check_size / mark_size);
  const gfx::Rect box = box_in(rect, {side, side});
  if (!has_area(rect) || !has_area(box)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color sign = context.palette.get(ColorRole::control_mark);
  gfx::Rect inside = box;
  draw_control(canvas, inside, Relief::raised,
               is_pressed(flags) ? white : light_gray);
  if (flags.has(ControlState::partially_activated)) {
    // a bar, for which NeXTSTEP has the same sign as for on
    constexpr float bar_width = 7;
    fill(canvas,
         box_in(inside,
                {std::round(side * bar_width / check_size), 2 * line_width}),
         sign);
  } else if (flags.has(ControlState::activated)) {
    draw_check(canvas, box, sign, &white);
  }
}

void NextstepControlLook::draw_radio_button(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags) const {
  rect = begin_mark(context, rect, flags);
  const float side = std::round(rect.width() * radio_size / mark_size);
  const gfx::Rect disk = box_in(rect, {side, side});
  if (!has_area(rect) || !has_area(disk)) {
    return;
  }
  // a hollow: black at the upper left, white at the lower right
  constexpr float black_until = 0.4F;
  constexpr float white_from = 0.6F;
  constexpr float edge = 2;
  constexpr float sign_inset = 3;
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_ellipse(disk,
                      {.gradient = gfx::LinearGradient{
                           .p0 = {disk.x0, disk.y0},
                           .p1 = {disk.x1, disk.y1},
                           .stops = {{{.offset = 0, .color = black},
                                      {.offset = black_until, .color = black},
                                      {.offset = white_from, .color = white},
                                      {.offset = 1, .color = white}}},
                           .count = 4}});
  if (const gfx::Rect inside = disk.inset_by_copy(edge, edge);
      has_area(inside)) {
    canvas.fill_ellipse(inside, {.color = light_gray});
  }
  if (const gfx::Rect sign = disk.inset_by_copy(sign_inset, sign_inset);
      has_area(sign) && (is_on(flags) || is_pressed(flags))) {
    canvas.fill_ellipse(sign, {.color = white});
  }
}

// --- Text fields ---

std::optional<gfx::Color> NextstepControlLook::text_control_background(
    const Palette& palette, const gfx::Color& /*panel*/,
    ControlStateFlags flags) const {
  return palette.get(flags.has(ControlState::disabled)
                         ? ColorRole::panel_background
                         : ColorRole::document_background);
}

void NextstepControlLook::draw_text_control_border(DrawContext& context,
                                                   gfx::Rect& rect,
                                                   const gfx::Color& base,
                                                   ControlStateFlags flags,
                                                   BorderFlags borders) const {
  if (!has_area(rect)) {
    rect = inset_sides(rect, control_inset, borders);
    return;
  }
  const Palette& palette = context.palette;
  fill(context.canvas, rect,
       text_control_background(palette, base, flags).value_or(white));
  if (flags.has(ControlState::invalid) && !flags.has(ControlState::disabled)) {
    draw_lines(context.canvas, rect, palette.get(ColorRole::failure), borders);
    draw_edge(context.canvas, rect, panel_shades(palette), Relief::sunken,
              borders);
    return;
  }
  draw_control_edge(context.canvas, rect, Relief::sunken, dark_gray,
                    shows_focus(flags) ? black : dark_gray, borders);
}

void NextstepControlLook::draw_spinner_button(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags,
                                              BorderFlags /*borders*/) const {
  // NewGUI's spinner says "activated" for the button the mouse holds
  if (has_area(rect)) {
    const bool held = is_pressed(flags) ||
                      (is_on(flags) && !flags.has(ControlState::disabled));
    draw_control(context.canvas, rect, held ? Relief::sunken : Relief::raised,
                 held ? white : light_gray);
  }
}

std::optional<gfx::Color> NextstepControlLook::text_selection_background(
    const Palette& palette, ControlStateFlags /*flags*/) const {
  return palette.get(ColorRole::panel_background);
}

// --- Sliders ---

gfx::Color NextstepControlLook::slider_bar_color(
    const Palette& /*palette*/, const gfx::Color& /*base*/) const {
  return groove_gray;
}

void NextstepControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color left_fill_color, gfx::Color right_fill_color, float slider_scale,
    ControlStateFlags /*flags*/, layout::Orientation orientation) const {
  const gfx::Rect bar = band_of(rect, slider_groove, orientation);
  if (!has_area(bar)) {
    return;
  }
  draw_slider_groove(context, bar, right_fill_color);
  // NeXTSTEP fills no part of it: only when the application asked for a color
  if (left_fill_color == right_fill_color) {
    return;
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
  draw_slider_groove(context, bar, left_fill_color);
  canvas.restore();
}

void NextstepControlLook::draw_slider_bar(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    gfx::Color fill_color, ControlStateFlags /*flags*/,
    layout::Orientation orientation) const {
  draw_slider_groove(context, band_of(rect, slider_groove, orientation),
                     fill_color);
}

void NextstepControlLook::draw_slider_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  draw_thumb(context.canvas, rect, orientation);
  draw_focus(context, rect.inset_by_copy(control_inset, control_inset), flags);
}

void NextstepControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // NeXTSTEP has one kind of thumb
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void NextstepControlLook::draw_slider_triangle(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
    const gfx::Color& /*fill*/, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_slider_thumb(context, rect, base, flags, orientation);
}

void NextstepControlLook::draw_slider_hash_marks(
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
  const gfx::Color color = context.palette.get(ColorRole::control_border);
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

void NextstepControlLook::draw_switch(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // on, the groove has the color of a progress bar
  const bool on = flags.has(ControlState::activated);
  draw_slider_groove(
      context, rect,
      on ? context.palette.get(ColorRole::status_bar) : groove_gray);
  constexpr float gap = 2 * line_width;
  gfx::Rect thumb = rect.inset_by_copy(gap, gap);
  if (!has_area(thumb)) {
    return;
  }
  const float middle = std::floor((thumb.x0 + thumb.x1) / 2);
  (on ? thumb.x0 : thumb.x1) = middle;
  if (has_area(thumb)) {
    draw_thumb(context.canvas, thumb, layout::Orientation::horizontal);
    draw_focus(context, thumb.inset_by_copy(control_inset, control_inset),
               flags);
  }
}

// --- Arrows ---

void NextstepControlLook::draw_arrow_shape(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ArrowDirection direction, ControlStateFlags flags, float /*tint*/) const {
  if (!has_area(rect)) {
    return;
  }
  constexpr float arrow_size = 9;
  const float side = scaled(arrow_size, context.text);
  // an edge alone on the items of submenus, full on spinners
  if (direction == ArrowDirection::right) {
    draw_edged_arrow(context.canvas, rect, direction,
                     panel_shades(context.palette), side);
    return;
  }
  draw_arrow(context.canvas, rect, direction,
             flags.has(ControlState::disabled) ? dark_gray : black, side);
}

}  // namespace nextsteplook::details

namespace nextsteplook {

std::shared_ptr<const ngui::look::ControlLook> create_nextstep_look() {
  return std::make_shared<const details::NextstepControlLook>();
}

std::expected<void, ngui::Error> register_nextstep_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(nextstep_look_id), create_nextstep_look);
}

}  // namespace nextsteplook
