// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libicewmlook/private/icewm_window_decorator.hpp>

#include <libicewmlook/private/icewm_colors.hpp>
#include <libicewmlook/private/icewm_control_look.hpp>
#include <libicewmlook/private/icewm_drawing.hpp>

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

namespace icewmlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/icewm-look.md, "Window frame".
// The frame around the window has the lines of a button; that of windows with
// the frame of a dialog is narrower
constexpr float frame_width = 4;
constexpr float dialog_frame_width = 2;
constexpr float title_height = 20;

// The buttons fill the title bar and lie side by side, up to the frame
constexpr float button_size = title_height;

// In a button: its box, which has no corners, how thick its line is, and what
// is inside
constexpr float box_inset = 1;
constexpr float box_line = 2;

// The buttons, from the right end on
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// How far a corner of the frame, which resizes in two directions, reaches along
// the edges
constexpr float corner_length = 20;

float corner_length_of(const gfx::Rect& frame, float width) {
  return std::max(
      width, std::min({corner_length, frame.width() / 2, frame.height() / 2}));
}

// The signs of the buttons, as measured
constexpr auto close_sign = std::to_array<std::string_view>(
    {"............", ".##......##.", ".###....###.", "..###..###..",
     "...######...", "....####....", "....####....", "...######...",
     "..###..###..", ".###....###.", ".##......##.", "............"});
constexpr auto zoom_sign = std::to_array<std::string_view>(
    {"############", "############", "#..........#", "#..........#",
     "#..........#", "#..........#", "#..........#", "#..........#",
     "#..........#", "#..........#", "#..........#", "############"});
constexpr auto minimize_sign = std::to_array<std::string_view>(
    {"............", "............", "............", "............",
     "............", "............", "............", "............",
     "............", "............", "..########..", "..########.."});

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

// The colors of a title bar: at its upper edge and at its lower one.
struct TitleColors {
  gfx::Color top{};
  gfx::Color bottom{};
};

// The color of a row of the title bar: the first two have the color above, the
// last one that below.
gfx::Color title_row(const TitleColors& colors, int row) {
  constexpr float steps = title_height - 2;
  const float part = static_cast<float>(row - 1) / steps;
  return mix(colors.top, colors.bottom, std::clamp(part, 0.0F, 1.0F));
}

// The color of a row of the box around a button's sign, which gets lighter
// where the title bar gets darker.
gfx::Color box_row(const TitleColors& colors, int row) {
  constexpr float steps = title_height - 4;
  const float part = static_cast<float>(row - 2) / steps;
  return mix(colors.bottom, colors.top, std::clamp(part, 0.0F, 1.0F));
}

}  // namespace

IceWMWindowDecorator::IceWMWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool IceWMWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool IceWMWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool IceWMWindowDecorator::is_enabled(Region button) const {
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

int IceWMWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float IceWMWindowDecorator::bar_width() const {
  const auto count = static_cast<float>(button_count());
  return std::max(content_size().w, count * button_size);
}

float IceWMWindowDecorator::border_width() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document
             ? frame_width
             : dialog_frame_width;
}

gfx::Rect IceWMWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float border = border_width();
  const float top = border + (has_title_bar() ? title_height : 0);
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-border, -top, width + border, size.h + border};
}

gfx::Rect IceWMWindowDecorator::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> IceWMWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = frame_rect();
  const float bottom = std::max(0.0F, content_size().h);
  return {{frame.x0, frame.y0, frame.x1, 0},
          {frame.x0, 0, 0, bottom},
          {frame.x1 - border_width(), 0, frame.x1, bottom},
          {frame.x0, bottom, frame.x1, frame.y1}};
}

gfx::Rect IceWMWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  return {0, -title_height, bar_width(), 0};
}

gfx::Rect IceWMWindowDecorator::button_rect(Region button) const {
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
  const float right = bar_width() - (static_cast<float>(place) * button_size);
  return {right - button_size, -title_height, right, 0};
}

