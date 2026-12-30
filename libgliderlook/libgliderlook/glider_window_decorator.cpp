// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgliderlook/private/glider_window_decorator.hpp>

#include <libgliderlook/private/glider_colors.hpp>
#include <libgliderlook/private/glider_control_look.hpp>
#include <libgliderlook/private/glider_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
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

namespace gliderlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/glider-look.md, "Window frame".
// The border at the sides, below and above a window without a title bar
constexpr float frame_width = 5;
constexpr float title_height = 21;
// how much of the border resizes above
constexpr float resize_top = 3;

// The buttons: below the rows that resize, up to the content's end
constexpr float button_size = 15;
constexpr float button_step = 17;
constexpr float least_title = 30;

// The title: its distance from the end of the bar and from the buttons, and how
// far its last shadow reaches
constexpr float title_room = 4;
constexpr float shadow_reach = 2;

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

// The signs of the buttons, as measured
constexpr auto close_rows = std::to_array<std::string_view>(
    {"##.....##", "###...###", ".###.###.", "..#####..", "...###...",
     "..#####..", ".###.###.", "###...###", "##.....##"});
constexpr auto zoom_rows = std::to_array<std::string_view>(
    {"#########", "#########", "#.......#", "#.......#", "#.......#",
     "#.......#", "#.......#", "#.......#", "#########"});
constexpr auto minimize_rows = std::to_array<std::string_view>(
    {".........", ".........", ".........", ".........", ".........",
     ".........", "#########", "#########", "#########"});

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

// What \a rect is filled with from its top down.
gfx::Paint downwards(const gfx::Rect& rect, const gfx::Color& upper,
                     const gfx::Color& lower) {
  return {.gradient =
              gfx::LinearGradient{.p0 = {rect.x0, rect.y0},
                                  .p1 = {rect.x0, rect.y1},
                                  .stops = {{{.offset = 0, .color = upper},
                                             {.offset = 1, .color = lower}}},
                                  .count = 2}};
}

}  // namespace

