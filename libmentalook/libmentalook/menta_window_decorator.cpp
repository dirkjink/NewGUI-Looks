// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmentalook/private/menta_window_decorator.hpp>

#include <libmentalook/private/menta_colors.hpp>
#include <libmentalook/private/menta_control_look.hpp>
#include <libmentalook/private/menta_drawing.hpp>

#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/insets.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/window.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace mentalook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/looks/menta-look.md, "Window frame".
// Without the line around the window, which lies outside the frame's rectangle
constexpr float title_bar_height = 30;
constexpr float window_radius = 4;
// the title bar, which looks the same without the focus: its first row and the
// gradient below it, which ends in the window's color
constexpr Face bar_face{
    .first = hex(0xFFFFFF), .from = hex(0xE7E7E7), .to = hex(0xD4D4D4)};
constexpr Shadow active_shadow{
    .drop = 0, .blur = 15, .spread = 6, .opacity = 0.192F};
constexpr Shadow inactive_shadow{
    .drop = 0, .blur = 13, .spread = 5, .opacity = 0.194F};

// The buttons: disks with a line around them
constexpr float button_size = 17;
constexpr float button_center = 18.5F;
constexpr float button_middle = 13.5F;
constexpr float button_distance = 28;
constexpr gfx::Color button_line = hex(0xBABABA);
constexpr gfx::Color button_line_inactive = hex(0xB7B7B7);
constexpr Face button_rest = falling_face(hex(0xF8F8F8), hex(0xD5D5D5));
constexpr Face button_hover = falling_face(hex(0xFFFFFF), hex(0xE8E8E8));
constexpr Face button_pressed{
    .first = hex(0x979797), .from = hex(0xC8C8C8), .to = hex(0xE7E7E7)};
constexpr gfx::Color symbol_color = hex(0x4C4C4C);
constexpr gfx::Color symbol_inactive = hex(0x666666);
constexpr float cross_half = 3;
constexpr float arrow_wide = 3.5F;
constexpr float arrow_high = 1.75F;
constexpr float symbol_line = 1.6F;

constexpr float title_margin = 6;

// Where one takes the window to resize it: outside its edges, at its corners
// along both of them
constexpr float resize_outside = 5;
constexpr float resize_corner = 10;

constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// The symbol of \a button in the middle of \a area.
void draw_symbol(gfx::Canvas& canvas, Region button, const gfx::Rect& area,
                 const gfx::Color& color) {
  const float x = (area.x0 + area.x1) / 2;
  const float y = (area.y0 + area.y1) / 2;
  const gfx::Paint paint{.color = color, .stroke_width = symbol_line};
  if (button == Region::close_button) {
    const auto stroke = [&](float slope) {
      const auto line = std::to_array<gfx::Point>(
          {{x - cross_half, y - (slope * cross_half)},
           {x + cross_half, y + (slope * cross_half)}});
      canvas.stroke_polyline(line, false, paint);
    };
    stroke(1);
    stroke(-1);
    return;
  }
  // an arrow down to minimize, one up to maximize
  const float tip =
      button == Region::minimize_button ? arrow_high : -arrow_high;
  const auto arrow = std::to_array<gfx::Point>(
      {{x - arrow_wide, y - tip}, {x, y + tip}, {x + arrow_wide, y - tip}});
  canvas.stroke_polyline(arrow, false, paint);
}

}  // namespace

MentaWindowDecorator::MentaWindowDecorator(const text::TextSystem& text)
    : lookcommon::ShadowFrame(
          text, {.order = buttons},
          {.corner = resize_corner, .outside = resize_outside}) {}

float MentaWindowDecorator::bar_width() const {
  const int count = button_count();
  const float needed =
      count == 0 ? 0
                 : (2 * button_center) +
                       (static_cast<float>(count - 1) * button_distance);
  return std::max(content_size().w, needed);
}

gfx::Insets MentaWindowDecorator::edges() const {
  const float top = has_title_bar() ? title_bar_height : 0;
  return {.left = 0, .top = top, .right = 0, .bottom = 0};
}

gfx::Rect MentaWindowDecorator::bounds() const {
  const gfx::Rect frame = frame_rect();
  if (!has_border()) {
    return frame;
  }
  // the same with and without the focus, whose shadow is the larger one
  const float reach = std::ceil(active_shadow.reach()) + line_width;
  return frame.inset_by_copy(-reach, -reach);
}

gfx::Rect MentaWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right, without gaps for the buttons the window does without
  const float x = bar_width() - button_center -
                  (static_cast<float>(place_of(button)) * button_distance);
  const float y = button_middle - title_bar_height;
  const float half = button_size / 2;
  return {x - half, y - half, x + half, y + half};
}

void MentaWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !frame.is_finite() || frame.is_empty()) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  // the window's shape: round above, square below
  const float radius = has_title_bar() ? window_radius : 0;
  const gfx::Radii radii{.tl = radius, .tr = radius, .br = 0, .bl = 0};

  // the shadow of the window, not under its content
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  const float outer = radius > 0 ? radius + line_width : 0;
  const gfx::RRect border{
      .rect = frame.inset_by_copy(-line_width, -line_width),
      .radii = {.tl = outer, .tr = outer, .br = 0, .bl = 0}};
  draw_shadow(canvas, border, is_focus() ? active_shadow : inactive_shadow);
  canvas.restore();
  canvas.fill_ring(
      border, {.rect = frame, .radii = radii},
      {.color = palette.get(is_focus() ? ColorRole::window_border
                                       : ColorRole::window_inactive_border)});
  if (!has_title_bar()) {
    return;
  }

  const gfx::Rect bar = title_bar_rect();
  draw_face(canvas, {.rect = bar, .radii = radii}, bar_face);
  // a title bar wider than its content: the window goes on below it
  if (bar.x1 > size.w && size.h > 0) {
    canvas.fill_rect({std::max(0.0F, size.w), 0, bar.x1, size.h},
                     {.color = palette.get(ColorRole::panel_background)});
  }
  for (const Region button : buttons) {
    draw_button(context, button);
  }
  draw_title(context);
}

void MentaWindowDecorator::draw_button(DrawContext& context,
                                       Region button) const {
  const gfx::Rect area = button_rect(button);
  if (area.is_empty()) {
    return;
  }
  Face face = button_rest;
  if (is_pressed(button)) {
    face = button_pressed;
  } else if (hover() == button) {
    face = button_hover;
  }
  draw_box(context.canvas, capsule_of(area), face,
           plain_line(is_focus() ? button_line : button_line_inactive));
  draw_symbol(context.canvas, button, area,
              is_focus() ? symbol_color : symbol_inactive);
}

void MentaWindowDecorator::draw_title(DrawContext& context) const {
  if (title().empty()) {
    return;
  }
  // in the middle of the window, but clear of the buttons
  const float left = title_margin;
  const int count = button_count();
  const float used =
      count == 0 ? 0
                 : button_center + (button_size / 2) +
                       (static_cast<float>(count - 1) * button_distance);
  const float right = bar_width() - used - title_margin;
  if (!(right > left)) {
    return;
  }
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::bold;
  const std::string shown = fitted_title(system, role, right - left);
  const float width = system.string_width(shown, role);
  const float centered = (bar_width() - width) / 2;
  const float x = std::max(left, std::min(centered, right - width));
  const text::FontHeight height = system.height(role);
  const float baseline =
      button_middle - title_bar_height + ((height.ascent - height.descent) / 2);
  system.shape(shown, role)
      .draw(context.canvas, {x, baseline},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
}

}  // namespace mentalook::details
