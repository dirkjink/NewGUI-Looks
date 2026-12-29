// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libhumanlook/private/human_window_decorator.hpp>

#include <libhumanlook/private/human_colors.hpp>
#include <libhumanlook/private/human_control_look.hpp>
#include <libhumanlook/private/human_drawing.hpp>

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

namespace humanlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::Border;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/human-look.md, "Window frame".
// The frame around the window: a dark line, a light or dark edge, and the color
// of the window
constexpr float frame_width = 5;
constexpr float frame_radius = 7;
// The title bar with the line above it and the one below it
constexpr float title_bar_height = 22;

// The buttons, this far from the upper line of the title bar, from the window's
// line and from each other
constexpr gfx::Size button_size{22, 16};
constexpr float button_top = 2;
constexpr float button_inset = 4;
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

// The sign of a button in \a box: a line, a window or a cross, 8 x 8. Each part
// is drawn \a wider on all sides, for the line around it.
void draw_symbol(gfx::Canvas& canvas, const gfx::Rect& box, Region button,
                 const gfx::Color& color, float wider) {
  constexpr gfx::Point at{7, 4};
  const auto draw = [&](const gfx::Rect& part) {
    fill(canvas,
         part.offset_by_copy(box.x0 + at.x, box.y0 + at.y)
             .inset_by_copy(-wider, -wider),
         color);
  };
  switch (button) {
    case Region::minimize_button:
      draw({0, 6, 8, 8});
      break;
    case Region::zoom_button:
      draw({0, 0, 8, 2});
      draw({0, 2, 1, 7});
      draw({7, 2, 8, 7});
      draw({0, 7, 8, 8});
      break;
    default:
      // the arms get closer until they meet, and apart again
      for (const float y : {0.0F, 7.0F}) {
        draw({0, y, 2, y + 1});
        draw({6, y, 8, y + 1});
      }
      for (const float y : {1.0F, 6.0F}) {
        draw({0, y, 3, y + 1});
        draw({5, y, 8, y + 1});
      }
      draw({1, 2, 7, 3});
      draw({2, 3, 6, 5});
      draw({1, 5, 7, 6});
      break;
  }
}

}  // namespace

