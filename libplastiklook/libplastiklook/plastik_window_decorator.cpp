// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplastiklook/private/plastik_window_decorator.hpp>

#include <libplastiklook/private/plastik_colors.hpp>
#include <libplastiklook/private/plastik_control_look.hpp>
#include <libplastiklook/private/plastik_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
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
#include <ranges>
#include <string>
#include <vector>

namespace plastiklook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/plastik-look.md, "Window frame".
// The frame: a dark line, a light or darker one, the color of the title bar,
// and a line around the content.
constexpr float frame_width = 4;
constexpr float dark_line = 0.5F;
constexpr float light_part = 0.2F;
// How dark the line at the right and below is.
float shade_line(bool focus) { return focus ? 0.8F : 0.84F; }
constexpr float inner_line = 0.905F;
// The title bar with its lines, and its buttons
constexpr float caption_height = 27;
constexpr float caption_radius = 3;
constexpr float button_size = 21;
constexpr float button_gap = 1;
constexpr float button_top = 4;
constexpr float button_right = 2;
// How much of the title bar's upper edge resizes
constexpr float resize_top = 3;
// The room beside the title
constexpr float title_room = 5;
// How far from the content outwards one can take hold of a window to resize it,
// and how far along the frame from a corner
constexpr float resize_width = 4;
constexpr float resize_corner = 16;

// from left to right
constexpr std::array buttons{Region::minimize_button, Region::zoom_button,
                             Region::close_button};

// The sign of a button in \a cell, 21 x 21: a cross (close), a line (minimize)
// or a window (maximize).
void draw_sign(gfx::Canvas& canvas, const gfx::Rect& cell, Region button,
               const gfx::Color& color) {
  const auto draw = [&](const gfx::Rect& part) {
    fill(canvas, part.offset_by_copy(cell.x0, cell.y0), color);
  };
  if (button == Region::minimize_button) {
    draw({6, 13, 15, 15});
    return;
  }
  if (button == Region::zoom_button) {
    draw({6, 6, 15, 8});
    draw({6, 8, 7, 14});
    draw({14, 8, 15, 14});
    draw({6, 14, 15, 15});
    return;
  }
  // the upper left part of the cross, row by row; the others mirror it
  constexpr auto rows =
      std::to_array<gfx::Rect>({{6, 6, 8, 7}, {6, 7, 9, 8}, {7, 8, 10, 9}});
  for (const gfx::Rect& row : rows) {
    draw(row);
    draw({button_size - row.x1, row.y0, button_size - row.x0, row.y1});
    draw({row.x0, button_size - row.y1, row.x1, button_size - row.y0});
    draw({button_size - row.x1, button_size - row.y1, button_size - row.x0,
          button_size - row.y0});
  }
  draw({8, 9, 13, 10});
  draw({9, 10, 12, 11});
  draw({8, 11, 13, 12});
}

// The color of the title bar and the frame.
gfx::Color frame_color(const Palette& palette, bool focus) {
  return palette.get(focus ? ColorRole::window_tab
                           : ColorRole::window_inactive_tab);
}

// The surface of the title bar or a button in \a rect: dark at first, then
// lighter downwards.
gfx::Paint caption_paint(const gfx::Rect& rect, const gfx::Color& color,
                         float light) {
  constexpr float start = 0.887F;
  const auto tone = [&](float factor) {
    return over(hex(0xFFFFFF, light), times(color, factor));
  };
  return {.gradient = gfx::LinearGradient{
              .p0 = {rect.x0, rect.y0},
              .p1 = {rect.x0, rect.y1},
              .stops = {{{.offset = 0, .color = tone(start)},
                         {.offset = 1, .color = tone(1)}}},
              .count = 2}};
}

}  // namespace

PlastikWindowDecorator::PlastikWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool PlastikWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool PlastikWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool PlastikWindowDecorator::is_shown(Region button) const {
  if (!has_title_bar()) {
    return false;
  }
  const bool small = window_look() == WindowLook::floating;
  switch (button) {
    case Region::close_button:
      return is_closable();
    case Region::minimize_button:
      return !small && is_minimizable();
    case Region::zoom_button:
      return !small && is_zoomable();
    default:
      return false;
  }
}

float PlastikWindowDecorator::bar_width() const {
  const auto shown = std::ranges::count_if(
      buttons, [this](Region button) { return is_shown(button); });
  return std::max(
      content_size().w,
      (static_cast<float>(shown) * (button_size + button_gap)) + button_right);
}

float PlastikWindowDecorator::edge() const {
  return window_look() == WindowLook::bordered ? line_width : frame_width;
}

