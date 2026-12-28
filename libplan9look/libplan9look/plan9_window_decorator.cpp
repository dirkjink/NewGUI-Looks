// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplan9look/private/plan9_window_decorator.hpp>

#include <libplan9look/private/plan9_colors.hpp>
#include <libplan9look/private/plan9_control_look.hpp>
#include <libplan9look/private/plan9_drawing.hpp>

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
#include <vector>

namespace plan9look::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/plan9-look.md, "Window frame".
// The frame around the window, as wide as rio's
constexpr float frame_width = 4;
// The title, a tag of Acme, with the line below it
constexpr float title_height = 20;
constexpr float title_line = 1;
constexpr float title_bar_height = frame_width + title_height + title_line;

// The buttons: Acme's boxes, this far from the edges of the title and from each
// other
constexpr float button_size = 14;
constexpr float button_line = 2;
constexpr float button_inset = 3;
constexpr float button_step = button_size + button_inset;

// The buttons, from the right end on
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// Before the title, and between it and a button
constexpr float title_margin = 6;

// How far a corner of the frame, which resizes in two directions, reaches along
// the edges
constexpr float corner_length = 20;

float corner_length_of(const gfx::Rect& frame) {
  return std::max(frame_width, std::min({corner_length, frame.width() / 2,
                                         frame.height() / 2}));
}

// The sign of a button in \a box, the area inside its border.
void draw_symbol(gfx::Canvas& canvas, const gfx::Rect& box, Region button,
                 const gfx::Color& color) {
  constexpr float sign_size = 6;
  constexpr float stroke = 1.5F;
  if (!has_area(box)) {
    return;
  }
  switch (button) {
    case Region::minimize_button: {
      // the lowest rows of the others
      gfx::Rect line = box_in(box, {sign_size, sign_size});
      line.y0 = line.y1 - (2 * line_width);
      fill(canvas, line, color);
      break;
    }
    case Region::zoom_button: {
      gfx::Rect square = box_in(box, {sign_size, sign_size});
      draw_lines(canvas, square, color);
      break;
    }
    default: {
      const gfx::Rect cross = box_in(box, {sign_size, sign_size});
      const auto draw = [&](gfx::Point from, gfx::Point to) {
        const auto line = std::to_array<gfx::Point>({from, to});
        canvas.stroke_polyline(line, false,
                               {.color = color, .stroke_width = stroke});
      };
      draw({cross.x0, cross.y0}, {cross.x1, cross.y1});
      draw({cross.x0, cross.y1}, {cross.x1, cross.y0});
      break;
    }
  }
}

}  // namespace

Plan9WindowDecorator::Plan9WindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool Plan9WindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool Plan9WindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool Plan9WindowDecorator::is_enabled(Region button) const {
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

int Plan9WindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float Plan9WindowDecorator::bar_width() const {
  return std::max(
      content_size().w,
      (static_cast<float>(button_count()) * button_step) + button_inset);
}

gfx::Rect Plan9WindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect Plan9WindowDecorator::bounds() const {
  // rio's windows have no shadow
  return frame_rect();
}

std::vector<gfx::Rect> Plan9WindowDecorator::footprint() const {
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

gfx::Rect Plan9WindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the frame above it and the line below it
  return {0, -title_line - title_height, bar_width(), -title_line};
}

gfx::Rect Plan9WindowDecorator::button_rect(Region button) const {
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
  const gfx::Rect title = title_bar_rect();
  const float along = button_inset + (static_cast<float>(place) * button_step);
  const float x = title.x1 - along - button_size;
  const float y = title.y0 + button_inset;
  return {x, y, x + button_size, y + button_size};
}

gfx::Rect Plan9WindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
Plan9WindowDecorator::resize_areas() const {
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

Region Plan9WindowDecorator::region_at(gfx::Point where) const {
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

void Plan9WindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void Plan9WindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  const gfx::Color border =
      palette.get(is_focus() ? ColorRole::window_border
                             : ColorRole::window_inactive_border);
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  fill(canvas, frame, border);
  // a title bar wider than its content: the window goes on below it
  fill(canvas, {0, 0, frame.x1 - frame_width, frame.y1 - frame_width},
       palette.get(ColorRole::panel_background));
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }
  const Theme& theme = theme_of(palette);
  const gfx::Rect title = title_bar_rect();
  fill(canvas, title, palette.get(ColorRole::window_tab));
  fill(canvas, {title.x0, title.y1, title.x1, title.y1 + title_line},
       theme.tag_line);
  for (const Region button : buttons) {
    draw_button(context, button_rect(button), button, is_pressed(button));
  }
  draw_title(context);
}

gfx::Color Plan9WindowDecorator::text_color(const Palette& palette) const {
  return palette.get(is_focus() ? ColorRole::window_text
                                : ColorRole::window_inactive_text);
}

void Plan9WindowDecorator::draw_button(DrawContext& context, gfx::Rect area,
                                       Region button, bool pressed) const {
  if (!has_area(area)) {
    return;
  }
  const gfx::Color box = theme_of(context.palette).tag_line;
  if (pressed) {
    fill(context.canvas, area, box);
  }
  draw_lines(context.canvas, area, box, ngui::look::all_borders, button_line);
  draw_symbol(context.canvas, area, button, text_color(context.palette));
}

void Plan9WindowDecorator::draw_title(DrawContext& context) const {
  gfx::Rect area = title_bar_rect();
  for (const Region region : buttons) {
    if (const gfx::Rect button = button_rect(region); has_area(button)) {
      area.x1 = std::min(area.x1, button.x0);
    }
  }
  area.x0 += title_margin;
  area.x1 -= title_margin;
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color ink = text_color(context.palette);
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
  const std::string shown =
      system.string_width(title(), role) <= area.width()
          ? title()
          : system.truncate(title(), area.width(), text::TruncationMode::end,
                            role);
  if (!shown.empty()) {
    const text::FontHeight height = system.height(role);
    const float baseline =
        ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
    canvas.save();
    canvas.clip_rect(area);
    system.shape(shown, role)
        .draw(canvas, {std::round(area.x0), std::round(baseline)},
              {.color = ink});
    canvas.restore();
  }
}

}  // namespace plan9look::details
