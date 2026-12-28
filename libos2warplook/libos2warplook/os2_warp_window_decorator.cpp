// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libos2warplook/private/os2_warp_window_decorator.hpp>

#include <libos2warplook/private/os2_warp_colors.hpp>
#include <libos2warplook/private/os2_warp_control_look.hpp>
#include <libos2warplook/private/os2_warp_drawing.hpp>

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
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace os2warplook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/os2-warp-look.md, "Window frame".
// The frame around the window at its sides, and above and below; the same
// around a window that cannot be resized
constexpr float frame_width = 4;
constexpr float frame_height = 5;
constexpr float fixed_frame = 4;
// The title bar, that of a floating window
constexpr float caption_height = 18;
constexpr float small_caption_height = 15;
// The buttons stand in squares as high as the title bar; the sign of the one
// that minimizes is smaller
constexpr float sign_size = 14;
constexpr float small_sign_size = 11;
constexpr float minimize_sign_size = 8;
constexpr float title_margin = 9;

// from the right end of the title bar on
constexpr std::array buttons{Region::zoom_button, Region::minimize_button,
                             Region::close_button};

// Whether a window of this look has a small title bar.
bool is_small(WindowLook look) { return look == WindowLook::floating; }

float caption_height_of(WindowLook look) {
  return is_small(look) ? small_caption_height : caption_height;
}

// The sign that closes in \a area: a square cut in two from corner to corner,
// both halves carved into the button.
void draw_cut_square(gfx::Canvas& canvas, const gfx::Rect& area,
                     const Shades& shades) {
  const float size = area.width();
  const auto line = [&](float x0, float y0, float x1, float y1,
                        const gfx::Color& color) {
    fill(canvas, {area.x0 + x0, area.y0 + y0, area.x0 + x1, area.y0 + y1},
         color);
  };
  constexpr float first = 2;
  constexpr float cut = 3;
  const float last = size - first;
  line(first, first, last - cut, first + 1, shades.dark);
  line(first, first + 1, first + 1, last - cut, shades.dark);
  line(first + cut, last - 1, last, last, shades.light);
  line(last - 1, first + cut, last, last - 1, shades.light);
  // the cut, a pixel in every row
  const auto steps = static_cast<std::int32_t>(last - first - cut);
  for (std::int32_t i = 0; i < steps; i++) {
    const auto step = static_cast<float>(i);
    const float x = last - cut - step;
    const float y = first + 1 + step;
    line(x, y, x + 1, y + 1, shades.light);
    line(x + 1, y + 1, x + 2, y + 2, shades.dark);
  }
}

}  // namespace

Os2WarpWindowDecorator::Os2WarpWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool Os2WarpWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool Os2WarpWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool Os2WarpWindowDecorator::is_enabled(Region button) const {
  return is_shown(button) && (button != Region::close_button || is_closable());
}

bool Os2WarpWindowDecorator::is_shown(Region button) const {
  if (!has_title_bar()) {
    return false;
  }
  // the one that closes always, the others when they do something
  switch (button) {
    case Region::close_button:
      return true;
    case Region::minimize_button:
      return !is_small(window_look()) && is_minimizable();
    case Region::zoom_button:
      return !is_small(window_look()) && is_zoomable();
    default:
      return false;
  }
}

gfx::Size Os2WarpWindowDecorator::border() const {
  return is_resizable() ? gfx::Size{frame_width, frame_height}
                        : gfx::Size{fixed_frame, fixed_frame};
}

float Os2WarpWindowDecorator::bar_width() const {
  const auto shown = std::ranges::count_if(
      buttons, [this](Region button) { return is_shown(button); });
  return std::max(content_size().w,
                  static_cast<float>(shown) * caption_height_of(window_look()));
}

gfx::Rect Os2WarpWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const gfx::Size edge = border();
  const float top =
      has_title_bar() ? edge.h + caption_height_of(window_look()) : edge.h;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-edge.w, -top, width + edge.w, size.h + edge.h};
}

gfx::Rect Os2WarpWindowDecorator::bounds() const {
  // these windows have no shadow
  return frame_rect();
}

std::vector<gfx::Rect> Os2WarpWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = frame_rect();
  const float bottom = std::max(0.0F, content_size().h);
  return {{frame.x0, frame.y0, frame.x1, 0},
          {frame.x0, 0, 0, bottom},
          {std::max(0.0F, content_size().w), 0, frame.x1, bottom},
          {frame.x0, bottom, frame.x1, frame.y1}};
}

gfx::Rect Os2WarpWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // the frame above it resizes the window
  return {0, -caption_height_of(window_look()), bar_width(), 0};
}

gfx::Rect Os2WarpWindowDecorator::button_area(Region button) const {
  if (!is_shown(button)) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect bar = title_bar_rect();
  const float side = bar.height();
  float right = bar.x1;
  for (const Region other : buttons) {
    if (other == button) {
      break;
    }
    right -= is_shown(other) ? side : 0;
  }
  return {right - side, bar.y0, right, bar.y1};
}

