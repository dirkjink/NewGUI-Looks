// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libctwmlook/private/ctwm_window_decorator.hpp>

#include <libctwmlook/private/ctwm_colors.hpp>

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
#include <string>
#include <utility>
#include <vector>

namespace ctwmlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/ctwm-look.md, "Window frame".
// The edge around the window, of light and dark lines only
constexpr float frame_width = 3;
constexpr float line = 1;
// The title: a line of its font and four pixels
constexpr float title_height = 22;
constexpr float title_bar_height = frame_width + title_height;
constexpr float button_size = title_height;
// How far a corner of the edge, which resizes in two directions, reaches: as
// far as the button beside it
constexpr float corner_length = title_bar_height;

// The buttons at the right, from there
constexpr std::array right_buttons{Region::close_button, Region::zoom_button};
constexpr std::array buttons{Region::minimize_button, Region::close_button,
                             Region::zoom_button};

constexpr float title_margin = 3;

bool has_area(const gfx::Rect& rect) {
  return std::isfinite(rect.x0) && std::isfinite(rect.y0) &&
         std::isfinite(rect.x1) && std::isfinite(rect.y1) &&
         rect.x1 > rect.x0 && rect.y1 > rect.y0;
}

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, {.color = color});
  }
}

// How far the corners of \a frame reach along its edges: at most half of them.
float corner_length_of(const gfx::Rect& frame) {
  return std::max(frame_width, std::min({corner_length, frame.width() / 2,
                                         frame.height() / 2}));
}

// Draws a raised part of the title bar, or one that is pressed in.
void draw_part(gfx::Canvas& canvas, const gfx::Rect& rect,
               bool is_sunken = false) {
  const Shades shades = shades_of(title_surface);
  const gfx::Color above = is_sunken ? shades.dark : shades.light;
  const gfx::Color below = is_sunken ? shades.light : shades.dark;
  fill(canvas, rect, title_surface);
  fill(canvas, {rect.x0, rect.y0, rect.x1, rect.y0 + line}, above);
  fill(canvas, {rect.x0, rect.y0, rect.x0 + line, rect.y1}, above);
  fill(canvas, {rect.x0, rect.y1 - line, rect.x1, rect.y1}, below);
  fill(canvas, {rect.x1 - line, rect.y0, rect.x1, rect.y1}, below);
}

// A square of \a size in the middle of \a area.
gfx::Rect centered(const gfx::Rect& area, float size) {
  const float x = area.x0 + ((area.width() - size) / 2);
  const float y = area.y0 + ((area.height() - size) / 2);
  return {x, y, x + size, y + size};
}

// The sign of the window's menu: a small raised triangle.
void draw_menu_sign(gfx::Canvas& canvas, const gfx::Rect& area) {
  const Shades shades = shades_of(title_surface);
  const gfx::Rect box = centered(area, 6);
  const std::array upper{gfx::Point{box.x0, box.y0}, gfx::Point{box.x1, box.y0},
                         gfx::Point{box.x0, box.y1}};
  const std::array lower{gfx::Point{box.x1, box.y0}, gfx::Point{box.x1, box.y1},
                         gfx::Point{box.x0, box.y1}};
  canvas.fill_convex_polygon(upper, {.color = shades.light});
  canvas.fill_convex_polygon(lower, {.color = shades.dark});
}

// The sign of growing: a small raised square in a large one.
void draw_size_sign(gfx::Canvas& canvas, const gfx::Rect& area) {
  const Shades shades = shades_of(title_surface);
  const gfx::Rect box = centered(area, 14);
  for (const float size : {box.width(), 8.0F}) {
    const gfx::Rect square{box.x0, box.y1 - size, box.x0 + size, box.y1};
    fill(canvas, {square.x0, square.y0, square.x1, square.y0 + line},
         shades.light);
    fill(canvas, {square.x0, square.y0, square.x0 + line, square.y1},
         shades.light);
    fill(canvas, {square.x1 - (2 * line), square.y0, square.x1, square.y1},
         shades.dark);
    fill(canvas, {square.x0, square.y1 - line, square.x1, square.y1},
         shades.dark);
  }
}

// The sign to close: a raised cross.
void draw_close_sign(gfx::Canvas& canvas, const gfx::Rect& area) {
  const Shades shades = shades_of(title_surface);
  const gfx::Rect box = centered(area, 11);
  for (const auto& [shift, color] :
       {std::pair{-line, shades.light}, std::pair{0.0F, shades.dark}}) {
    const std::array strokes{std::array{gfx::Point{box.x0 + shift, box.y0},
                                        gfx::Point{box.x1 + shift, box.y1}},
                             std::array{gfx::Point{box.x1 + shift, box.y0},
                                        gfx::Point{box.x0 + shift, box.y1}}};
    for (const auto& stroke : strokes) {
      canvas.stroke_polyline(stroke, false,
                             {.color = color, .stroke_width = 1.5F});
    }
  }
}

}  // namespace

CtwmWindowDecorator::CtwmWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool CtwmWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool CtwmWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool CtwmWindowDecorator::is_enabled(Region button) const {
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

int CtwmWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float CtwmWindowDecorator::bar_width() const {
  return std::max(content_size().w,
                  static_cast<float>(button_count()) * button_size);
}

gfx::Rect CtwmWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect CtwmWindowDecorator::bounds() const {
  // ctwm's windows have no shadow
  return frame_rect();
}

std::vector<gfx::Rect> CtwmWindowDecorator::footprint() const {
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

gfx::Rect CtwmWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // the frame above it resizes the window
  return {0, -title_height, bar_width(), 0};
}

gfx::Rect CtwmWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // that of the window's menu, which minimizes, at the left, the others from
  // the right, without gaps for the ones the window does without
  float x = 0;
  if (button != Region::minimize_button) {
    x = bar_width() - button_size;
    for (const Region other : right_buttons) {
      if (other == button) {
        break;
      }
      if (is_enabled(other)) {
        x -= button_size;
      }
    }
  }
  return {x, -title_height, x + button_size, 0};
}