GliderWindowDecorator::GliderWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool GliderWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool GliderWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool GliderWindowDecorator::is_enabled(Region button) const {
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

float GliderWindowDecorator::buttons_width() const {
  return button_step *
         static_cast<float>(std::ranges::count_if(
             buttons, [this](Region button) { return is_enabled(button); }));
}

float GliderWindowDecorator::bar_width() const {
  return std::max(content_size().w, buttons_width() + least_title);
}

gfx::Rect GliderWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_height : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect GliderWindowDecorator::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> GliderWindowDecorator::footprint() const {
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

gfx::Rect GliderWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the frame, which resizes, and the content
  return {0, resize_top - title_height, bar_width(), 0};
}

gfx::Rect GliderWindowDecorator::button_rect(Region button) const {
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
  const float right = bar_width() - (static_cast<float>(place) * button_step);
  const float top = resize_top - title_height;
  return {right - button_size, top, right, top + button_size};
}

gfx::Rect GliderWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
GliderWindowDecorator::resize_areas() const {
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

Region GliderWindowDecorator::region_at(gfx::Point where) const {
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

void GliderWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void GliderWindowDecorator::draw(DrawContext& context) {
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
  if (is_focus()) {
    draw_focused_edge(context);
  } else {
    draw_plain_edge(context);
  }
  if (has_title_bar()) {
    draw_title_bar(context);
  }
  canvas.restore();
}

void GliderWindowDecorator::draw_focused_edge(DrawContext& context) const {
  gfx::Canvas& canvas = context.canvas;
  const FrameColors colors = frame_colors(theme_of(context.palette));
  gfx::Rect inside = frame_rect();
  draw_lines(canvas, inside, context.palette.get(ColorRole::window_border));
  // as measured, the title bar goes on behind the line above the content, and
  // the sides get lighter over the next 32 rows, whatever is there
  constexpr float bar_rows = 19;
  constexpr float bar_gradient = 21;
  constexpr float side_gradient = 32;
  fill(canvas, inside, colors.side);
  if (has_title_bar()) {
    const float top = inside.y0 + line_width;
    canvas.fill_rect({inside.x0, top, inside.x1, top + bar_rows},
                     downwards({inside.x0, top, inside.x1, top + bar_gradient},
                               colors.upper, colors.lower));
    const gfx::Rect sides{inside.x0, 0, inside.x1,
                          std::min(side_gradient, inside.y1)};
    if (has_area(sides)) {
      canvas.fill_rect(sides, downwards({sides.x0, 0, sides.x1, side_gradient},
                                        colors.lower, colors.side));
    }
  }
  gfx::Rect edge = inside;
  draw_lines(canvas, edge, colors.shade,
             BorderFlags(Border::right) | Border::bottom);
  edge = inside;
  draw_lines(canvas, edge, colors.light,
             BorderFlags(Border::left) | Border::top);

  // the line around the content, with softer corners
  const gfx::Rect frame = frame_rect();
  constexpr float reach = frame_width - line_width;
  const gfx::Rect line{frame.x0 + reach, -line_width, frame.x1 - reach,
                       frame.y1 - reach};
  if (!has_area(line)) {
    return;
  }
  gfx::Rect content = line;
  draw_lines(canvas, content, black);
  const auto corner = [&canvas](float x, float y, const gfx::Color& color) {
    fill(canvas, {x, y, x + line_width, y + line_width}, color);
  };
  const float right = line.x1 - line_width;
  const float bottom = line.y1 - line_width;
  corner(line.x0, line.y0, colors.corner);
  corner(right, line.y0, colors.corner);
  corner(line.x0, bottom, colors.corner_below);
  corner(right, bottom, colors.corner_below);
}

void GliderWindowDecorator::draw_plain_edge(DrawContext& context) const {
  // the color of windows between two lines
  constexpr float lighter = 1.3F;
  constexpr float darker = 0.7F;
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color paper = theme_of(context.palette).paper;
  gfx::Rect inside = frame_rect();
  draw_lines(canvas, inside,
             context.palette.get(ColorRole::window_inactive_border));
  fill(canvas, inside, paper);
  gfx::Rect edge = inside;
  draw_lines(canvas, edge, shade(paper, darker),
             BorderFlags(Border::right) | Border::bottom);
  edge = inside;
  draw_lines(canvas, edge, shade(paper, lighter),
             BorderFlags(Border::left) | Border::top);
}

void GliderWindowDecorator::draw_title_bar(DrawContext& context) const {
  for (const Region button : buttons) {
    draw_button(context, button);
  }
  const gfx::Rect frame = frame_rect();
  const float right = bar_width() - buttons_width() - title_room;
  draw_title(context,
             {title_room, frame.y0 + (2 * line_width), right, -line_width});
}

void GliderWindowDecorator::draw_button(DrawContext& context,
                                        Region button) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  State state = hover() == button ? State::hover : State::rest;
  if (is_pressed(button)) {
    state = State::pressed;
  }
  draw_face(context.canvas, area, button_face(theme, state));
  draw_sign(context.canvas, area, sign_of(button), sign_color(theme, button),
            1);
}

gfx::Color GliderWindowDecorator::sign_color(const Theme& theme,
                                             Region button) const {
  // mixtures of the original
  constexpr float focused = 0.25F;
  constexpr float pale = 0.35F;
  constexpr float pale_minimize = 0.65F;
  if (is_focus()) {
    return mix(theme.ink, theme.paper, focused);
  }
  return button == Region::minimize_button
             ? mix(theme.ink, theme.paper, pale_minimize)
             : mix(theme.gray, theme.paper, pale);
}

void GliderWindowDecorator::draw_title(DrawContext& context,
                                       const gfx::Rect& area) const {
  if (!has_area(area) || title().empty()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
  const float most = area.width() - shadow_reach;
  if (most <= 0) {
    return;
  }
  const std::string shown =
      system.string_width(title(), role) <= most
          ? title()
          : system.truncate(title(), most, text::TruncationMode::end, role);
  const text::ShapedText text = system.shape(shown, role);
  const text::FontHeight height = system.height(role);
  const float left =
      area.x0 + std::max(0.0F, std::floor((area.width() - text.advance) / 2));
  const float baseline = std::round(((area.y0 + area.y1) / 2) +
                                    ((height.ascent - height.descent) / 2));
  canvas.save();
  canvas.clip_rect(area);
  if (is_focus()) {
    // three copies, the last of which is the darkest
    struct Shadow {
      float factor = 1;
      gfx::Point by{};
    };
    const gfx::Color accent = theme_of(context.palette).accent;
    for (const Shadow& shadow : {Shadow{.factor = 0.75F, .by = {1, 2}},
                                 Shadow{.factor = 0.7F, .by = {2, 2}},
                                 Shadow{.factor = 0.4F, .by = {1, 1}}}) {
      text.draw(canvas, {left + shadow.by.x, baseline + shadow.by.y},
                {.color = shade(accent, shadow.factor)});
    }
  }
  text.draw(canvas, {left, baseline},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace gliderlook::details
