// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgreybirdlook/private/greybird_window_decorator.hpp>

#include <libgreybirdlook/private/greybird_colors.hpp>
#include <libgreybirdlook/private/greybird_control_look.hpp>
#include <libgreybirdlook/private/greybird_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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
#include <vector>

namespace greybirdlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/greybird-look.md, "Window frame".
// Without the line around the window, which lies outside the frame's rectangle
constexpr float title_bar_height = 23;
constexpr float window_radius = 5;
// the title bar, which looks the same without the focus: its first row and the
// gradient below it, which ends in the window's color
constexpr FaceShade bar_face{
    .first = {.light = hex(0xFFFFFF), .dark = hex(0x414343)},
    .from = {.light = hex(0xE3E3E3), .dark = hex(0x3B3E3F)},
    .to = {.light = hex(0xCECECE), .dark = hex(0x3B3E3F)}};
// The shadow, the same with and without the focus. Xfwm makes it lower than the
// window: its shape begins and ends this far inside the frame's rectangle, and
// at the sides at the line around the window.
constexpr Shadow window_shadow{
    .drop = 6, .blur = 13, .spread = 4.5F, .opacity = 0.313F};
constexpr float shadow_inset = 3;

// The buttons: symbols alone, 8 wide, in lines of 2; the title and they have a
// row of light below them in the light variant
constexpr float button_size = 22;
constexpr float button_center = 14;
constexpr float button_middle = 12;
constexpr float button_distance = 22;
constexpr Shade symbol_color{.light = hex(0x7F7F7F), .dark = hex(0xFFFFFF)};
constexpr Shade symbol_hover{.light = hex(0x525252), .dark = hex(0xB1B1B1)};
constexpr Shade symbol_inactive{.light = hex(0xC4C4C4), .dark = hex(0xBBBBBB)};
constexpr Shade light_below{.light = hex(0xECECEC), .dark = hex(0xECECEC, 0)};
constexpr float symbol_half = 4;
constexpr float symbol_line = 2;
constexpr float cross_half = 2.8F;
constexpr float cross_line = 2.6F;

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
  const gfx::Paint paint{.color = color};
  if (button == Region::close_button) {
    const auto stroke = [&](float slope) {
      const auto line = std::to_array<gfx::Point>(
          {{x - cross_half, y - (slope * cross_half)},
           {x + cross_half, y + (slope * cross_half)}});
      canvas.stroke_polyline(line, false,
                             {.color = color, .stroke_width = cross_line});
    };
    stroke(1);
    stroke(-1);
    return;
  }
  constexpr float half_line = symbol_line / 2;
  canvas.fill_rect(
      {x - symbol_half, y - half_line, x + symbol_half, y + half_line}, paint);
  if (button == Region::zoom_button) {
    // a plus: the line across it, in two parts beside the other one
    canvas.fill_rect(
        {x - half_line, y - symbol_half, x + half_line, y - half_line}, paint);
    canvas.fill_rect(
        {x - half_line, y + half_line, x + half_line, y + symbol_half}, paint);
  }
}

}  // namespace

GreybirdWindowDecorator::GreybirdWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool GreybirdWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool GreybirdWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool GreybirdWindowDecorator::is_enabled(Region button) const {
  if (!has_title_bar()) {
    return false;
  }
  switch (button) {
    case Region::close_button:
      return is_closable();
    case Region::minimize_button:
      return is_minimizable();
    case Region::zoom_button:
      return is_zoomable();
    default:
      return false;
  }
}

int GreybirdWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float GreybirdWindowDecorator::bar_width() const {
  const int count = button_count();
  const float needed =
      count == 0 ? 0
                 : (2 * button_center) +
                       (static_cast<float>(count - 1) * button_distance);
  return std::max(content_size().w, needed);
}

gfx::Rect GreybirdWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : 0;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {0, -top, width, size.h};
}

gfx::Rect GreybirdWindowDecorator::bounds() const {
  const gfx::Rect frame = frame_rect();
  if (!has_border()) {
    return frame;
  }
  const float reach = std::ceil(window_shadow.reach()) + line_width;
  return {
      frame.x0 - reach, frame.y0 - reach + window_shadow.drop + shadow_inset,
      frame.x1 + reach, frame.y1 + reach + window_shadow.drop - shadow_inset};
}

std::vector<gfx::Rect> GreybirdWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  std::vector<gfx::Rect> footprint;
  if (const gfx::Rect bar = title_bar_rect(); !bar.is_empty()) {
    footprint.push_back(bar);
  }
  if (const gfx::Rect corner = resize_rect(); !corner.is_empty()) {
    footprint.push_back(corner);
  }
  for (const ResizeArea& area : resize_areas()) {
    footprint.push_back(area.rect);
  }
  return footprint;
}

gfx::Rect GreybirdWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect frame = frame_rect();
  return {frame.x0, frame.y0, frame.x1, 0};
}

gfx::Rect GreybirdWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right, without gaps for the buttons the window does without
  float x = bar_width() - button_center;
  for (const Region other : buttons) {
    if (other == button) {
      break;
    }
    if (is_enabled(other)) {
      x -= button_distance;
    }
  }
  const float y = button_middle - title_bar_height;
  const float half = button_size / 2;
  return {x - half, y - half, x + half, y + half};
}