gfx::Rect CtwmWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
CtwmWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame itself: strips along the edges, and corners of two arms each
  const gfx::Rect frame = frame_rect();
  const float corner = corner_length_of(frame);
  const float left = frame.x0 + frame_width;
  const float right = frame.x1 - frame_width;
  const float top = frame.y0 + frame_width;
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

Region CtwmWindowDecorator::region_at(gfx::Point where) const {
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

void CtwmWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

Shades CtwmWindowDecorator::edge_shades(const Palette& palette) const {
  return shades_of(palette.get(is_focus() ? ColorRole::window_border
                                          : ColorRole::window_inactive_border));
}

void CtwmWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = edge_shades(palette);
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  // dark, with the light lines on it
  fill(canvas, frame, shades.dark);
  if (is_resizable()) {
    draw_parts(canvas, shades, corner_length_of(frame));
  } else {
    draw_ring(canvas, shades);
  }
  // a title bar wider than its content: the window goes on below it
  fill(canvas, {0, 0, frame.x1 - frame_width, frame.y1 - frame_width},
       palette.get(ColorRole::panel_background));
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }
  draw_title(context);
  for (const Region button : buttons) {
    draw_button(context, button);
  }
}

void CtwmWindowDecorator::draw_parts(gfx::Canvas& canvas, const Shades& shades,
                                     float corner) const {
  const auto [x0, y0, x1, y1] = frame_rect();
  // the edge at the right and below
  const float right = x1 - frame_width;
  const float below = y1 - frame_width;
  // where the corners end
  const float from_x = x0 + corner;
  const float to_x = x1 - corner;
  const float from_y = y0 + corner;
  const float to_y = y1 - corner;
  const std::array lights{
      // the edges between the corners: a line, and a second pixel at its start
      gfx::Rect{from_x, y0, to_x - 1, y0 + 1},
      gfx::Rect{from_x, y0 + 1, from_x + 1, y0 + 2},
      gfx::Rect{from_x, below, to_x - 1, below + 1},
      gfx::Rect{from_x, below + 1, from_x + 1, below + 2},
      gfx::Rect{x0, from_y, x0 + 1, to_y - 1},
      gfx::Rect{x0 + 1, from_y, x0 + 2, from_y + 1},
      gfx::Rect{right, from_y, right + 1, to_y - 1},
      gfx::Rect{right + 1, from_y, right + 2, from_y + 1},
      // the corner at the left above
      gfx::Rect{x0, y0, from_x - 1, y0 + 1},
      gfx::Rect{x0, y0, x0 + 1, from_y - 1},
      // at the right above: its right arm has two light lines
      gfx::Rect{to_x, y0, x1 - 1, y0 + 1},
      gfx::Rect{right + 1, y0, right + 2, from_y - 2},
      gfx::Rect{right, y0 + 2, right + 1, from_y - 2},
      // at the left below: the lower arm has them
      gfx::Rect{x0, to_y, x0 + 1, y1 - 1},
      gfx::Rect{x0, below + 1, from_x - 2, below + 2},
      gfx::Rect{x0 + 2, below, from_x - 2, below + 1},
      // at the right below: both have them
      gfx::Rect{right + 1, to_y, right + 2, y1 - 1},
      gfx::Rect{right, to_y + 1, right + 1, y1 - 1},
      gfx::Rect{to_x, below + 1, x1 - 1, below + 2},
      gfx::Rect{to_x + 1, below, x1 - 1, below + 1}};
  for (const gfx::Rect& light : lights) {
    fill(canvas, light, shades.light);
  }
}

void CtwmWindowDecorator::draw_ring(gfx::Canvas& canvas,
                                    const Shades& shades) const {
  const auto [x0, y0, x1, y1] = frame_rect();
  const float right = x1 - frame_width;
  const float below = y1 - frame_width;
  const std::array lights{gfx::Rect{x0, y0, x1 - 1, y0 + 1},
                          gfx::Rect{x0, y0, x0 + 1, y1 - 1},
                          gfx::Rect{right, y0 + 2, right + 1, below + 1},
                          gfx::Rect{x0 + 2, below, right + 1, below + 1}};
  for (const gfx::Rect& light : lights) {
    fill(canvas, light, shades.light);
  }
}

void CtwmWindowDecorator::draw_button(DrawContext& context,
                                      Region button) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  draw_part(canvas, area, is_pressed(button));
  if (button == Region::minimize_button) {
    draw_menu_sign(canvas, area);
  } else if (button == Region::zoom_button) {
    draw_size_sign(canvas, area);
  } else {
    draw_close_sign(canvas, area);
  }
}

void CtwmWindowDecorator::draw_title(DrawContext& context) const {
  // between the buttons, a surface of its own
  gfx::Rect area = title_bar_rect();
  area.x0 = std::max(area.x0, button_rect(Region::minimize_button).x1);
  for (const Region button : right_buttons) {
    if (is_enabled(button)) {
      area.x1 = std::min(area.x1, button_rect(button).x0);
    }
  }
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  draw_part(canvas, area);
  const float room = area.width() - (2 * title_margin);
  if (title().empty() || !(room > 0)) {
    return;
  }
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::bold;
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
      .draw(canvas, {area.x0 + title_margin, std::round(baseline)},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace ctwmlook::details
