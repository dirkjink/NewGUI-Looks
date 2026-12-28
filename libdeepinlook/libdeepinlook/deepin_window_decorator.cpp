// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libdeepinlook/private/deepin_window_decorator.hpp>

#include <libdeepinlook/private/deepin_colors.hpp>
#include <libdeepinlook/private/deepin_control_look.hpp>
#include <libdeepinlook/private/deepin_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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

namespace deepinlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/deepin-look.md, "Window frame".
// Without the line around the window, which lies outside the frame's rectangle
constexpr float title_bar_height = 50;
constexpr float window_radius = 12;
// the title bar's first row; without the focus it is as pale
constexpr Shade bar_first{.light = hex(0xE8E8E8), .dark = hex(0x242424)};

// The buttons: squares side by side, as high as the title bar, with symbols in
// lines of a pixel
constexpr float button_size = 50;
constexpr float button_center = button_size / 2;
constexpr Shade button_hover{.light = hex(0xE6E6E6), .dark = hex(0x3D3D3D)};
constexpr gfx::Size zoom_symbol{12, 9};
constexpr float zoom_radius = 1;
constexpr float minimize_width = 12;
constexpr float cross_half = 5;
constexpr float cross_line = 1.2F;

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
  // both begin on a whole pixel, half a one above the middle
  if (button == Region::minimize_button) {
    canvas.fill_rect(
        {x - (minimize_width / 2), y - line_width, x + (minimize_width / 2), y},
        {.color = color});
    return;
  }
  const float top = y - ((zoom_symbol.h + line_width) / 2);
  const gfx::Rect outer{x - (zoom_symbol.w / 2), top, x + (zoom_symbol.w / 2),
                        top + zoom_symbol.h};
  canvas.fill_ring(
      {.rect = outer, .radii = gfx::Radii::uniform(zoom_radius)},
      {.rect = outer.inset_by_copy(line_width, line_width), .radii = {}},
      {.color = color});
}

}  // namespace

DeepinWindowDecorator::DeepinWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool DeepinWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool DeepinWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool DeepinWindowDecorator::is_enabled(Region button) const {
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

int DeepinWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float DeepinWindowDecorator::bar_width() const {
  const int count = button_count();
  const float needed =
      count == 0
          ? 0
          : (2 * button_center) + (static_cast<float>(count - 1) * button_size);
  return std::max(content_size().w, needed);
}

float DeepinWindowDecorator::bottom_radius() const {
  return has_title_bar()
             ? std::max(0.0F, std::min({window_radius, content_size().h,
                                        bar_width() / 2}))
             : 0;
}

gfx::RRect DeepinWindowDecorator::content_shape() const {
  if (!has_title_bar()) {
    return WindowDecorator::content_shape();
  }
  // as wide as the title bar: the corners are the window's, also where the
  // content is narrower
  const float radius = bottom_radius();
  return {.rect = {0, 0, bar_width(), content_size().h},
          .radii = {.tl = 0, .tr = 0, .br = radius, .bl = radius}};
}

gfx::Rect DeepinWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : 0;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {0, -top, width, size.h};
}

gfx::Rect DeepinWindowDecorator::bounds() const {
  const gfx::Rect frame = frame_rect();
  if (!has_border()) {
    return frame;
  }
  // room for the larger one of the two shadows
  const float reach =
      std::ceil(std::max(active_shadow.reach(), inactive_shadow.reach())) +
      line_width;
  const float drop = active_shadow.drop;
  const float inset = active_shadow.inset;
  return {frame.x0 - reach, frame.y0 - reach + drop + inset, frame.x1 + reach,
          frame.y1 + reach + drop - inset};
}

std::vector<gfx::Rect> DeepinWindowDecorator::footprint() const {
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

gfx::Rect DeepinWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect frame = frame_rect();
  return {frame.x0, frame.y0, frame.x1, 0};
}

gfx::Rect DeepinWindowDecorator::button_rect(Region button) const {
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
      x -= button_size;
    }
  }
  const float y = button_center - title_bar_height;
  const float half = button_size / 2;
  return {x - half, y - half, x + half, y + half};
}

