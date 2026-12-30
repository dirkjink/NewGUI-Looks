// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/window_frame.hpp>

#include <libngui/gfx/insets.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/window_defs.hpp>

#include <algorithm>
#include <string>
#include <vector>

namespace lookcommon {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::WindowDecorator;

WindowFrame::WindowFrame(const text::TextSystem& text,
                         const FrameButtons& buttons)
    : WindowDecorator(text), buttons_(buttons) {}

bool WindowFrame::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool WindowFrame::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool WindowFrame::is_enabled(Region button) const {
  if (!has_title_bar() || !std::ranges::contains(buttons_.order, button)) {
    return false;
  }
  const bool only_closes =
      buttons_.small_only_closes && window_look() == WindowLook::floating;
  switch (button) {
    case Region::close_button:
      return is_closable();
    case Region::minimize_button:
      return !only_closes && is_minimizable();
    case Region::zoom_button:
      return !only_closes && is_zoomable() &&
             (!buttons_.zoom_needs_resizing || is_resizable());
    default:
      return false;
  }
}

void WindowFrame::state_changed(Change /*change*/) {}

int WindowFrame::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons_.order, [this](Region button) { return is_enabled(button); }));
}

int WindowFrame::place_of(Region button) const {
  int place = 0;
  for (const Region other : buttons_.order) {
    if (other == button) {
      break;
    }
    place += is_enabled(other) ? 1 : 0;
  }
  return place;
}

std::string WindowFrame::fitted_title(const text::TextSystem& text,
                                      text::FontRole role, float width) const {
  return text.string_width(title(), role) <= width
             ? title()
             : text.truncate(title(), width, text::TruncationMode::end, role);
}

gfx::Rect WindowFrame::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const gfx::Insets edge = edges();
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-edge.left, -edge.top, width + edge.right, size.h + edge.bottom};
}

gfx::Rect WindowFrame::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> WindowFrame::sides(float right) const {
  if (!has_border()) {
    return {};
  }
  const gfx::Rect frame = frame_rect();
  const float bottom = content_size().h;
  return {{frame.x0, frame.y0, frame.x1, 0},
          {frame.x0, 0, 0, bottom},
          {right, 0, frame.x1, bottom},
          {frame.x0, bottom, frame.x1, frame.y1}};
}

std::vector<gfx::Rect> WindowFrame::footprint() const {
  return has_border() ? sides(frame_rect().x1 - edges().right)
                      : std::vector<gfx::Rect>();
}

WindowDecorator::Region WindowFrame::region_at(gfx::Point where) const {
  if (!has_border()) {
    return Region::none;
  }
  for (const Region button : buttons_.order) {
    if (button_rect(button).contains(where)) {
      return button;
    }
  }
  if (resize_rect().contains(where)) {
    return Region::right_bottom_corner;
  }
  return title_bar_rect().contains(where) ? Region::title_bar : Region::none;
}

gfx::Rect WindowFrame::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet that resize_strips() has
  const gfx::Rect frame = frame_rect();
  const gfx::Insets edge = edges();
  return {frame.x1 - edge.right, frame.y1 - edge.bottom, frame.x1, frame.y1};
}

float WindowFrame::corner_within(float wanted, float least, float parts) const {
  const gfx::Rect frame = frame_rect();
  return std::max(
      least, std::min({wanted, frame.width() / parts, frame.height() / parts}));
}

std::vector<WindowDecorator::ResizeArea> WindowFrame::resize_strips(
    const gfx::Insets& grip, float corner, float outside) const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  const gfx::Rect frame = frame_rect();
  const gfx::Rect outer = frame.inset_by_copy(-outside, -outside);
  const float left = frame.x0 + grip.left;
  const float right = frame.x1 - grip.right;
  const float top = frame.y0 + grip.top;
  const float bottom = frame.y1 - grip.bottom;
  const float from_x = frame.x0 + corner;
  const float to_x = frame.x1 - corner;
  const float from_y = frame.y0 + corner;
  const float to_y = frame.y1 - corner;
  return {
      {.rect = {outer.x0, from_y, left, to_y}, .region = Region::left_border},
      {.rect = {right, from_y, outer.x1, to_y}, .region = Region::right_border},
      {.rect = {from_x, outer.y0, to_x, top}, .region = Region::top_border},
      {.rect = {from_x, bottom, to_x, outer.y1},
       .region = Region::bottom_border},
      {.rect = {outer.x0, outer.y0, from_x, top},
       .region = Region::left_top_corner},
      {.rect = {outer.x0, top, left, from_y},
       .region = Region::left_top_corner},
      {.rect = {to_x, outer.y0, outer.x1, top},
       .region = Region::right_top_corner},
      {.rect = {right, top, outer.x1, from_y},
       .region = Region::right_top_corner},
      {.rect = {outer.x0, bottom, from_x, outer.y1},
       .region = Region::left_bottom_corner},
      {.rect = {outer.x0, to_y, left, bottom},
       .region = Region::left_bottom_corner},
      {.rect = {to_x, bottom, outer.x1, outer.y1},
       .region = Region::right_bottom_corner},
      {.rect = {right, to_y, outer.x1, bottom},
       .region = Region::right_bottom_corner}};
}

