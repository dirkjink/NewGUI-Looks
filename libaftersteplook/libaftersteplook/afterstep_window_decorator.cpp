// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libaftersteplook/private/afterstep_window_decorator.hpp>

#include <libaftersteplook/private/afterstep_colors.hpp>
#include <libaftersteplook/private/afterstep_control_look.hpp>
#include <libaftersteplook/private/afterstep_drawing.hpp>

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

namespace aftersteplook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/afterstep-look.md, "Window frame".
// A black line goes around the window; the title bar lies above the content and
// a bar that resizes the window below it
constexpr float frame_width = line_width;
constexpr float title_height = 27;

// The buttons: only what is on them shows until one is pressed
constexpr float button_size = 16;
constexpr float button_top = 5;
constexpr float button_step = 18;
constexpr float button_right = 7;

// The bar below the content, and its ends, which resize the window sideways too
constexpr float resize_height = 7;
constexpr float resize_end = 27;

// The buttons from the right end of the title bar on
constexpr std::array buttons{Region::close_button, Region::minimize_button,
                             Region::zoom_button};

// The signs of the buttons, as measured, and where they are in their button.
// Each has a light shadow, a pixel further down and to the right
struct Sign {
  std::span<const std::string_view> rows;
  float from_edge = 0;
};
constexpr auto close_rows = std::to_array<std::string_view>(
    {"##.......##", "###.....###", ".###...###.", "..###.###..", "...#####...",
     "....###....", "...#####...", "..###.###..", ".###...###.", "###.....###",
     "##.......##"});
constexpr auto minimize_rows = std::to_array<std::string_view>(
    {".#########.", "###########", ".#########."});
constexpr auto zoom_rows = std::to_array<std::string_view>(
    {"..###########", "..###########", "..###########", "..#.........#",
     "..#.........#", "########....#", "########....#", "#......#....#",
     "#......#....#", "#......#....#", "#......######", "#......#.....",
     "########....."});

Sign sign_of(Region button) {
  switch (button) {
    case Region::minimize_button:
      return {.rows = minimize_rows, .from_edge = 2};
    case Region::zoom_button:
      return {.rows = zoom_rows, .from_edge = 1};
    default:
      return {.rows = close_rows, .from_edge = 2};
  }
}

}  // namespace

AfterstepWindowDecorator::AfterstepWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool AfterstepWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool AfterstepWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool AfterstepWindowDecorator::is_enabled(Region button) const {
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

int AfterstepWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float AfterstepWindowDecorator::bar_width() const {
  const auto count = static_cast<float>(button_count());
  return std::max(content_size().w,
                  count > 0 ? (count * button_step) + (2 * button_right) : 0);
}

float AfterstepWindowDecorator::resize_bar_height() const {
  return has_border() ? resize_height : 0;
}

gfx::Rect AfterstepWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = frame_width + (has_title_bar() ? title_height : 0);
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width,
          size.h + resize_bar_height() + frame_width};
}

gfx::Rect AfterstepWindowDecorator::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> AfterstepWindowDecorator::footprint() const {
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

gfx::Rect AfterstepWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  return {0, -title_height, bar_width(), 0};
}

gfx::Rect AfterstepWindowDecorator::button_rect(Region button) const {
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
  const float top = -title_height + button_top;
  return {right - button_size, top, right, top + button_size};
}

