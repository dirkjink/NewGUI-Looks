// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libthinicelook/private/thinice_window_decorator.hpp>

#include <libthinicelook/private/thinice_colors.hpp>
#include <libthinicelook/private/thinice_control_look.hpp>
#include <libthinicelook/private/thinice_drawing.hpp>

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

namespace thinicelook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/thinice-look.md, "Window frame".
// The frame around the window: a black line, a light one inside it above and at
// the left, a dark one below and at the right, and the color of windows
constexpr float frame_width = 4;
constexpr float title_bar_height = 19;

// The box of the title: how far it begins from the left and the upper edge of
// the frame, its distance from the buttons and its height
constexpr float title_left = 3;
constexpr float title_top = 2;
constexpr float title_gap = 2;
constexpr float title_height = 15;

// The buttons, this far from the upper and the right edge of the frame and from
// each other
constexpr gfx::Size button_size{16, 16};
constexpr float button_top = 1;
constexpr float button_inset = 3;
constexpr float button_gap = 2;
constexpr float button_step = button_size.w + button_gap;

// The buttons, from the right end on
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// How far a corner of the frame, which resizes in two directions, reaches along
// the edges
constexpr float corner_length = 20;

float corner_length_of(const gfx::Rect& frame) {
  return std::max(frame_width, std::min({corner_length, frame.width() / 2,
                                         frame.height() / 2}));
}

// The signs of the buttons, as measured
constexpr auto close_sign = std::to_array<std::string_view>(
    {"##......##", "###....###", ".###..###.", "..######..", "...####...",
     "...####...", "..######..", ".###..###.", "###....###", "##......##"});
constexpr auto zoom_sign = std::to_array<std::string_view>(
    {"##########", "##########", "#........#", "#........#", "#........#",
     "#........#", "#........#", "#........#", "#........#", "##########"});
constexpr auto minimize_sign = std::to_array<std::string_view>(
    {"..........", "..........", "..........", "..........", "..........",
     "..........", "..........", "..........", "##########", "##########"});

std::span<const std::string_view> sign_of(Region button) {
  switch (button) {
    case Region::zoom_button:
      return zoom_sign;
    case Region::minimize_button:
      return minimize_sign;
    default:
      return close_sign;
  }
}

// Draws a line on each side of \a rect, one color above and at the left and one
// on the other sides, and leaves out the two corners where the colors meet.
void draw_corner_edge(gfx::Canvas& canvas, const gfx::Rect& rect,
                      const gfx::Color& upper, const gfx::Color& lower) {
  const float right = rect.x1 - line_width;
  const float bottom = rect.y1 - line_width;
  fill(canvas, {rect.x0, rect.y0, right, rect.y0 + line_width}, upper);
  fill(canvas, {rect.x0, rect.y0, rect.x0 + line_width, bottom}, upper);
  fill(canvas, {rect.x0 + line_width, bottom, rect.x1, rect.y1}, lower);
  fill(canvas, {right, rect.y0 + line_width, rect.x1, rect.y1}, lower);
}

// The colors of the box of the title.
struct TitleColors {
  gfx::Color line{};    // around it
  gfx::Color corner{};  // the four pixels in the corners of that line
  gfx::Color odd{};     // the first row, the third one and so on
  gfx::Color even{};    // the rows between them
};

TitleColors title_colors_of(const Theme& theme, bool focus) {
  // parts of black in the accent and in the color of windows, as measured
  const auto darker = [](const gfx::Color& color, float part) {
    return mix(color, line_color, part);
  };
  if (focus) {
    return {.line = darker(theme.chosen, 0.6F),
            .corner = darker(theme.paper, 0.5F),
            .odd = darker(theme.chosen, 0.1F),
            .even = theme.chosen};
  }
  return {.line = darker(theme.paper, 0.3F),
          .corner = darker(theme.paper, 0.2F),
          .odd = darker(theme.paper, 0.2F),
          .even = darker(theme.paper, 0.1F)};
}

}  // namespace

ThinIceWindowDecorator::ThinIceWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool ThinIceWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool ThinIceWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool ThinIceWindowDecorator::is_enabled(Region button) const {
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

int ThinIceWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float ThinIceWindowDecorator::bar_width() const {
  const auto count = static_cast<float>(button_count());
  return std::max(content_size().w, count * button_step);
}

gfx::Rect ThinIceWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect ThinIceWindowDecorator::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> ThinIceWindowDecorator::footprint() const {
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

gfx::Rect ThinIceWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the frame, which resizes, and the content
  constexpr float resize_top = 3;
  return {0, resize_top - title_bar_height, bar_width(), 0};
}

gfx::Rect ThinIceWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right, without gaps for the ones the window does without
  int place = 0;
  for (const Region other : buttons) {
    if (other == button) {
      break;
    }
    place += is_enabled(other) ? 1 : 0;
  }
  const gfx::Rect frame = frame_rect();
  const float right =
      frame.x1 - button_inset - (static_cast<float>(place) * button_step);
  const float top = frame.y0 + button_top;
  return {right - button_size.w, top, right, top + button_size.h};
}

