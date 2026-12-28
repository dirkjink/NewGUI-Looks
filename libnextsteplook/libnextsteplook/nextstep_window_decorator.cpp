// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnextsteplook/private/nextstep_window_decorator.hpp>

#include <libnextsteplook/private/nextstep_colors.hpp>
#include <libnextsteplook/private/nextstep_control_look.hpp>
#include <libnextsteplook/private/nextstep_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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
#include <string>
#include <vector>

namespace nextsteplook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/nextstep-look.md, "Window frame".
constexpr float title_height = 25;
// with the black lines above and below it
constexpr float title_bar_height = title_height + (2 * line_width);
constexpr float button_size = title_height;
// The bar below the content without the line of the window, and its corners,
// which resize in two directions
constexpr float resize_height = 8;
constexpr float resize_corner = 29;

// The symbols: a window and a cross, how thick their lines are
constexpr float symbol_size = 10;
constexpr float window_title = 3;
constexpr float cross_stroke = 2.4F;

constexpr float title_margin = 4;

constexpr std::array buttons{Region::minimize_button, Region::close_button};

// A window: an outline whose upper line is its title bar.
void draw_window(gfx::Canvas& canvas, const gfx::Rect& box,
                 const gfx::Color& color) {
  gfx::Rect lines = box;
  draw_lines(canvas, lines, color);
  fill(canvas, {box.x0, box.y0, box.x1, box.y0 + window_title}, color);
}

void draw_cross(gfx::Canvas& canvas, const gfx::Rect& box,
                const gfx::Color& color) {
  const gfx::Rect ends = box.inset_by_copy(line_width, line_width);
  const auto down =
      std::to_array<gfx::Point>({{ends.x0, ends.y0}, {ends.x1, ends.y1}});
  const auto up =
      std::to_array<gfx::Point>({{ends.x0, ends.y1}, {ends.x1, ends.y0}});
  const gfx::Paint paint{.color = color,
                         .stroke_width = cross_stroke,
                         .cap = gfx::Paint::Cap::square};
  canvas.stroke_polyline(down, false, paint);
  canvas.stroke_polyline(up, false, paint);
}

}  // namespace

NextstepWindowDecorator::NextstepWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool NextstepWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool NextstepWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool NextstepWindowDecorator::is_enabled(Region button) const {
  if (!has_title_bar()) {
    return false;
  }
  switch (button) {
    case Region::close_button:
      return is_closable();
    case Region::minimize_button:
      return is_minimizable();
    default:
      return false;
  }
}

bool NextstepWindowDecorator::has_resize_bar() const {
  return has_title_bar() && is_resizable();
}

float NextstepWindowDecorator::bar_width() const {
  // a button, and the black line between it and the title
  const auto count = std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); });
  return std::max(content_size().w,
                  static_cast<float>(count) * (button_size + line_width));
}

float NextstepWindowDecorator::corner_length() const {
  return std::min(resize_corner, std::floor(bar_width() / 2));
}

gfx::Rect NextstepWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : line_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  const float bottom =
      has_resize_bar() ? resize_height + line_width : line_width;
  return {-line_width, -top, width + line_width, size.h + bottom};
}

gfx::Rect NextstepWindowDecorator::bounds() const {
  // there is no shadow
  return frame_rect();
}

std::vector<gfx::Rect> NextstepWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = frame_rect();
  const float bottom = std::max(0.0F, content_size().h);
  return {{frame.x0, frame.y0, frame.x1, 0},
          {frame.x0, 0, 0, bottom},
          {frame.x1 - line_width, 0, frame.x1, bottom},
          {frame.x0, bottom, frame.x1, frame.y1}};
}

gfx::Rect NextstepWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the black lines
  return {0, -title_height - line_width, bar_width(), -line_width};
}

gfx::Rect NextstepWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect bar = title_bar_rect();
  return button == Region::close_button
             ? gfx::Rect{bar.x1 - button_size, bar.y0, bar.x1, bar.y1}
             : gfx::Rect{bar.x0, bar.y0, bar.x0 + button_size, bar.y1};
}

