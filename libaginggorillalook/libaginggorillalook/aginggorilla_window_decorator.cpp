// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libaginggorillalook/private/aginggorilla_window_decorator.hpp>

#include <libaginggorillalook/private/aginggorilla_colors.hpp>
#include <libaginggorillalook/private/aginggorilla_control_look.hpp>
#include <libaginggorillalook/private/aginggorilla_drawing.hpp>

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

namespace aginggorillalook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/aginggorilla-look.md, "Window frame".
// The border at the sides, below and above a window without a title bar: from
// the outside a black line, one of two pixels, a gray and a light one
constexpr float frame_width = 6;
constexpr float title_height = 26;
// how much of the border resizes above
constexpr float resize_top = 3;

// The parts of the border, from the content outwards
constexpr float light_width = 2;
constexpr float gray_width = 3;
constexpr float dark_width = 5;

// The black bar of the title in it: how far it begins above the content and
// ends above it, and the line around its stripes
constexpr float bar_top = 20;
constexpr float bar_bottom = 4;
constexpr float bar_line = 2;

// The buttons, side by side with a pixel around the round part, which reaches
// from the bar down to the content
constexpr gfx::Size button_size{17, 18};
constexpr float button_right = 2;
constexpr float least_title = 30;

// The title: its distance from the end of the bar and from the buttons
constexpr float title_left = 6;
constexpr float title_right = 4;

// How far a corner of the frame, which resizes in two directions, reaches along
// the edges
constexpr float corner_length = 20;

float corner_length_of(const gfx::Rect& frame) {
  return std::max(frame_width, std::min({corner_length, frame.width() / 2,
                                         frame.height() / 2}));
}

// The buttons from the right end of the title bar on
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// The signs of the buttons, as measured: '#' is white, 'o' and '-' are its soft
// edges
constexpr auto close_rows =
    std::to_array<std::string_view>({"-o-.-o-", "-##o##o", ".o###o.", ".-###-.",
                                     ".o###o.", "-##o##o", "-#-.-#-"});
constexpr auto zoom_rows =
    std::to_array<std::string_view>({"-ooooo-", "-#####-", "-#ooo#o", "-#...#o",
                                     "-#...#o", "-#---#o", "-#####o"});
constexpr auto minimize_rows = std::to_array<std::string_view>(
    {"-oo-...", "-o##-..", "-###-..", "-###oo.", ".-o###-", "..-###o",
     "..-#o#o", "..-###o", "...---."});

std::span<const std::string_view> sign_of(Region button) {
  switch (button) {
    case Region::minimize_button:
      return minimize_rows;
    case Region::zoom_button:
      return zoom_rows;
    default:
      return close_rows;
  }
}

// The place of the round part in a button's area.
gfx::Rect ball_in(const gfx::Rect& area) {
  return {area.x0 + 1, area.y0 + 1, area.x1 - 1, area.y1};
}

}  // namespace

AgingGorillaWindowDecorator::AgingGorillaWindowDecorator(
    const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool AgingGorillaWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool AgingGorillaWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool AgingGorillaWindowDecorator::is_enabled(Region button) const {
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

float AgingGorillaWindowDecorator::buttons_width() const {
  return button_size.w *
         static_cast<float>(std::ranges::count_if(
             buttons, [this](Region button) { return is_enabled(button); }));
}

float AgingGorillaWindowDecorator::bar_width() const {
  return std::max(content_size().w,
                  buttons_width() + button_right + least_title);
}

gfx::Rect AgingGorillaWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_height : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect AgingGorillaWindowDecorator::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> AgingGorillaWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = frame_rect();
  const float bottom = std::max(0.0F, content_size().h);
  return {{frame.x0, frame.y0, frame.x1, 0},
          {frame.x0, 0, 0, bottom},
          {content_size().w, 0, frame.x1, bottom},
          {frame.x0, bottom, frame.x1, frame.y1}};
}

gfx::Rect AgingGorillaWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the frame, which resizes, and the content
  return {0, resize_top - title_height, bar_width(), 0};
}

gfx::Rect AgingGorillaWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right end on, without gaps for the ones the window does without
  int place = 0;
  for (const Region other : buttons) {
    if (other == button) {
      break;
    }
    place += is_enabled(other) ? 1 : 0;
  }
  const float right =
      bar_width() - button_right - (static_cast<float>(place) * button_size.w);
  return {right - button_size.w, -button_size.h, right, 0};
}

