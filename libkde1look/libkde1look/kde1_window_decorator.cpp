// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde1look/private/kde1_window_decorator.hpp>

#include <libkde1look/private/kde1_colors.hpp>
#include <libkde1look/private/kde1_control_look.hpp>
#include <libkde1look/private/kde1_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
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

namespace kde1look::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/kde1-look.md, "Window frame".
// The frame around the window, and what lies above the content with a title bar
constexpr float frame_width = 4;
constexpr float title_height = 24;
// The buttons, how far they lie from the window's upper edge, and the gap
// before the one that closes
constexpr float button_size = 20;
constexpr float button_top = 3;
constexpr float close_gap = 2;
// The title: from the frame or the buttons to its box, from the window's upper
// edge to it, its height, and from its side to the text
constexpr float box_gap = 2;
constexpr float box_top = 4;
constexpr float box_height = 18;
constexpr float title_margin = 4;
// The marked corner from which one resizes, and how far each corner reaches
constexpr float corner_size = 20;

// The signs of the buttons are embossed in the same two colors in every window
constexpr gfx::Color sign_light = hex(0xFFFFFF);
constexpr gfx::Color sign_dark = hex(0x707070);

// from the right
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// The signs, light where they are 'o' and dark where they are 'x', and where
// they begin in a button
constexpr auto minimize_sign =
    std::to_array<std::string_view>({"ooo", "o.x", "oxx"});
constexpr auto zoom_sign = std::to_array<std::string_view>(
    {"ooooooooooo", "oxxxxxxxxxx", "ox.......ox", "ox.......ox", "ox.......ox",
     "ox.......ox", "ox.......ox", "ox.......ox", "ox.......ox", "oxoooooooox",
     "oxxxxxxxxxx"});
constexpr auto close_sign = std::to_array<std::string_view>(
    {"ox........ox", "oxx......oxx", ".oxx....oxx.", "..oxx..oxx..",
     "...oxxoxx...", "....oxxx....", "....oxxx....", "...oxxoxx...",
     "..oxx..oxx..", ".oxx....oxx.", "oxx......oxx", "ox........ox"});

// Draws the sign of \a button, whose upper left corner is \a origin.
void draw_sign(gfx::Canvas& canvas, gfx::Point origin, Region button) {
  std::span<const std::string_view> rows = close_sign;
  gfx::Point inset{4, 4};
  if (button == Region::minimize_button) {
    rows = minimize_sign;
    inset = {9, 8};
  } else if (button == Region::zoom_button) {
    rows = zoom_sign;
  }
  const auto size = static_cast<float>(rows.size());
  const float x = origin.x + inset.x;
  const float y = origin.y + inset.y;
  const gfx::Rect rect{x, y, x + size, y + size};
  draw_pattern(canvas, rect, rows, 'o', sign_light);
  draw_pattern(canvas, rect, rows, 'x', sign_dark);
}

}  // namespace

Kde1WindowDecorator::Kde1WindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool Kde1WindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool Kde1WindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool Kde1WindowDecorator::is_enabled(Region button) const {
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

float Kde1WindowDecorator::buttons_width() const {
  float width = 0;
  for (const Region button : buttons) {
    if (is_enabled(button)) {
      width += button_size;
      width += button == Region::close_button ? close_gap : 0;
    }
  }
  return width;
}

float Kde1WindowDecorator::bar_width() const {
  return std::max(content_size().w, buttons_width());
}

gfx::Rect Kde1WindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_height : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect Kde1WindowDecorator::bounds() const {
  // these windows have no shadow
  return frame_rect();
}

std::vector<gfx::Rect> Kde1WindowDecorator::footprint() const {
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

gfx::Rect Kde1WindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // the frame above it resizes the window
  return {0, button_top - title_height, bar_width(), 0};
}

gfx::Rect Kde1WindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right, without gaps for the ones the window does without
  float right = bar_width();
  for (const Region other : buttons) {
    if (other == button) {
      break;
    }
    if (is_enabled(other)) {
      right -= button_size;
      right -= other == Region::close_button ? close_gap : 0;
    }
  }
  const float top = button_top - title_height;
  return {right - button_size, top, right, top + button_size};
}