gfx::Rect ThinIceWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
ThinIceWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame itself: strips along the edges, and corners of two arms each
  const gfx::Rect frame = frame_rect();
  const float corner = corner_length_of(frame);
  const float left = frame.x0 + frame_width;
  const float right = frame.x1 - frame_width;
  // the last button of a title bar reaches into the frame
  const float beside = std::max(right, frame.x1 - button_inset);
  // a title bar is lower than the frame is wide elsewhere
  const float top =
      has_title_bar() ? title_bar_rect().y0 : frame.y0 + frame_width;
  // the buttons reach nearer to the upper edge than the rest of the bar
  const float buttons_left =
      button_count() > 0 ? title_end() + title_gap : frame.x1;
  const float above = std::min(top, frame.y0 + button_top);
  const float bottom = frame.y1 - frame_width;
  const float from_x = frame.x0 + corner;
  const float to_x = frame.x1 - corner;
  const float from_y = frame.y0 + corner;
  const float to_y = frame.y1 - corner;
  return {
      {.rect = {frame.x0, from_y, left, to_y}, .region = Region::left_border},
      {.rect = {beside, from_y, frame.x1, to_y},
       .region = Region::right_border},
      {.rect = {from_x, frame.y0, std::min(to_x, buttons_left), top},
       .region = Region::top_border},
      {.rect = {std::min(to_x, buttons_left), frame.y0, to_x, above},
       .region = Region::top_border},
      {.rect = {from_x, bottom, to_x, frame.y1},
       .region = Region::bottom_border},
      {.rect = {frame.x0, frame.y0, std::min(from_x, buttons_left), top},
       .region = Region::left_top_corner},
      {.rect = {frame.x0, top, left, from_y},
       .region = Region::left_top_corner},
      {.rect = {to_x, frame.y0, frame.x1, button_count() > 0 ? above : top},
       .region = Region::right_top_corner},
      {.rect = {beside, top, frame.x1, from_y},
       .region = Region::right_top_corner},
      {.rect = {frame.x0, bottom, from_x, frame.y1},
       .region = Region::left_bottom_corner},
      {.rect = {frame.x0, to_y, left, bottom},
       .region = Region::left_bottom_corner},
      {.rect = {to_x, bottom, right, frame.y1},
       .region = Region::right_bottom_corner},
      {.rect = {beside, to_y, frame.x1, bottom},
       .region = Region::right_bottom_corner}};
}

Region ThinIceWindowDecorator::region_at(gfx::Point where) const {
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

void ThinIceWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void ThinIceWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  const Theme theme = theme_of(context.palette);
  const Surface paper = surface_of(theme.paper);
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  fill(canvas, frame, theme.paper);
  gfx::Rect inside = frame;
  draw_lines(
      canvas, inside,
      context.palette.get(is_focus() ? ColorRole::window_border
                                     : ColorRole::window_inactive_border));
  draw_corner_edge(canvas, inside, paper.light, paper.dark);
  if (has_title_bar()) {
    draw_title_box(context);
    for (const Region button : buttons) {
      draw_button(context, button);
    }
  }
  canvas.restore();
}

void ThinIceWindowDecorator::draw_title_box(DrawContext& context) const {
  const gfx::Rect frame = frame_rect();
  const float top = frame.y0 + title_top;
  const gfx::Rect box{frame.x0 + title_left, top, title_end(),
                      top + title_height};
  constexpr float least = 4;
  if (!has_area(box) || box.width() < least) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const TitleColors colors =
      title_colors_of(theme_of(context.palette), is_focus());
  gfx::Rect inside = box;
  draw_lines(canvas, inside, colors.line);
  for (const float x : {box.x0, box.x1 - line_width}) {
    for (const float y : {box.y0, box.y1 - line_width}) {
      fill(canvas, {x, y, x + line_width, y + line_width}, colors.corner);
    }
  }
  fill(canvas, inside, colors.even);
  constexpr int rows = static_cast<int>(title_height) - 2;
  for (int row = 0; row < rows; row += 2) {
    const float y = inside.y0 + static_cast<float>(row);
    fill(canvas, {inside.x0, y, inside.x1, y + line_width}, colors.odd);
  }
  draw_title(context, inside);
}

float ThinIceWindowDecorator::title_end() const {
  const gfx::Rect frame = frame_rect();
  float end = frame.x1 - title_left;
  for (const Region region : buttons) {
    if (const gfx::Rect button = button_rect(region); has_area(button)) {
      end = std::min(end, button.x0 - title_gap);
    }
  }
  return end;
}

void ThinIceWindowDecorator::draw_button(DrawContext& context,
                                         Region button) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  if (is_pressed(button)) {
    // a sunk box, darker than the frame
    constexpr float part = 0.1F;
    const Surface surface = surface_of(theme.paper);
    fill(canvas, area.inset_by_copy(line_width, line_width),
         mix(theme.paper, line_color, part));
    draw_corner_edge(canvas, area, surface.dark, surface.light);
  }
  const std::span<const std::string_view> sign = sign_of(button);
  const auto width = static_cast<float>(sign.front().size());
  const gfx::Rect place = box_in(area, {width, width});
  // its shadow is blurred in the original: two faint copies
  constexpr float near = 0.12F;
  constexpr float far = 0.07F;
  draw_pattern(canvas, place.offset_by_copy(line_width, line_width), sign, '#',
               line_color.with_alpha(near));
  draw_pattern(canvas, place.offset_by_copy(0, line_width), sign, '#',
               line_color.with_alpha(far));
  draw_pattern(canvas, place, sign, '#', theme.ink);
}

void ThinIceWindowDecorator::draw_title(DrawContext& context,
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
  // in the middle
  const float left = std::max(
      area.x0, (area.x0 + area.x1 - system.string_width(shown, role)) / 2);
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(canvas, {std::round(left), std::round(baseline)},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace thinicelook::details