ShadowFrame::ShadowFrame(const text::TextSystem& text,
                         const FrameButtons& buttons, const ShadowGrip& grip)
    : WindowFrame(text, buttons), grip_(grip) {}

std::vector<gfx::Rect> ShadowFrame::footprint() const {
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

gfx::Rect ShadowFrame::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect frame = frame_rect();
  return {frame.x0, frame.y0, frame.x1, 0};
}

gfx::Rect ShadowFrame::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  const gfx::Size size = content_size();
  const gfx::Rect frame = frame_rect();
  // at most a third of a small content, which keeps its middle
  return {size.w - std::min(grip_.corner, size.w / 3),
          size.h - std::min(grip_.corner, size.h / 3), frame.x1 + grip_.outside,
          frame.y1 + grip_.outside};
}

std::vector<WindowDecorator::ResizeArea> ShadowFrame::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the right bottom corner is resize_rect()
  const gfx::Rect frame = frame_rect();
  const float corner = corner_within(grip_.corner, 0, 3);
  const float in = grip_.inside;
  const gfx::Rect outer = frame.inset_by_copy(-grip_.outside, -grip_.outside);
  const gfx::Rect inner = frame.inset_by_copy(in, in);
  const gfx::Rect middle = frame.inset_by_copy(corner, corner);
  return {{.rect = {outer.x0, middle.y0, inner.x0, middle.y1},
           .region = Region::left_border},
          {.rect = {inner.x1, middle.y0, outer.x1, middle.y1},
           .region = Region::right_border},
          {.rect = {middle.x0, outer.y0, middle.x1, inner.y0},
           .region = Region::top_border},
          {.rect = {middle.x0, inner.y1, middle.x1, outer.y1},
           .region = Region::bottom_border},
          {.rect = {outer.x0, outer.y0, middle.x0, inner.y0},
           .region = Region::left_top_corner},
          {.rect = {middle.x1, outer.y0, outer.x1, inner.y0},
           .region = Region::right_top_corner},
          {.rect = {outer.x0, middle.y1, inner.x0, outer.y1},
           .region = Region::left_bottom_corner}};
}

ThinFrame::ThinFrame(const text::TextSystem& text, const FrameButtons& buttons,
                     const ThinGrip& grip)
    : WindowFrame(text, buttons), grip_(grip) {}

float ThinFrame::edge() const {
  return window_look() == WindowLook::bordered ? grip_.line : grip_.edge;
}

float ThinFrame::top_grip() const { return edge(); }

gfx::Rect ThinFrame::bounds() const {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !is_resizable()) {
    return frame;
  }
  const float outside = std::max(0.0F, grip_.width - edge());
  return frame.inset_by_copy(-outside, -outside);
}

std::vector<gfx::Rect> ThinFrame::footprint() const {
  std::vector<gfx::Rect> footprint = sides(content_size().w);
  for (const ResizeArea& area : resize_areas()) {
    footprint.push_back(area.rect);
  }
  return footprint;
}

gfx::Rect ThinFrame::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect corner = WindowFrame::resize_rect();
  const gfx::Rect outside = bounds();
  return {corner.x0, corner.y0, outside.x1, outside.y1};
}

std::vector<WindowDecorator::ResizeArea> ThinFrame::resize_areas() const {
  if (!has_border()) {
    return {};
  }
  return resize_strips({.left = edge(),
                        .top = top_grip(),
                        .right = edge(),
                        .bottom = edges().bottom},
                       corner_within(grip_.corner, 0, 3),
                       std::max(0.0F, grip_.width - edge()));
}

}  // namespace lookcommon
