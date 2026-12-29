// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowmakerlook/private/windowmaker_window_decorator.hpp>

#include <libwindowmakerlook/private/windowmaker_colors.hpp>
#include <libwindowmakerlook/private/windowmaker_control_look.hpp>
#include <libwindowmakerlook/private/windowmaker_drawing.hpp>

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
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace windowmakerlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/windowmaker-look.md, "Window frame".
// A black line goes around the window, another one lies below the title bar and
// between it and its buttons
constexpr float frame_width = line_width;
constexpr float title_height = 22;
constexpr float title_room = title_height + line_width;
constexpr float button_size = title_height;

// The bar below the content, which resizes the window, and its ends, which
// resize it sideways too
constexpr float resize_height = 8;
constexpr float resize_end = 28;

// The buttons: the one that minimizes at the left end, the one that closes at
// the right one
constexpr std::array buttons{Region::minimize_button, Region::close_button};

// The signs of the buttons, as measured
constexpr auto close_sign = std::to_array<std::string_view>(
    {"##......##", "##......##", "..........", "...####...", "...####...",
     "...####...", "...####...", "..........", "##......##", "##......##"});
constexpr auto minimize_sign = std::to_array<std::string_view>(
    {"##########", "##########", "##########", "#........#", "#........#",
     "#........#", "#........#", "#........#", "#........#", "##########"});

std::span<const std::string_view> sign_of(Region button) {
  return button == Region::minimize_button
             ? std::span<const std::string_view>(minimize_sign)
             : std::span<const std::string_view>(close_sign);
}

// The color a title bar begins with in its upper left corner; it ends in
// \a color in its lower right one.
gfx::Color title_start_of(const gfx::Color& color, bool focus) {
  constexpr float active = 0.737F;
  // without the focus the red gets less dark than the blue
  constexpr float red = 0.707F;
  constexpr float green = 0.697F;
  constexpr float blue = 0.626F;
  return focus ? shade(color, active)
               : gfx::Color{color.r * red, color.g * green, color.b * blue,
                            color.a};
}

// The gradient \a from to \a to made lighter or darker by \a amount. A channel
// that reaches its limit stays there: the two first such places are stops.
gfx::LinearGradient shifted(const gfx::Color& from, const gfx::Color& to,
                            float amount) {
  std::array<float, 3> limits{1, 1, 1};
  const std::array starts{from.r + amount, from.g + amount, from.b + amount};
  const std::array ends{to.r + amount, to.g + amount, to.b + amount};
  for (std::size_t i = 0; i < limits.size(); i++) {
    const float start = starts.at(i);
    const float end = ends.at(i);
    const float limit = start > 1 || end > 1 ? 1.0F : 0.0F;
    if ((start < limit) != (end < limit)) {
      limits.at(i) = std::clamp((limit - start) / (end - start), 0.0F, 1.0F);
    }
  }
  std::ranges::sort(limits);
  const auto at = [&](float offset) {
    return gfx::GradientStop{.offset = offset,
                             .color = shift(mix(from, to, offset), amount)};
  };
  return {.p0 = {},
          .p1 = {},
          .stops = {{at(0), at(limits[0]), at(limits[1]), at(1)}},
          .count = 4};
}

// The paint of the title bar \a bar, made lighter or darker by \a amount: it
// changes from corner to corner, so that at every row it is as far as at the
// one above a little further to the right.
gfx::Paint title_paint(const gfx::Rect& bar, const TitleColors& colors,
                       float amount) {
  const float across = 1 / (2 * bar.width());
  const float down = 1 / (2 * bar.height());
  const float square = (across * across) + (down * down);
  gfx::LinearGradient gradient = shifted(colors.start, colors.end, amount);
  gradient.p0 = {bar.x0, bar.y0};
  gradient.p1 = {bar.x0 + (across / square), bar.y0 + (down / square)};
  return {.gradient = gradient};
}

// A part of the title bar \a bar with its edges: light above and at the left,
// dark on the other sides, and both by halves in the corners where they meet.
void draw_panel(gfx::Canvas& canvas, const gfx::Rect& panel,
                const gfx::Rect& bar, const TitleColors& colors) {
  if (!has_area(panel) || !has_area(bar)) {
    return;
  }
  const auto paint = [&](float amount) {
    return title_paint(bar, colors, amount);
  };
  fill(canvas, panel, paint(0));
  const float right = panel.x1 - line_width;
  const float bottom = panel.y1 - line_width;
  fill(canvas, {panel.x0, panel.y0, right, panel.y0 + line_width},
       paint(lighter));
  fill(canvas, {panel.x0, panel.y0, panel.x0 + line_width, bottom},
       paint(lighter));
  fill(canvas, {panel.x0 + line_width, bottom, panel.x1, panel.y1},
       paint(darker));
  fill(canvas, {right, panel.y0 + line_width, panel.x1, panel.y1},
       paint(darker));
  constexpr float half = lighter / 2;
  fill(canvas, {right, panel.y0, panel.x1, panel.y0 + line_width}, paint(half));
  fill(canvas, {panel.x0, bottom, panel.x0 + line_width, panel.y1},
       paint(half));
}

}  // namespace