gfx::Rect IceWMWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  const float border = border_width();
  return {frame.x1 - border, frame.y1 - border, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
IceWMWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame itself: strips along the edges, and corners of two arms each
  const gfx::Rect frame = frame_rect();
  const float border = border_width();
  const float corner = corner_length_of(frame, border);
  const float left = frame.x0 + border;
  const float right = frame.x1 - border;
  const float top = frame.y0 + border;
  const float bottom = frame.y1 - border;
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

Region IceWMWindowDecorator::region_at(gfx::Point where) const {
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

void IceWMWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void IceWMWindowDecorator::draw(DrawContext& context) {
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
  const gfx::Color color =
      context.palette.get(is_focus() ? ColorRole::list_selected_background
                                     : ColorRole::window_inactive_tab);
  draw_button_box(canvas, frame, surface_of(color));
  if (has_title_bar()) {
    draw_title_bar(context);
  }
  canvas.restore();
}

void IceWMWindowDecorator::draw_title_bar(DrawContext& context) const {
  const Theme theme = theme_of(context.palette);
  const gfx::Color bottom = context.palette.get(
      is_focus() ? ColorRole::window_tab : ColorRole::window_inactive_tab);
  const TitleColors colors{.top = title_top_of(theme, bottom),
                           .bottom = bottom};
  const gfx::Rect bar = title_bar_rect();
  for (int row = 0; row < static_cast<int>(title_height); row++) {
    const float y = bar.y0 + static_cast<float>(row);
    fill(context.canvas, {bar.x0, y, bar.x1, y + line_width},
         title_row(colors, row));
  }
  float end = bar.x1;
  for (const Region button : buttons) {
    if (const gfx::Rect area = button_rect(button); has_area(area)) {
      draw_button(context, button, colors.top, colors.bottom);
      end = std::min(end, area.x0);
    }
  }
  draw_title(context, {bar.x0, bar.y0, end, bar.y1});
}

void IceWMWindowDecorator::draw_button(DrawContext& context, Region button,
                                       const gfx::Color& top,
                                       const gfx::Color& bottom) const {
  gfx::Canvas& canvas = context.canvas;
  const gfx::Rect area = button_rect(button);
  const bool pressed = is_pressed(button);
  const bool hot = pressed || hover() == button;
  // under the mouse everything is half as far from the color above
  constexpr float half = 0.5F;
  const TitleColors colors{.top = top,
                           .bottom = hot ? mix(bottom, top, half) : bottom};
  constexpr int rows = static_cast<int>(button_size);
  constexpr int first = static_cast<int>(box_inset);
  constexpr int second = first + 1;
  constexpr int inner = static_cast<int>(box_inset + box_line);
  constexpr int last = rows - 1;
  const auto draw_row = [&](int row, float inset, const gfx::Color& color) {
    const float y = area.y0 + static_cast<float>(row);
    fill(canvas, {area.x0 + inset, y, area.x1 - inset, y + line_width}, color);
  };
  for (int row = 0; row < rows; row++) {
    const bool at_edge = row == 0 || row == last;
    const bool short_row = row == first || row == last - first;
    // what lies around the box
    draw_row(row, 0, title_row(colors, row));
    if (at_edge) {
      continue;
    }
    draw_row(row, short_row ? 2 * box_inset : box_inset, box_row(colors, row));
    if (row > second && row < last - second) {
      // pressed it is flat, in the color of the last row
      draw_row(row, box_inset + box_line,
               title_row(colors, pressed ? last - inner : row));
    }
  }
  const std::span<const std::string_view> sign = sign_of(button);
  const auto width = static_cast<float>(sign.front().size());
  const Theme theme = theme_of(context.palette);
  const gfx::Color ink = context.palette.get(
      is_focus() ? ColorRole::window_text : ColorRole::window_inactive_text);
  // the sign gets paler too, which in dark colors would hide it
  draw_pattern(canvas, box_in(area, {width, width}), sign, '#',
               hot && !theme.dark ? mix(ink, top, half) : ink);
}

void IceWMWindowDecorator::draw_title(DrawContext& context,
                                      const gfx::Rect& box) const {
  constexpr float room = 4;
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
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(canvas, {area.x0, std::round(baseline)},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace icewmlook::details
