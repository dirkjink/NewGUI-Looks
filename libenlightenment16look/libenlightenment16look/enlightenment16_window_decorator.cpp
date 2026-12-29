// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenment16look/private/enlightenment16_window_decorator.hpp>

#include <libenlightenment16look/private/enlightenment16_colors.hpp>
#include <libenlightenment16look/private/enlightenment16_control_look.hpp>
#include <libenlightenment16look/private/enlightenment16_drawing.hpp>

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

namespace enlightenment16look::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/enlightenment16-look.md, "Window frame".
// A line goes around the window, another one lies below the title bar and above
// the bar at the bottom
constexpr float frame_width = line_width;
constexpr float title_height = 19;
constexpr float title_room = title_height + line_width;

// The buttons, and how far they are from each other and from the right end of
// the title bar
constexpr float button_size = 10;
constexpr float button_step = 13;
constexpr float button_right = 4;

// The bar below the content with the line above it, and its ends with theirs,
// which resize the window sideways too
constexpr float bottom_height = 6;
constexpr float resize_end = 22;

// The buttons from the right end of the title bar on
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// The signs of the buttons, as measured
constexpr auto close_sign =
    std::to_array<std::string_view>({".##.", "####", "####", ".##."});
constexpr auto zoom_sign = std::to_array<std::string_view>(
    {"..##..", "..##..", "######", "######", "..##..", "..##.."});
constexpr auto minimize_sign =
    std::to_array<std::string_view>({"######", "######"});

std::span<const std::string_view> sign_of(Region button) {
  switch (button) {
    case Region::minimize_button:
      return minimize_sign;
    case Region::zoom_button:
      return zoom_sign;
    default:
      return close_sign;
  }
}

}  // namespace

Enlightenment16WindowDecorator::Enlightenment16WindowDecorator(
    const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool Enlightenment16WindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool Enlightenment16WindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool Enlightenment16WindowDecorator::is_enabled(Region button) const {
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

int Enlightenment16WindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float Enlightenment16WindowDecorator::bar_width() const {
  const auto count = static_cast<float>(button_count());
  return std::max(content_size().w, (count * button_step) + button_right);
}

float Enlightenment16WindowDecorator::bottom_bar_height() const {
  return has_border() ? bottom_height : 0;
}

gfx::Rect Enlightenment16WindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = frame_width + (has_title_bar() ? title_room : 0);
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width,
          size.h + bottom_bar_height() + frame_width};
}

gfx::Rect Enlightenment16WindowDecorator::bounds() const {
  return frame_rect();
}

std::vector<gfx::Rect> Enlightenment16WindowDecorator::footprint() const {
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

gfx::Rect Enlightenment16WindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  return {0, -title_room, bar_width(), -line_width};
}

gfx::Rect Enlightenment16WindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  float right = bar_width() - button_right;
  for (const Region each : buttons) {
    if (each == button) {
      break;
    }
    right -= is_enabled(each) ? button_step : 0;
  }
  const float top = -title_room + std::ceil((title_height - button_size) / 2);
  return {right - button_size, top, right, top + button_size};
}

