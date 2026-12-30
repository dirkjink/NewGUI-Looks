// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfluxboxlook/private/fluxbox_window_decorator.hpp>

#include <libfluxboxlook/private/fluxbox_colors.hpp>
#include <libfluxboxlook/private/fluxbox_control_look.hpp>
#include <libfluxboxlook/private/fluxbox_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/window.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace fluxboxlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/fluxbox-look.md, "Window frame".
// A black line goes around the window, another one lies below the title bar and
// above the bar that resizes the window
constexpr float frame_width = line_width;
constexpr float title_height = 18;
constexpr float title_room = title_height + line_width;

// The buttons, a pixel from each other and from the edges of the title bar
constexpr float button_size = 16;
constexpr float button_gap = 1;
constexpr float button_step = button_size + button_gap;

// The bar below the content with the line above it, and its ends with theirs,
// which resize the window sideways too
constexpr float resize_height = 5;
constexpr float resize_end = 21;

// The buttons from the right end of the title bar on
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// The signs of the buttons, as measured
constexpr auto close_sign = std::to_array<std::string_view>(
    {"#..........#", ".#........#.", "..#......#..", "...#....#...",
     "....#..#....", ".....##.....", ".....##.....", "....#..#....",
     "...#....#...", "..#......#..", ".#........#.", "#..........#"});
constexpr auto zoom_sign = std::to_array<std::string_view>(
    {"############", "############", "#..........#", "#..........#",
     "#..........#", "#..........#", "#..........#", "#..........#",
     "#..........#", "#..........#", "#..........#", "############"});
constexpr auto minimize_sign = std::to_array<std::string_view>(
    {"............", "............", "............", "............",
     "............", "............", "............", "............",
     "............", "############", "#..........#", "############"});

std::span<const std::string_view> sign_of(Region button) {
  switch (button) {
    case Region::minimize_button:
      return minimize_sign;
    case Region::zoom_button:
      return zoom_sign;
    default:
      return close_sign;
  }
}

}  // namespace

FluxboxWindowDecorator::FluxboxWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool FluxboxWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool FluxboxWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool FluxboxWindowDecorator::is_enabled(Region button) const {
  if (!has_title_bar()) {
    return false;
  }
  switch (button) {
    case Region::close_button:
      return is_closable();
    case Region::minimize_button:
      return is_minimizable();
    case Region::zoom_button:
      return is_zoomable() && is_resizable();
    default:
      return false;
  }
}

int FluxboxWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float FluxboxWindowDecorator::bar_width() const {
  const auto count = static_cast<float>(button_count());
  return std::max(content_size().w, (count * button_step) + button_gap);
}

float FluxboxWindowDecorator::resize_bar_height() const {
  return has_border() && is_resizable() ? resize_height : 0;
}

gfx::Rect FluxboxWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = frame_width + (has_title_bar() ? title_room : 0);
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width,
          size.h + resize_bar_height() + frame_width};
}

gfx::Rect FluxboxWindowDecorator::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> FluxboxWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = frame_rect();
  const float bottom = std::max(0.0F, content_size().h);
  return {{frame.x0, frame.y0, frame.x1, 0},
          {frame.x0, 0, 0, bottom},
          {frame.x1 - frame_width, 0, frame.x1, bottom},
          {frame.x0, bottom, frame.x1, frame.y1}};
}

gfx::Rect FluxboxWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  return {0, -title_room, bar_width(), -line_width};
}

gfx::Rect FluxboxWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  float right = bar_width() - button_gap;
  for (const Region each : buttons) {
    if (each == button) {
      break;
    }
    right -= is_enabled(each) ? button_step : 0;
  }
  const float top = -title_room + button_gap;
  return {right - button_size, top, right, top + button_size};
}