WindowMakerWindowDecorator::WindowMakerWindowDecorator(
    const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool WindowMakerWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool WindowMakerWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool WindowMakerWindowDecorator::is_enabled(Region button) const {
  if (!has_title_bar()) {
    return false;
  }
  switch (button) {
    case Region::close_button:
      return is_closable();
    case Region::minimize_button:
      return is_minimizable();
    default:
      // Window Maker has no button that maximizes
      return false;
  }
}

int WindowMakerWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float WindowMakerWindowDecorator::bar_width() const {
  const auto count = static_cast<float>(button_count());
  return std::max(content_size().w, count * (button_size + line_width));
}

float WindowMakerWindowDecorator::resize_bar_height() const {
  return has_border() && is_resizable() ? resize_height : 0;
}

gfx::Rect WindowMakerWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = frame_width + (has_title_bar() ? title_room : 0);
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width,
          size.h + resize_bar_height() + frame_width};
}

gfx::Rect WindowMakerWindowDecorator::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> WindowMakerWindowDecorator::footprint() const {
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

gfx::Rect WindowMakerWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  return {0, -title_room, bar_width(), -line_width};
}

gfx::Rect WindowMakerWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  const float left =
      button == Region::minimize_button ? 0 : bar_width() - button_size;
  return {left, -title_room, left + button_size, -line_width};
}

gfx::Rect WindowMakerWindowDecorator::resize_rect() const {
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
WindowMakerWindowDecorator::resize_areas() const {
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

Region WindowMakerWindowDecorator::region_at(gfx::Point where) const {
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

void WindowMakerWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void WindowMakerWindowDecorator::draw(DrawContext& context) {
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
  fill(canvas, frame, line_color);
  if (has_title_bar()) {
    draw_title_bar(context);
  }
  draw_resize_bar(context);
  canvas.restore();
}

void WindowMakerWindowDecorator::draw_title_bar(DrawContext& context) const {
  const gfx::Color color = context.palette.get(
      is_focus() ? ColorRole::window_tab : ColorRole::window_inactive_tab);
  const TitleColors colors{.start = title_start_of(color, is_focus()),
                           .end = color};
  const gfx::Rect bar = title_bar_rect();
  gfx::Rect middle = bar;
  for (const Region button : buttons) {
    if (const gfx::Rect area = button_rect(button); has_area(area)) {
      draw_button(context, button, colors);
      if (button == Region::minimize_button) {
        middle.x0 = area.x1 + line_width;
      } else {
        middle.x1 = area.x0 - line_width;
      }
    }
  }
  draw_panel(context.canvas, middle, bar, colors);
  draw_title(context, middle);
}

void WindowMakerWindowDecorator::draw_button(DrawContext& context,
                                             Region button,
                                             const TitleColors& colors) const {
  gfx::Canvas& canvas = context.canvas;
  const gfx::Rect area = button_rect(button);
  const bool pressed = is_pressed(button);
  if (pressed) {
    // it moves a pixel to the lower right, as its sign does
    fill(canvas, {area.x0 + line_width, area.y0 + line_width, area.x1, area.y1},
         hex(0xFFFFFF));
  } else {
    draw_panel(canvas, area, title_bar_rect(), colors);
  }
  const std::span<const std::string_view> sign = sign_of(button);
  const auto size = static_cast<float>(sign.size());
  const float by = pressed ? line_width : 0;
  const gfx::Color ink = context.palette.get(
      is_focus() ? ColorRole::window_text : ColorRole::window_inactive_text);
  draw_pattern(canvas, box_in(area, {size, size}).offset_by_copy(by, by), sign,
               '#', pressed ? line_color : ink);
}

void WindowMakerWindowDecorator::draw_resize_bar(DrawContext& context) const {
  const float height = resize_bar_height();
  if (!(height > 0)) {
    return;
  }
  constexpr float brighter = 1.5F;
  constexpr float dimmer = 0.5F;
  const bool dark = theme_of(context.palette).dark;
  const gfx::Color color = dark ? hex(0x5A544C) : hex(0xA99D8E);
  const gfx::Color light = shade(color, brighter);
  const gfx::Color shadow = shade(color, dimmer);
  gfx::Canvas& canvas = context.canvas;
  const gfx::Rect frame = frame_rect();
  const float bottom = frame.y1 - frame_width;
  gfx::Rect bar{frame.x0 + frame_width, bottom - height, frame.x1 - frame_width,
                bottom};
  fill(canvas, {bar.x0, bar.y0, bar.x1, bar.y0 + line_width}, shadow);
  bar.y0 += line_width;
  fill(canvas, {bar.x0, bar.y0, bar.x1, bar.y0 + line_width}, light);
  bar.y0 += line_width;
  fill(canvas, bar, color);
  // two notches part its ends from its middle
  if (bar.width() <= 2 * (resize_end + (2 * line_width))) {
    return;
  }
  for (const float x :
       {bar.x0 + resize_end, bar.x1 - resize_end - (2 * line_width)}) {
    fill(canvas, {x, bar.y0, x + line_width, bar.y1}, shadow);
    fill(canvas, {x + line_width, bar.y0, x + (2 * line_width), bar.y1}, light);
  }
}

void WindowMakerWindowDecorator::draw_title(DrawContext& context,
                                            const gfx::Rect& box) const {
  constexpr float room = 6;
  const gfx::Rect area = box.inset_by_copy(room, 0);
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
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(canvas, {area.x0, std::round(baseline)},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace windowmakerlook::details