gfx::Rect Kde1WindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
Kde1WindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame itself: strips along the edges, and corners of two arms each,
  // which reach as far as the marked one
  const gfx::Rect frame = frame_rect();
  const float corner =
      std::max(frame_width,
               std::min({corner_size, frame.width() / 2, frame.height() / 2}));
  const float left = frame.x0 + frame_width;
  const float right = frame.x1 - frame_width;
  const float top = frame.y0 + (has_title_bar() ? button_top : frame_width);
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

Region Kde1WindowDecorator::region_at(gfx::Point where) const {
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

void Kde1WindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void Kde1WindowDecorator::draw(DrawContext& context) {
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
  if (is_resizable()) {
    draw_corner(canvas, frame, shades);
  }
  if (has_title_bar()) {
    draw_title(context);
    for (const Region button : buttons) {
      draw_button(context, button);
    }
  }
  canvas.restore();
}

void Kde1WindowDecorator::draw_corner(gfx::Canvas& canvas,
                                      const gfx::Rect& frame,
                                      const Shades& shades) {
  constexpr float least = 2 * corner_size;
  if (frame.width() < least || frame.height() < least) {
    return;
  }
  // a groove in place of the window's edge, and one across the frame at both
  // ends
  const float x = frame.x1 - corner_size;
  const float y = frame.y1 - corner_size;
  const auto groove = [&](const gfx::Rect& upper, const gfx::Rect& lower) {
    fill(canvas, upper, shades.light);
    fill(canvas, lower, shades.shade);
  };
  groove({frame.x1 - 2, y, frame.x1 - 1, frame.y1 - 1},
         {frame.x1 - 1, y, frame.x1, frame.y1});
  groove({x, frame.y1 - 2, frame.x1 - 1, frame.y1 - 1},
         {x, frame.y1 - 1, frame.x1, frame.y1});
  groove({frame.x1 - frame_width, y, frame.x1, y + 1},
         {frame.x1 - frame_width, y + 1, frame.x1, y + 2});
  groove({x, frame.y1 - frame_width, x + 1, frame.y1},
         {x + 1, frame.y1 - frame_width, x + 2, frame.y1});
}

void Kde1WindowDecorator::draw_button(DrawContext& context,
                                      Region button) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  // an edge only below the mouse
  const Shades shades = panel_shades(context.palette);
  const bool pressed = is_pressed(button);
  gfx::Point sign{area.x0, area.y0};
  if (pressed || hover() == button) {
    gfx::Rect edge = area;
    draw_edge(context.canvas, edge, shades,
              pressed ? Edge::pressed : Edge::button);
  }
  if (pressed) {
    sign = {area.x0 + line_width, area.y0 + line_width};
  }
  draw_sign(context.canvas, sign, button);
}

void Kde1WindowDecorator::draw_title(DrawContext& context) const {
  // between the frame and the buttons
  const float top = box_top - title_height;
  gfx::Rect box{box_gap, top, bar_width() - buttons_width() - box_gap,
                top + box_height};
  if (!has_area(box) || box.width() <= 2 * title_margin) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  const gfx::Rect area = box;
  if (is_focus()) {
    // from the accent to black
    draw_edge(canvas, box, panel_shades(palette), Edge::thin_sunken);
    canvas.fill_rect(
        box, {.gradient = gfx::LinearGradient{
                  .p0 = {box.x0, box.y0},
                  .p1 = {box.x1, box.y0},
                  .stops = {{{.offset = 0,
                              .color = palette.get(ColorRole::window_tab)},
                             {.offset = 1, .color = hex(0x000000)}}},
                  .count = 2}});
  }
  if (title().empty()) {
    return;
  }
  const float room = area.width() - (2 * title_margin);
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
  canvas.clip_rect(box);
  system.shape(shown, role)
      .draw(
          canvas, {area.x0 + title_margin, std::round(baseline)},
          {.color = palette.get(is_focus() ? ColorRole::window_text
                                           : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace kde1look::details