gfx::Rect NextstepWindowDecorator::resize_rect() const {
  if (!has_resize_bar()) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect frame = frame_rect();
  return {bar_width() - corner_length(), content_size().h, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
NextstepWindowDecorator::resize_areas() const {
  if (!has_resize_bar()) {
    return {};
  }
  // the bar alone: its other corner is resize_rect()
  const gfx::Rect frame = frame_rect();
  const gfx::Rect corner = resize_rect();
  const float left = corner_length();
  return {{.rect = {frame.x0, corner.y0, left, corner.y1},
           .region = Region::left_bottom_corner},
          {.rect = {left, corner.y0, corner.x0, corner.y1},
           .region = Region::bottom_border}};
}

Region NextstepWindowDecorator::region_at(gfx::Point where) const {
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
  // the rest of the bar below is in resize_areas()
  return title_bar_rect().contains(where) ? Region::title_bar : Region::none;
}

void NextstepWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

Shades NextstepWindowDecorator::title_shades(const Palette& palette) const {
  return shades_of(palette.get(is_focus() ? ColorRole::window_tab
                                          : ColorRole::window_inactive_tab));
}

gfx::Color NextstepWindowDecorator::title_color(const Palette& palette) const {
  return palette.get(is_focus() ? ColorRole::window_text
                                : ColorRole::window_inactive_text);
}

void NextstepWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  // a title bar wider than its content: the window goes on below it
  fill(canvas, frame, palette.get(ColorRole::panel_background));
  gfx::Rect line = frame;
  draw_lines(canvas, line,
             palette.get(is_focus() ? ColorRole::window_border
                                    : ColorRole::window_inactive_border));
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }
  // the black between the buttons and the title, and below them
  gfx::Rect bar = title_bar_rect();
  bar.y1 += line_width;
  fill(canvas, bar, black);
  for (const Region button : buttons) {
    draw_button(context, button);
  }
  draw_title(context);
  draw_resize_bar(context);
}

void NextstepWindowDecorator::draw_resize_bar(DrawContext& context) const {
  if (!has_resize_bar()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = panel_shades(context.palette);
  const float top = content_size().h;
  const float right = bar_width();
  // a dark line and a light one, above and where the corners begin
  fill(canvas, {0, top, right, top + line_width}, shades.dark);
  fill(canvas, {0, top + line_width, right, top + (2 * line_width)},
       shades.light);
  const float corner = corner_length();
  for (const float x : {corner, right - corner}) {
    const float y = top + (2 * line_width);
    fill(canvas, {x - line_width, y, x, top + resize_height}, shades.dark);
    fill(canvas, {x, y, x + line_width, top + resize_height}, shades.light);
  }
}

void NextstepWindowDecorator::draw_button(DrawContext& context,
                                          Region button) const {
  gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  gfx::Rect symbol = box_in(area, {symbol_size, symbol_size});
  gfx::Color color = title_color(context.palette);
  if (is_pressed(button)) {
    // white, with the symbol moved to the lower right
    fill(canvas, area, white);
    color = black;
    symbol = symbol.offset_by_copy(line_width, line_width);
  } else {
    const Shades shades = title_shades(context.palette);
    draw_surface(canvas, area, shades, Relief::raised, shades.surface);
  }
  if (button == Region::close_button) {
    draw_cross(canvas, symbol, color);
  } else {
    draw_window(canvas, symbol, color);
  }
}

void NextstepWindowDecorator::draw_title(DrawContext& context) const {
  // between the buttons, a surface of its own
  gfx::Rect area = title_bar_rect();
  if (is_enabled(Region::minimize_button)) {
    area.x0 = button_rect(Region::minimize_button).x1 + line_width;
  }
  if (is_enabled(Region::close_button)) {
    area.x1 = button_rect(Region::close_button).x0 - line_width;
  }
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = title_shades(context.palette);
  draw_surface(canvas, area, shades, Relief::raised, shades.surface);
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
  const float width = system.string_width(shown, role);
  const text::FontHeight height = system.height(role);
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(canvas,
            {std::round((area.x0 + area.x1 - width) / 2), std::round(baseline)},
            {.color = title_color(context.palette)});
  canvas.restore();
}

}  // namespace nextsteplook::details