gfx::Rect GreybirdWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  const gfx::Size size = content_size();
  const gfx::Rect frame = frame_rect();
  // at most a third of a small content, which keeps its middle
  return {size.w - std::max(0.0F, std::min(resize_corner, size.w / 3)),
          size.h - std::max(0.0F, std::min(resize_corner, size.h / 3)),
          frame.x1 + resize_outside, frame.y1 + resize_outside};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
GreybirdWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // strips along the edges, out in the shadow, squares at the corners; the
  // right bottom corner is resize_rect()
  const gfx::Rect frame = frame_rect();
  const float width = std::max(0.0F, frame.width());
  const float height = std::max(0.0F, frame.height());
  const float corner = std::min({resize_corner, width / 3, height / 3});
  const float out = resize_outside;
  return {
      {.rect = {frame.x0 - out, frame.y0 + corner, frame.x0, frame.y1 - corner},
       .region = Region::left_border},
      {.rect = {frame.x1, frame.y0 + corner, frame.x1 + out, frame.y1 - corner},
       .region = Region::right_border},
      {.rect = {frame.x0 + corner, frame.y0 - out, frame.x1 - corner, frame.y0},
       .region = Region::top_border},
      {.rect = {frame.x0 + corner, frame.y1, frame.x1 - corner, frame.y1 + out},
       .region = Region::bottom_border},
      {.rect = {frame.x0 - out, frame.y0 - out, frame.x0 + corner, frame.y0},
       .region = Region::left_top_corner},
      {.rect = {frame.x1 - corner, frame.y0 - out, frame.x1 + out, frame.y0},
       .region = Region::right_top_corner},
      {.rect = {frame.x0 - out, frame.y1 - corner, frame.x0, frame.y1 + out},
       .region = Region::left_bottom_corner}};
}

Region GreybirdWindowDecorator::region_at(gfx::Point where) const {
  if (!has_border()) {
    return Region::none;
  }
  for (const Region button : buttons) {
    if (button_rect(button).contains(where)) {
      return button;
    }
  }
  if (resize_rect().contains(where)) {
    return Region::right_bottom_corner;
  }
  if (title_bar_rect().contains(where)) {
    return Region::title_bar;
  }
  if (!frame_rect().contains(where)) {
    return Region::none;
  }
  // the window's edges are in resize_areas(), outside it
  return Region::none;
}

void GreybirdWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void GreybirdWindowDecorator::draw(DrawContext& context) {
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
  draw_shadow(
      canvas,
      {.rect = frame.inset_by_copy(-line_width, shadow_inset), .radii = radii},
      window_shadow);
  canvas.restore();
  const float outer = radius > 0 ? radius + line_width : 0;
  canvas.fill_ring(
      {.rect = frame.inset_by_copy(-line_width, -line_width),
       .radii = {.tl = outer, .tr = outer, .br = 0, .bl = 0}},
      {.rect = frame, .radii = radii},
      {.color = palette.get(is_focus() ? ColorRole::window_border
                                       : ColorRole::window_inactive_border)});
  if (!has_title_bar()) {
    return;
  }

  const gfx::Rect bar = title_bar_rect();
  draw_face(canvas, {.rect = bar, .radii = radii},
            bar_face.for_palette(palette));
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

void GreybirdWindowDecorator::draw_button(DrawContext& context,
                                          Region button) const {
  const gfx::Rect area = button_rect(button);
  if (area.is_empty()) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Color color =
      (is_focus() ? symbol_color : symbol_inactive).for_palette(palette);
  if (is_pressed(button)) {
    color = accent_of(palette);
  } else if (hover() == button) {
    color = symbol_hover.for_palette(palette);
  }
  const gfx::Rect below = area.offset_by_copy(0, line_width);
  if (const gfx::Color light = light_below.for_palette(palette); light.a > 0) {
    draw_symbol(context.canvas, button, below, light);
  }
  draw_symbol(context.canvas, button, area, color);
}

void GreybirdWindowDecorator::draw_title(DrawContext& context) const {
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
  const std::string shown =
      system.string_width(title(), role) <= right - left
          ? title()
          : system.truncate(title(), right - left, text::TruncationMode::end,
                            role);
  const float width = system.string_width(shown, role);
  const float centered = (bar_width() - width) / 2;
  const float x = std::max(left, std::min(centered, right - width));
  const text::FontHeight height = system.height(role);
  const float baseline =
      button_middle - title_bar_height + ((height.ascent - height.descent) / 2);
  const auto draw = [&](float down, const gfx::Color& color) {
    system.shape(shown, role)
        .draw(context.canvas, {x, baseline + down}, {.color = color});
  };
  if (const gfx::Color light = light_below.for_palette(context.palette);
      light.a > 0) {
    draw(line_width, light);
  }
  draw(0, context.palette.get(is_focus() ? ColorRole::window_text
                                         : ColorRole::window_inactive_text));
}

}  // namespace greybirdlook::details