gfx::Rect Enlightenment16WindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // the right end of the bar; the rest is in resize_areas()
  const gfx::Rect frame = frame_rect();
  const float end = std::min(resize_end + frame_width, frame.width() / 2);
  return {frame.x1 - end, frame.y1 - bottom_height - frame_width, frame.x1,
          frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
Enlightenment16WindowDecorator::resize_areas() const {
  const gfx::Rect right = resize_rect();
  if (!has_area(right)) {
    return {};
  }
  // the bar below the content: its ends and its middle
  const gfx::Rect frame = frame_rect();
  const float from = frame.x0 + right.width();
  return {{.rect = {from, right.y0, right.x0, frame.y1},
           .region = Region::bottom_border},
          {.rect = {frame.x0, right.y0, from, frame.y1},
           .region = Region::left_bottom_corner},
          {.rect = right, .region = Region::right_bottom_corner}};
}

Region Enlightenment16WindowDecorator::region_at(gfx::Point where) const {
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
  // the rest of the bar that resizes is in resize_areas()
  return title_bar_rect().contains(where) ? Region::title_bar : Region::none;
}

void Enlightenment16WindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void Enlightenment16WindowDecorator::draw(DrawContext& context) {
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
  // the lines at the sides, and what a title bar wider than the content leaves
  const Theme theme = theme_of(context.palette);
  const float bottom = frame.y1 - bottom_bar_height() - frame_width;
  const gfx::Paint paper{.color = theme.paper};
  draw_shape(
      canvas, {frame.x0, 0, frame.x1, bottom},
      {.corner = {}, .borders = BorderFlags(Border::left) | Border::right},
      theme.line, &paper);
  if (has_title_bar()) {
    draw_title_bar(context);
  } else {
    fill(canvas, {frame.x0, frame.y0, frame.x1, 0}, theme.line);
  }
  draw_bottom_bar(context);
  canvas.restore();
}

void Enlightenment16WindowDecorator::draw_title_bar(
    DrawContext& context) const {
  const Theme theme = theme_of(context.palette);
  const gfx::Rect frame = frame_rect();
  const gfx::Rect bar = title_bar_rect();
  // the line below it is that of the shape
  const gfx::Paint paint = gradient(bar, title_ends(context.palette));
  draw_shape(context.canvas, {frame.x0, frame.y0, frame.x1, 0},
             {.corner = window_corner, .square = Border::bottom}, theme.line,
             &paint);
  gfx::Rect middle = bar;
  for (const Region button : buttons) {
    if (const gfx::Rect area = button_rect(button); has_area(area)) {
      draw_button(context, button);
      middle.x1 = area.x0;
    }
  }
  draw_title(context, middle);
}

Ends Enlightenment16WindowDecorator::title_ends(const Palette& palette) const {
  const Theme theme = theme_of(palette);
  return is_focus() ? accent_of(palette).title
                    : Ends{.top = theme.idle_top, .bottom = theme.idle_bottom};
}

void Enlightenment16WindowDecorator::draw_button(DrawContext& context,
                                                 Region button) const {
  // a round button, blue under the mouse; pressed its sign gets darker
  constexpr gfx::Color rest = hex(0xB3B3B4);
  constexpr gfx::Color pressed = hex(0x6C6C6C);
  gfx::Canvas& canvas = context.canvas;
  const gfx::Rect area = button_rect(button);
  const Theme theme = theme_of(context.palette);
  const Accent accent = accent_of(context.palette);
  const bool blue = hover() == button || is_pressed(button);
  const gfx::Paint paint{.color = blue ? accent.flat : theme.paper};
  draw_shape(canvas, area, {.corner = circle_corner}, theme.line, &paint);
  const std::span<const std::string_view> sign = sign_of(button);
  gfx::Color color = is_pressed(button) ? pressed : rest;
  if (blue && is_light(accent.text)) {
    // on a dark accent
    color = is_pressed(button) ? accent.text : rest;
  }
  draw_pattern(canvas,
               box_in(area, {static_cast<float>(sign.front().size()),
                             static_cast<float>(sign.size())}),
               sign, '#', color);
}

void Enlightenment16WindowDecorator::draw_bottom_bar(
    DrawContext& context) const {
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const gfx::Rect frame = frame_rect();
  const gfx::Rect bar{frame.x0, frame.y1 - bottom_height - frame_width,
                      frame.x1, frame.y1};
  // its ends look like the title bar
  const gfx::Paint paint = gradient(bar.inset_by_copy(line_width, line_width),
                                    title_ends(context.palette));
  draw_shape(canvas, bar, {.corner = window_corner, .square = Border::top},
             theme.line, &paint);
  const gfx::Rect middle = bar.inset_by_copy(resize_end, line_width);
  if (has_area(middle)) {
    constexpr BorderFlags sides = BorderFlags(Border::left) | Border::right;
    const gfx::Paint plain{.color = theme.bar};
    draw_shape(canvas, middle, {.corner = {}, .borders = sides}, theme.line,
               &plain);
  }
}

void Enlightenment16WindowDecorator::draw_title(DrawContext& context,
                                                const gfx::Rect& box) const {
  constexpr float left_room = 8;
  constexpr float right_room = 3;
  const gfx::Rect area{box.x0 + left_room, box.y0, box.x1 - right_room, box.y1};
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
  const gfx::Point start{area.x0, std::round(baseline)};
  const text::ShapedText line = system.shape(shown, role);
  canvas.save();
  canvas.clip_rect(area);
  // a faint shadow a pixel to the lower right
  constexpr float shadow = 0.18F;
  line.draw(canvas, {start.x + 1, start.y + 1},
            {.color = gfx::Color{0, 0, 0, shadow}});
  line.draw(canvas, start,
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace enlightenment16look::details