gfx::Rect AfterstepWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // the right end of the bar; the rest is in resize_areas()
  const gfx::Rect frame = frame_rect();
  const float end = std::min(resize_end + frame_width, frame.width() / 2);
  return {frame.x1 - end, frame.y1 - resize_height - frame_width, frame.x1,
          frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
AfterstepWindowDecorator::resize_areas() const {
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

Region AfterstepWindowDecorator::region_at(gfx::Point where) const {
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

void AfterstepWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void AfterstepWindowDecorator::draw(DrawContext& context) {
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
  fill(canvas, frame, line);
  if (has_title_bar()) {
    draw_title_bar(context);
  }
  draw_resize_bar(context);
  canvas.restore();
}

void AfterstepWindowDecorator::draw_title_bar(DrawContext& context) const {
  const gfx::Rect bar = title_bar_rect();
  draw_face(context.canvas, bar, title_face(color_of(context.palette)));
  gfx::Rect middle = bar;
  for (const Region button : buttons) {
    if (const gfx::Rect area = button_rect(button); has_area(area)) {
      draw_button(context, button);
      middle.x1 = area.x0;
    }
  }
  draw_title(context, middle);
}

gfx::Color AfterstepWindowDecorator::color_of(
    const ngui::look::Palette& palette) const {
  return palette.get(is_focus() ? ColorRole::window_tab
                                : ColorRole::window_inactive_tab);
}

void AfterstepWindowDecorator::draw_button(DrawContext& context,
                                           Region button) const {
  // a pressed one is lighter than the title bar, and its sign moves
  constexpr float moved = 2;
  gfx::Canvas& canvas = context.canvas;
  const gfx::Rect area = button_rect(button);
  const bool pressed = is_pressed(button);
  if (pressed) {
    draw_face(canvas, area, pressed_face(color_of(context.palette)));
  }
  const Sign sign = sign_of(button);
  const float left = area.x0 + sign.from_edge + (pressed ? moved : 0);
  const float top = area.y0 + sign.from_edge + (pressed ? moved : 0);
  const gfx::Rect place{left, top,
                        left + static_cast<float>(sign.rows.front().size()),
                        top + static_cast<float>(sign.rows.size())};
  canvas.save();
  canvas.clip_rect(area);
  if (!pressed) {
    draw_pattern(canvas, place.offset_by_copy(1, 1), sign.rows, '#', bright);
  }
  draw_pattern(canvas, place, sign.rows, '#', line);
  canvas.restore();
}

void AfterstepWindowDecorator::draw_resize_bar(DrawContext& context) const {
  const float height = resize_bar_height();
  if (!(height > 0)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Face face = bar_face(color_of(context.palette));
  const gfx::Rect frame = frame_rect();
  const float bottom = frame.y1 - frame_width;
  const gfx::Rect bar{frame.x0 + frame_width, bottom - height,
                      frame.x1 - frame_width, bottom};
  if (bar.width() <= 2 * resize_end) {
    draw_face(canvas, bar, face);
    return;
  }
  // three surfaces: its ends and its middle
  const float left = bar.x0 + resize_end;
  const float right = bar.x1 - resize_end;
  draw_face(canvas, {bar.x0, bar.y0, left, bar.y1}, face);
  draw_face(canvas, {left, bar.y0, right, bar.y1}, face);
  draw_face(canvas, {right, bar.y0, bar.x1, bar.y1}, face);
}

void AfterstepWindowDecorator::draw_title(DrawContext& context,
                                          const gfx::Rect& box) const {
  constexpr float room = 3;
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
  // at the right end of its room, beside the buttons
  const float left = std::floor(area.x1 - system.string_width(shown, role));
  const gfx::Point where{std::max(area.x0, left), std::round(baseline)};
  const text::ShapedText run = system.shape(shown, role);
  canvas.save();
  canvas.clip_rect(area);
  if (is_focus()) {
    // the active window's has a pale copy behind it, further up and to the left
    constexpr float moved = 3;
    constexpr float pale = 0.35F;
    const gfx::Color text = context.palette.get(ColorRole::window_text);
    run.draw(canvas, {where.x - moved, where.y - moved},
             {.color = text.with_alpha(text.a * pale)});
    run.draw(canvas, where, {.color = text});
  } else {
    // the others' has a dark shadow
    const Face face = title_face(color_of(context.palette));
    run.draw(canvas, {where.x + 1, where.y + 1}, {.color = face.low});
    run.draw(canvas, where,
             {.color = context.palette.get(ColorRole::window_inactive_text)});
  }
  canvas.restore();
}

}  // namespace aftersteplook::details