gfx::Rect AgingGorillaWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
AgingGorillaWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame itself: strips along the edges, and corners of two arms each
  const gfx::Rect frame = frame_rect();
  const float corner = corner_length_of(frame);
  const float left = frame.x0 + frame_width;
  const float right = frame.x1 - frame_width;
  const float top = frame.y0 + (has_title_bar() ? resize_top : frame_width);
  const float bottom = frame.y1 - frame_width;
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

Region AgingGorillaWindowDecorator::region_at(gfx::Point where) const {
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

void AgingGorillaWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void AgingGorillaWindowDecorator::draw(DrawContext& context) {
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
  draw_edge(context);
  if (has_title_bar()) {
    draw_title_bar(context);
  }
  canvas.restore();
}

void AgingGorillaWindowDecorator::draw_edge(DrawContext& context) const {
  gfx::Canvas& canvas = context.canvas;
  const gfx::Rect frame = frame_rect();
  const gfx::Color paper = theme_of(context.palette).paper;
  // without the focus the outer line has the color of windows
  fill(canvas, frame,
       context.palette.get(is_focus() ? ColorRole::window_border
                                      : ColorRole::window_inactive_border));
  const gfx::Rect content{0, 0, frame.x1 - frame_width, content_size().h};
  const float top = frame.y0 + frame_width;
  const auto around = [&](float width, float right) {
    return gfx::Rect{-width, top - width, content.x1 + right,
                     content.y1 + width};
  };
  fill(canvas, around(dark_width, dark_width), black);
  // the gray line is above and at the left only; below the content a white one
  // comes first
  gfx::Rect inside = around(gray_width, light_width);
  fill(canvas, inside, border_shade);
  inside = around(light_width, light_width);
  inside.y1 += line_width;
  fill(canvas, inside, border);
  fill(canvas, {content.x0, top, content.x1, content.y1}, paper);
  fill(canvas, {content.x0, content.y1, content.x1, content.y1 + line_width},
       white);
  // the corners are missing
  const auto dot = [&](float left, float upper) {
    fill(canvas, {left, upper, left + 1, upper + 1}, paper);
  };
  dot(frame.x0, frame.y0);
  dot(frame.x0 + 1, frame.y0 + 1);
  dot(frame.x1 - 1, frame.y0);
  dot(frame.x0, frame.y1 - 1);
  dot(frame.x1 - 1, frame.y1 - 1);
  if (!is_focus()) {
    dot(frame.x0 + 2, frame.y0 + 2);
    dot(frame.x1 - 2, frame.y0 + 1);
  }
}

void AgingGorillaWindowDecorator::draw_title_bar(DrawContext& context) const {
  const float width = bar_width();
  const gfx::Rect bar{0, -bar_top, width, -bar_bottom};
  fill(context.canvas, bar, black);
  draw_face(context.canvas, bar.inset_by_copy(bar_line, bar_line),
            title_face());
  for (const Region button : buttons) {
    draw_button(context, button);
  }
  const float right = width - button_right - buttons_width() - title_right;
  draw_title(context, {title_left, bar.y0, right, bar.y1});
}

void AgingGorillaWindowDecorator::draw_button(DrawContext& context,
                                              Region button) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  const gfx::Rect ball = ball_in(area);
  // the original does not show that one is pressed
  const Face face = accent_face(accent_of(context.palette).color);
  draw_ball(context.canvas, ball, is_pressed(button) ? turned(face) : face);
  constexpr float pale = 0.5F;
  const gfx::Color sign = accent_of(context.palette).text;
  // all signs begin in the same row
  constexpr gfx::Point place{4, 5};
  const std::span<const std::string_view> rows = sign_of(button);
  draw_sign(context.canvas,
            {ball.x0 + place.x, ball.y0 + place.y,
             ball.x0 + place.x + static_cast<float>(rows.front().size()),
             ball.y0 + place.y + static_cast<float>(rows.size())},
            rows, is_focus() ? sign : sign.with_alpha(pale), 1);
}

void AgingGorillaWindowDecorator::draw_title(DrawContext& context,
                                             const gfx::Rect& area) const {
  if (!has_area(area) || title().empty()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
  const float most = area.width();
  const std::string shown =
      system.string_width(title(), role) <= most
          ? title()
          : system.truncate(title(), most, text::TruncationMode::end, role);
  const text::FontHeight height = system.height(role);
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(canvas, {area.x0, std::round(baseline)},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace aginggorillalook::details