HumanWindowDecorator::HumanWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool HumanWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool HumanWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool HumanWindowDecorator::is_enabled(Region button) const {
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

int HumanWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float HumanWindowDecorator::bar_width() const {
  const auto count = static_cast<float>(button_count());
  return std::max(content_size().w, count * button_step);
}

gfx::Rect HumanWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect HumanWindowDecorator::bounds() const {
  // the window manager drew no shadow
  return frame_rect();
}

std::vector<gfx::Rect> HumanWindowDecorator::footprint() const {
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

gfx::Rect HumanWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the frame, which resizes, and the content
  constexpr float resize_top = 3;
  return {0, resize_top - title_bar_height, bar_width(), 0};
}

gfx::Rect HumanWindowDecorator::button_rect(Region button) const {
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
  const float right = frame.x1 - line_width - button_inset -
                      (static_cast<float>(place) * button_step);
  const float top = frame.y0 + line_width + button_top;
  return {right - button_size.w, top, right, top + button_size.h};
}

gfx::Rect HumanWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
HumanWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame itself: strips along the edges, and corners of two arms each
  const gfx::Rect frame = frame_rect();
  const float corner = corner_length_of(frame);
  const float left = frame.x0 + frame_width;
  const float right = frame.x1 - frame_width;
  // the last button of a title bar reaches into the frame
  const float beside = std::max(right, frame.x1 - line_width - button_inset);
  // a title bar is lower than the frame is wide elsewhere
  const float top =
      has_title_bar() ? title_bar_rect().y0 : frame.y0 + frame_width;
  const float bottom = frame.y1 - frame_width;
  const float from_x = frame.x0 + corner;
  const float to_x = frame.x1 - corner;
  const float from_y = frame.y0 + corner;
  const float to_y = frame.y1 - corner;
  return {
      {.rect = {frame.x0, from_y, left, to_y}, .region = Region::left_border},
      {.rect = {beside, from_y, frame.x1, to_y},
       .region = Region::right_border},
      {.rect = {from_x, frame.y0, to_x, top}, .region = Region::top_border},
      {.rect = {from_x, bottom, to_x, frame.y1},
       .region = Region::bottom_border},
      {.rect = {frame.x0, frame.y0, from_x, top},
       .region = Region::left_top_corner},
      {.rect = {frame.x0, top, left, from_y},
       .region = Region::left_top_corner},
      {.rect = {to_x, frame.y0, frame.x1, top},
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

Region HumanWindowDecorator::region_at(gfx::Point where) const {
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

void HumanWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void HumanWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  const Theme theme = theme_of(context.palette);
  const auto round = [](const gfx::Rect& rect, float radius) {
    return gfx::RRect{.rect = rect, .radii = gfx::Radii::uniform(radius)};
  };
  const gfx::Rect inside = frame.inset_by_copy(line_width, line_width);
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  // the outer line has the color of the title above
  const gfx::Color line =
      context.palette.get(is_focus() ? ColorRole::window_border
                                     : ColorRole::window_inactive_border);
  gfx::Paint outer{.color = line};
  if (has_title_bar()) {
    constexpr float title_line = 0.545F;
    outer = gradient({frame.x0, frame.y0, frame.x1, 0},
                     is_focus() ? shade(theme.title, title_line)
                                : shade(theme.paper, factor::button_line),
                     line);
  }
  canvas.fill_rrect(round(frame, frame_radius), outer);
  if (has_area(inside)) {
    canvas.clip_rrect(round(inside, frame_radius - line_width));
    // light at the left, darker at the right and below
    constexpr float edge_shade = 0.88F;
    fill(canvas, inside, theme.paper);
    gfx::Rect edge = inside;
    draw_lines(canvas, edge, shade(theme.paper, edge_shade),
               BorderFlags(Border::right) | Border::bottom);
    draw_lines(canvas, edge, gleam(theme, 1),
               has_title_bar() ? BorderFlags(Border::left)
                               : BorderFlags(Border::left) | Border::top);
    if (has_title_bar()) {
      draw_bar(context, {inside.x0, inside.y0, inside.x1, 0});
      for (const Region button : buttons) {
        draw_button(context, button);
      }
    }
  }
  canvas.restore();
}

void HumanWindowDecorator::draw_bar(DrawContext& context,
                                    const gfx::Rect& bar) const {
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  if (is_focus()) {
    constexpr std::array<float, 4> factors{1.3F, 1.02F, 0.97F, 1.07F};
    const gfx::Rect lit = inset_sides(bar, line_width, Border::bottom);
    fill(canvas, bar, glossy(lit, gloss_of(theme.title, factors)));
    // a light edge, and two darker lines at the end
    constexpr float light = 0.35F;
    constexpr float last = 0.97F;
    constexpr float line = 0.7F;
    gfx::Rect edge = bar;
    draw_lines(canvas, edge, shade(theme.title, line), Border::bottom);
    draw_lines(canvas, edge, shade(theme.title, last), Border::bottom);
    edge = bar;
    edge.y1 -= 2 * line_width;
    draw_lines(canvas, edge, hex(0xFFFFFF, light),
               BorderFlags(Border::left) | Border::top);
  } else {
    constexpr std::array<float, 4> factors{1.05F, 1, 0.99F, 1};
    fill(canvas, bar, glossy(bar, gloss_of(theme.paper, factors)));
    gfx::Rect edge = bar;
    draw_lines(canvas, edge, gleam(theme, 1),
               BorderFlags(Border::left) | Border::top);
  }
  draw_title(context, {bar.x0, bar.y0, buttons_left(), bar.y1 - line_width});
}

float HumanWindowDecorator::buttons_left() const {
  float left = frame_rect().x1 - line_width;
  for (const Region region : buttons) {
    if (const gfx::Rect button = button_rect(region); has_area(button)) {
      left = std::min(left, button.x0);
    }
  }
  return left;
}

void HumanWindowDecorator::draw_button(DrawContext& context,
                                       Region button) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const bool held = is_pressed(button);
  const bool hot = hover() == button;
  // the tones of the title bar, or of the window without the focus
  using Factors = std::array<float, 4>;
  Factors factors = is_focus() ? Factors{1.35F, 0.95F, 0.9F, 0.95F}
                               : Factors{1.1F, 1, 0.98F, 1};
  if (held) {
    factors = is_focus() ? Factors{1.15F, 0.75F, 0.7F, 0.75F}
                         : Factors{0.76F, 0.75F, 0.73F, 0.75F};
  } else if (hot) {
    factors = is_focus() ? Factors{1.45F, 1.05F, 0.95F, 1.05F}
                         : Factors{1.3F, 1.1F, 1.05F, 1.1F};
  }
  const gfx::Rect inside = area.inset_by_copy(line_width, line_width);
  fill(canvas, inside,
       glossy(inside,
              gloss_of(is_focus() ? theme.title : theme.paper, factors)));
  // the bar shows through the line, which is as dark everywhere
  constexpr float rim = 0.46F;
  constexpr float light = 0.42F;
  draw_rail(canvas, area, shadow(rim));
  gfx::Rect edge = inside;
  draw_lines(canvas, edge,
             is_focus() ? hex(0xFFFFFF, light) : gleam(theme, light));
  const gfx::Color sign = context.palette.get(
      is_focus() ? ColorRole::window_text : ColorRole::window_inactive_text);
  if (is_focus() && is_light(sign)) {
    // a dark line around it; the parts of a sign overlap, so that it is opaque
    constexpr float around = 0.43F;
    draw_symbol(canvas, area, button, mix(theme.title, hex(0x000000), around),
                line_width);
  }
  draw_symbol(canvas, area, button, sign, 0);
}

void HumanWindowDecorator::draw_title(DrawContext& context,
                                      const gfx::Rect& bar) const {
  constexpr float room = 6;
  const gfx::Rect area = bar.inset_by_copy(room, 0);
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
  const text::ShapedText written = system.shape(shown, role);
  const auto draw = [&](float right, float down, const gfx::Color& color) {
    written.draw(canvas,
                 {std::round(left) + right, std::round(baseline) + down},
                 {.color = color});
  };
  if (is_focus() && is_light(context.palette.get(ColorRole::window_text))) {
    // three shadows, the darkest beside the text
    const gfx::Color title_color = context.palette.get(ColorRole::window_tab);
    draw(1, 2, shade(title_color, 0.75F));
    draw(2, 2, shade(title_color, 0.7F));
    draw(1, 1, shade(title_color, 0.4F));
  }
  draw(0, 0,
       context.palette.get(is_focus() ? ColorRole::window_text
                                      : ColorRole::window_inactive_text));
  canvas.restore();
}

}  // namespace humanlook::details