gfx::Rect FluxboxWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // the right end of the bar; the rest is in resize_areas()
  const gfx::Rect frame = frame_rect();
  const float end = std::min(resize_end + frame_width, frame.width() / 2);
  return {frame.x1 - end, frame.y1 - resize_height - frame_width, frame.x1,
          frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
FluxboxWindowDecorator::resize_areas() const {
  const gfx::Rect right = resize_rect();
  if (!has_area(right)) {
    return {};
  }
  // the bar below the content: its ends and its middle
  const gfx::Rect frame = frame_rect();
  const float from = frame.x0 + right.width();
  return {{.rect = {from, right.y0, right.x0, frame.y1},
           .region = Region::bottom_border},
          {.rect = {frame.x0, right.y0, from, frame.y1},
           .region = Region::left_bottom_corner},
          {.rect = right, .region = Region::right_bottom_corner}};
}

Region FluxboxWindowDecorator::region_at(gfx::Point where) const {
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
  // the rest of the bar that resizes is in resize_areas()
  return title_bar_rect().contains(where) ? Region::title_bar : Region::none;
}

void FluxboxWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void FluxboxWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  fill(canvas, frame, theme_of(context.palette).line);
  if (has_title_bar()) {
    draw_title_bar(context);
  }
  draw_resize_bar(context);
  canvas.restore();
}

void FluxboxWindowDecorator::draw_title_bar(DrawContext& context) const {
  const Ends face = is_focus() ? accent_of(context.palette).face
                               : face_of(theme_of(context.palette));
  const gfx::Rect bar = title_bar_rect();
  fill(context.canvas, bar, gradient(bar, face));
  gfx::Rect middle = bar;
  for (const Region button : buttons) {
    if (const gfx::Rect area = button_rect(button); has_area(area)) {
      draw_button(context, button, face);
      middle.x1 = area.x0;
    }
  }
  draw_title(context, middle);
}

void FluxboxWindowDecorator::draw_button(DrawContext& context, Region button,
                                         const Ends& face) const {
  gfx::Canvas& canvas = context.canvas;
  const gfx::Rect area = button_rect(button);
  if (is_pressed(button)) {
    draw_pressed(canvas, area);
  } else {
    // a surface of its own, a pixel later than that of the title bar
    fill(canvas, area, gradient(area, face));
  }
  // the signs are less bright than the title; on a light accent both are black
  const gfx::Color text = context.palette.get(
      is_focus() ? ColorRole::window_text : ColorRole::window_inactive_text);
  const bool bright = is_pressed(button) || (is_focus() && is_light(text));
  const std::span<const std::string_view> sign = sign_of(button);
  const auto size = static_cast<float>(sign.size());
  draw_pattern(canvas, box_in(area, {size, size}), sign, '#',
               bright ? pressed_text : text);
}

void FluxboxWindowDecorator::draw_resize_bar(DrawContext& context) const {
  const float height = resize_bar_height();
  if (!(height > 0)) {
    return;
  }
  // it is the same without the focus
  gfx::Canvas& canvas = context.canvas;
  const gfx::Rect frame = frame_rect();
  const float bottom = frame.y1 - frame_width;
  const gfx::Rect bar{frame.x0 + frame_width, bottom - height + line_width,
                      frame.x1 - frame_width, bottom};
  fill(canvas, bar, gradient(bar, face_of(theme_of(context.palette))));
  // two lines part its ends from its middle
  if (bar.width() <= 2 * resize_end) {
    return;
  }
  for (const float x :
       {bar.x0 + resize_end - line_width, bar.x1 - resize_end}) {
    fill(canvas, {x, bar.y0, x + line_width, bar.y1},
         theme_of(context.palette).line);
  }
}

void FluxboxWindowDecorator::draw_title(DrawContext& context,
                                        const gfx::Rect& box) const {
  constexpr float room = 3;
  const gfx::Rect area = box.inset_by_copy(room, 0);
  if (!has_area(area) || title().empty()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
  const std::string shown =
      system.string_width(title(), role) <= area.width()
          ? title()
          : system.truncate(title(), area.width(), text::TruncationMode::end,
                            role);
  const text::FontHeight height = system.height(role);
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  const float left =
      std::floor((area.width() - system.string_width(shown, role)) / 2);
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(canvas, {area.x0 + std::max(0.0F, left), std::round(baseline)},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace fluxboxlook::details