gfx::Rect PlastikWindowDecorator::box_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float side = edge();
  const float top = has_title_bar() ? caption_height : side;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-side, -top, width + side, size.h + side};
}

gfx::Rect PlastikWindowDecorator::bounds() const {
  gfx::Rect bounds = box_rect();
  if (!has_border()) {
    return bounds;
  }
  if (is_resizable()) {
    // where one takes hold of a thin line, there is room outside it
    const float outside = resize_width - edge();
    bounds = bounds.inset_by_copy(-outside, -outside);
  }
  return bounds;
}

std::vector<gfx::Rect> PlastikWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = box_rect();
  const float bottom = std::max(0.0F, content_size().h);
  std::vector<gfx::Rect> footprint{
      {frame.x0, frame.y0, frame.x1, 0},
      {frame.x0, 0, 0, bottom},
      {std::max(0.0F, content_size().w), 0, frame.x1, bottom},
      {frame.x0, bottom, frame.x1, frame.y1}};
  for (const ResizeArea& area : resize_areas()) {
    footprint.push_back(area.rect);
  }
  return footprint;
}

gfx::Rect PlastikWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // its upper rows and its ends resize the window like the frame
  return {0, resize_top - caption_height, bar_width(), 0};
}

gfx::Rect PlastikWindowDecorator::bar_rect() const {
  const gfx::Rect frame = box_rect();
  return {frame.x0, frame.y0, frame.x1, 0};
}

gfx::Rect PlastikWindowDecorator::button_rect(Region button) const {
  if (!is_shown(button)) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect bar = bar_rect();
  float right = bar.x1 - edge() - button_right;
  // those further to the right come first
  for (const Region other : std::views::reverse(buttons)) {
    if (other == button) {
      break;
    }
    if (is_shown(other)) {
      right -= button_size + button_gap;
    }
  }
  const float top = bar.y0 + button_top;
  return {right - button_size, top, right, top + button_size};
}

gfx::Rect PlastikWindowDecorator::caption_rect() const {
  gfx::Rect area = bar_rect();
  for (const Region button : buttons) {
    if (is_shown(button)) {
      area.x1 = std::min(area.x1, button_rect(button).x0);
    }
  }
  return area;
}

gfx::Rect PlastikWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // the corner of the frame; resize_areas() has what is beside it
  const gfx::Rect outside = bounds();
  const gfx::Rect frame = box_rect();
  return {frame.x1 - edge(), frame.y1 - edge(), outside.x1, outside.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
PlastikWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame, whose ends resize by the corner
  const gfx::Rect frame = box_rect();
  const gfx::Rect outside = bounds();
  const float corner = std::max(
      0.0F, std::min({resize_corner, frame.width() / 3, frame.height() / 3}));
  const float left = frame.x0 + edge();
  const float right = frame.x1 - edge();
  const float top = frame.y0 + (has_title_bar() ? resize_top : edge());
  const float bottom = frame.y1 - edge();
  const float from_x = frame.x0 + corner;
  const float to_x = frame.x1 - corner;
  const float from_y = frame.y0 + corner;
  const float to_y = frame.y1 - corner;
  return {
      {.rect = {outside.x0, from_y, left, to_y}, .region = Region::left_border},
      {.rect = {right, from_y, outside.x1, to_y},
       .region = Region::right_border},
      {.rect = {from_x, outside.y0, to_x, top}, .region = Region::top_border},
      {.rect = {from_x, bottom, to_x, outside.y1},
       .region = Region::bottom_border},
      {.rect = {outside.x0, outside.y0, from_x, top},
       .region = Region::left_top_corner},
      {.rect = {outside.x0, top, left, from_y},
       .region = Region::left_top_corner},
      {.rect = {to_x, outside.y0, outside.x1, top},
       .region = Region::right_top_corner},
      {.rect = {right, top, outside.x1, from_y},
       .region = Region::right_top_corner},
      {.rect = {outside.x0, bottom, from_x, outside.y1},
       .region = Region::left_bottom_corner},
      {.rect = {outside.x0, to_y, left, bottom},
       .region = Region::left_bottom_corner},
      {.rect = {to_x, bottom, outside.x1, outside.y1},
       .region = Region::right_bottom_corner},
      {.rect = {right, to_y, outside.x1, bottom},
       .region = Region::right_bottom_corner}};
}