gfx::Rect Os2WarpWindowDecorator::button_rect(Region button) const {
  return is_enabled(button) ? button_area(button) : gfx::Rect{0, 0, 0, 0};
}

gfx::Rect Os2WarpWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_height, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
Os2WarpWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame itself: strips along the edges, and corners of two arms each,
  // which reach as far as the title bar is high
  constexpr float corner_length = frame_height + caption_height;
  const gfx::Rect frame = frame_rect();
  const float corner = std::max(
      frame_height,
      std::min({corner_length, frame.width() / 2, frame.height() / 2}));
  const float left = frame.x0 + frame_width;
  const float right = frame.x1 - frame_width;
  const float top = frame.y0 + frame_height;
  const float bottom = frame.y1 - frame_height;
  const float from_x = frame.x0 + corner;
  const float to_x = frame.x1 - corner;
  const float from_y = frame.y0 + corner;
  const float to_y = frame.y1 - corner;
  return {
      {.rect = {frame.x0, from_y, left, to_y}, .region = Region::left_border},
      {.rect = {right, from_y, frame.x1, to_y}, .region = Region::right_border},
      {.rect = {from_x, frame.y0, to_x, top}, .region = Region::top_border},
      {.rect = {from_x, bottom, to_x, frame.y1},
       .region = Region::bottom_border},
      {.rect = {frame.x0, frame.y0, from_x, top},
       .region = Region::left_top_corner},
      {.rect = {frame.x0, top, left, from_y},
       .region = Region::left_top_corner},
      {.rect = {to_x, frame.y0, frame.x1, top},
       .region = Region::right_top_corner},
      {.rect = {right, top, frame.x1, from_y},
       .region = Region::right_top_corner},
      {.rect = {frame.x0, bottom, from_x, frame.y1},
       .region = Region::left_bottom_corner},
      {.rect = {frame.x0, to_y, left, bottom},
       .region = Region::left_bottom_corner},
      {.rect = {to_x, bottom, right, frame.y1},
       .region = Region::right_bottom_corner},
      {.rect = {right, to_y, frame.x1, bottom},
       .region = Region::right_bottom_corner}};
}

Region Os2WarpWindowDecorator::region_at(gfx::Point where) const {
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
  // the window's other edges are in resize_areas()
  return title_bar_rect().contains(where) ? Region::title_bar : Region::none;
}

void Os2WarpWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void Os2WarpWindowDecorator::draw(DrawContext& context) {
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
  const Shades shades = panel_shades(context.palette);
  gfx::Rect edge = frame;
  draw_surface(canvas, edge, shades, Edge::window, shades.surface);
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }
  draw_caption(context);
  for (const Region button : buttons) {
    draw_button(context, button);
  }
}

void Os2WarpWindowDecorator::draw_button(DrawContext& context,
                                         Region button) const {
  const gfx::Rect area = button_area(button);
  if (!has_area(area)) {
    return;
  }
  const Shades plain = panel_shades(context.palette);
  Shades shades = is_enabled(button) ? plain : faded(plain);
  if (is_pressed(button)) {
    std::swap(shades.light, shades.dark);
  }
  const float full = is_small(window_look()) ? small_sign_size : sign_size;
  const float size =
      button == Region::minimize_button ? minimize_sign_size : full;
  gfx::Rect sign = box_in(area, {size, size});
  const gfx::Rect outside = sign;
  draw_edge(context.canvas, sign, shades, Edge::thin_raised);
  if (button == Region::close_button) {
    draw_cut_square(context.canvas, outside, shades);
    return;
  }
  // a large window and a small one
  sign = sign.inset_by_copy(line_width, line_width);
  draw_edge(context.canvas, sign, shades, Edge::thin_sunken);
}

void Os2WarpWindowDecorator::draw_caption(DrawContext& context) const {
  const gfx::Rect bar = title_bar_rect();
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  const gfx::Color first = palette.get(
      is_focus() ? ColorRole::window_tab : ColorRole::window_inactive_tab);
  // up to the buttons, which stand on the frame
  gfx::Rect area = bar;
  for (const Region button : buttons) {
    if (is_shown(button)) {
      area.x1 = std::min(area.x1, button_area(button).x0);
    }
  }
  if (!has_area(area)) {
    return;
  }
  fill(canvas, area, first);
  if (is_focus()) {
    gfx::Rect edge = area;
    draw_edge(canvas, edge, panel_shades(palette), Edge::thin_sunken);
  }
  const float room = area.width() - (2 * title_margin);
  if (title().empty() || !(room > 0)) {
    return;
  }
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
  const std::string shown =
      system.string_width(title(), role) <= room
          ? title()
          : system.truncate(title(), room, text::TruncationMode::end, role);
  const text::FontHeight height = system.height(role);
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(
          canvas, {area.x0 + title_margin, std::round(baseline)},
          {.color = palette.get(is_focus() ? ColorRole::window_text
                                           : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace os2warplook::details