gfx::Rect DeepinWindowDecorator::resize_rect() const {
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
DeepinWindowDecorator::resize_areas() const {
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

Region DeepinWindowDecorator::region_at(gfx::Point where) const {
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

void DeepinWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void DeepinWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !frame.is_finite() || frame.is_empty()) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const float above = has_title_bar() ? window_radius : 0;
  const float below = bottom_radius();
  // the window's shape, grown by the line where that is asked for
  const auto shape = [&](float by) {
    const auto grown = [by](float radius) {
      return radius > 0 ? radius + by : 0;
    };
    return gfx::RRect{.rect = frame.inset_by_copy(-by, -by),
                      .radii = {.tl = grown(above),
                                .tr = grown(above),
                                .br = grown(below),
                                .bl = grown(below)}};
  };

  // the shadow of the window, not under its content
  const gfx::Size size = content_size();
  canvas.save();
  // but in the squares of its round corners, where the shadow shows
  for (const gfx::Rect& content :
       {gfx::Rect{0, 0, size.w, size.h - below},
        gfx::Rect{below, size.h - below, size.w - below, size.h}}) {
    if (!content.is_empty()) {
      canvas.clip_out_rect(content);
    }
  }
  draw_shadow(canvas, shape(0), is_focus() ? active_shadow : inactive_shadow);
  canvas.restore();
  // the line lets the shadow through; the dark variant has none
  if (const gfx::Color line =
          palette.get(is_focus() ? ColorRole::window_border
                                 : ColorRole::window_inactive_border);
      line.a > 0) {
    canvas.fill_ring(shape(line_width), shape(0), {.color = line});
  }
  if (!has_title_bar()) {
    return;
  }

  const gfx::Rect bar = title_bar_rect();
  const gfx::RRect top{.rect = bar,
                       .radii = {.tl = above, .tr = above, .br = 0, .bl = 0}};
  canvas.fill_rrect(top, {.color = bar_first.for_palette(palette)});
  canvas.save();
  canvas.clip_rect({bar.x0, bar.y0 + line_width, bar.x1, bar.y1});
  canvas.fill_rrect(
      top, {.color = palette.get(is_focus() ? ColorRole::window_tab
                                            : ColorRole::window_inactive_tab)});
  canvas.restore();
  // a title bar wider than its content: the window goes on below it
  if (bar.x1 > size.w && size.h > 0) {
    canvas.save();
    canvas.clip_rect({std::max(0.0F, size.w), 0, bar.x1, size.h});
    canvas.fill_rrect(content_shape(),
                      {.color = palette.get(ColorRole::panel_background)});
    canvas.restore();
  }
  for (const Region button : buttons) {
    draw_button(context, button);
  }
  draw_title(context);
}

void DeepinWindowDecorator::draw_button(DrawContext& context,
                                        Region button) const {
  const gfx::Rect area = button_rect(button);
  if (area.is_empty()) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const bool pressed = is_pressed(button);
  if (pressed || hover() == button) {
    // the button at the end shares the window's corner
    const float corner = area.x1 >= bar_width() ? window_radius : 0;
    canvas.fill_rrect(
        {.rect = area, .radii = {.tl = 0, .tr = corner, .br = 0, .bl = 0}},
        {.color = button_hover.for_palette(palette)});
  }
  gfx::Color color = palette.get(is_focus() ? ColorRole::window_text
                                            : ColorRole::window_inactive_text);
  if (pressed) {
    color = accent_of(palette);
  }
  draw_symbol(canvas, button, area, color);
}

void DeepinWindowDecorator::draw_title(DrawContext& context) const {
  if (title().empty()) {
    return;
  }
  // in the middle of the window, but clear of the buttons
  const float left = title_margin;
  const int count = button_count();
  const float used = count == 0
                         ? 0
                         : button_center + (button_size / 2) +
                               (static_cast<float>(count - 1) * button_size);
  const float right = bar_width() - used - title_margin;
  if (!(right > left)) {
    return;
  }
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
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
      button_center - title_bar_height + ((height.ascent - height.descent) / 2);
  system.shape(shown, role)
      .draw(context.canvas, {x, baseline},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
}

}  // namespace deepinlook::details