Region PlastikWindowDecorator::region_at(gfx::Point where) const {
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

void PlastikWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void PlastikWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = box_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  // the window's color where the content is narrower than the buttons, too
  gfx::Rect inside = frame;
  if (has_title_bar()) {
    inside.y0 = 0;
  }
  const gfx::Color color = frame_color(context.palette, is_focus());
  const BorderFlags borders =
      has_title_bar()
          ? BorderFlags(Border::left) | Border::right | Border::bottom
          : ngui::look::all_borders;
  fill(canvas, inside, theme_of(context.palette).panel);
  draw_lines(canvas, inside, bar_line(context.palette), borders);
  if (edge() == frame_width && has_area(inside)) {
    draw_inner_lines(canvas, inside, over(hex(0xFFFFFF, light_part), color),
                     times(color, shade_line(is_focus())), borders);
    draw_lines(canvas, inside, color, borders);
    draw_lines(canvas, inside, times(color, inner_line), borders);
  }
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }
  draw_bar(context);
  draw_caption(context);
  for (const Region button : buttons) {
    draw_button(context, button);
  }
}

gfx::Color PlastikWindowDecorator::bar_line(const Palette& palette) const {
  return palette.get(is_focus() ? ColorRole::window_border
                                : ColorRole::window_inactive_border);
}

gfx::Color PlastikWindowDecorator::bar_text(const Palette& palette) const {
  return palette.get(is_focus() ? ColorRole::window_text
                                : ColorRole::window_inactive_text);
}

void PlastikWindowDecorator::draw_bar(DrawContext& context) const {
  const gfx::Color color = frame_color(context.palette, is_focus());
  gfx::Canvas& canvas = context.canvas;
  gfx::Rect bar = bar_rect();
  // the two upper corners are round
  const auto radii = [](float radius) {
    return gfx::Radii{.tl = radius, .tr = radius, .br = 0, .bl = 0};
  };
  fill_round(canvas, bar, radii(caption_radius),
             {.color = bar_line(context.palette)});
  // inside the line a light one, and at the right a darker one
  bar = {bar.x0 + line_width, bar.y0 + line_width, bar.x1 - line_width, bar.y1};
  fill_round(canvas, bar, radii(caption_radius - line_width),
             {.color = over(hex(0xFFFFFF, light_part), color)});
  fill(canvas, {bar.x1 - line_width, bar.y0 + line_width, bar.x1, bar.y1},
       times(color, shade_line(is_focus())));
  bar = {bar.x0 + line_width, bar.y0 + line_width, bar.x1 - line_width, bar.y1};
  // lighter rows above, and the line around the content below
  gfx::Rect row{bar.x0, bar.y0, bar.x1, bar.y0 + line_width};
  for (const float factor : {1.03F, 0.98F, 0.93F}) {
    fill(canvas, row, times(color, factor));
    row = row.offset_by_copy(0, line_width);
  }
  const gfx::Rect surface{bar.x0, row.y0, bar.x1, bar.y1};
  fill(canvas, surface, caption_paint(surface, color, 0));
  row = {0, bar.y1 - line_width, bar_width(), bar.y1};
  fill(canvas, row, times(color, inner_line));
}

void PlastikWindowDecorator::draw_button(DrawContext& context,
                                         Region button) const {
  const gfx::Rect cell = button_rect(button);
  if (!has_area(cell)) {
    return;
  }
  constexpr float light = 0.18F;
  constexpr float line = 0.8F;
  constexpr float shadow = 0.33F;
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color color = frame_color(context.palette, is_focus());
  gfx::Rect box = cell;
  // a pressed one is as much darker as the others are lighter
  draw_box(canvas, box, times(color, line),
           is_pressed(button) ? caption_paint(cell, times(color, 1 - light), 0)
                              : caption_paint(cell, color, light),
           ngui::look::all_borders, line_width);
  draw_sign(canvas, cell.offset_by_copy(line_width, line_width), button,
            hex(0x000000, shadow));
  draw_sign(canvas, cell, button, bar_text(context.palette));
}

void PlastikWindowDecorator::draw_caption(DrawContext& context) const {
  const gfx::Rect area =
      caption_rect().inset_by_copy(edge() + title_room, line_width);
  if (!has_area(area) || title().empty()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::bold;
  const std::string shown =
      system.string_width(title(), role) <= area.width()
          ? title()
          : system.truncate(title(), area.width(), text::TruncationMode::end,
                            role);
  const text::FontHeight height = system.height(role);
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  // at the left, with a shadow
  constexpr float shadow = 0.3F;
  const gfx::Point where{area.x0, std::round(baseline)};
  canvas.save();
  canvas.clip_rect(area);
  const text::ShapedText line = system.shape(shown, role);
  line.draw(canvas, {where.x + line_width, where.y + line_width},
            {.color = hex(0x000000, shadow)});
  line.draw(canvas, where, {.color = bar_text(context.palette)});
  canvas.restore();
}

}  // namespace plastiklook::details
