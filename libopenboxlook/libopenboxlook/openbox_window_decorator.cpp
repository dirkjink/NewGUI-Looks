// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libopenboxlook/private/openbox_window_decorator.hpp>

#include <libopenboxlook/private/openbox_colors.hpp>
#include <libopenboxlook/private/openbox_control_look.hpp>
#include <libopenboxlook/private/openbox_drawing.hpp>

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

namespace openboxlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/openbox-look.md, "Window frame".
// A line goes around the window, others lie below the title bar and above the
// handle
constexpr float frame_width = line_width;
constexpr float title_height = 15;
constexpr float title_room = title_height + line_width;

// The buttons, two pixels from each other and from the edges of the title bar
constexpr float button_size = 11;
constexpr float button_gap = 2;
constexpr float button_step = button_size + button_gap;

// The handle below the content with the line above it, and its ends with the
// lines that part them from its middle; they resize the window, the middle
// moves it
constexpr float handle_height = 4;
constexpr float handle_end = 23;

// The buttons from the right end of the title bar on
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// The signs of the buttons, as measured; that of the one that closes is
// cross_rows
constexpr auto zoom_sign =
    std::to_array<std::string_view>({"#######", "#######", "#######", "#.....#",
                                     "#.....#", "#.....#", "#######"});
constexpr auto minimize_sign =
    std::to_array<std::string_view>({".......", ".......", ".......", ".......",
                                     "#######", "#######", "#######"});

std::span<const std::string_view> sign_of(Region button) {
  switch (button) {
    case Region::minimize_button:
      return minimize_sign;
    case Region::zoom_button:
      return zoom_sign;
    default:
      return cross_rows;
  }
}

}  // namespace

OpenboxWindowDecorator::OpenboxWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool OpenboxWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool OpenboxWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool OpenboxWindowDecorator::is_enabled(Region button) const {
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

int OpenboxWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float OpenboxWindowDecorator::bar_width() const {
  const auto count = static_cast<float>(button_count());
  return std::max(content_size().w, (count * button_step) + button_gap);
}

float OpenboxWindowDecorator::handle_room() const {
  return has_border() ? handle_height : 0;
}

gfx::Rect OpenboxWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = frame_width + (has_title_bar() ? title_room : 0);
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width,
          size.h + handle_room() + frame_width};
}

gfx::Rect OpenboxWindowDecorator::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> OpenboxWindowDecorator::footprint() const {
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

gfx::Rect OpenboxWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  return {0, -title_room, bar_width(), -line_width};
}

gfx::Rect OpenboxWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  float right = bar_width() - button_gap;
  for (const Region each : buttons) {
    if (each == button) {
      break;
    }
    right -= is_enabled(each) ? button_step : 0;
  }
  const float top = -title_room + button_gap;
  return {right - button_size, top, right, top + button_size};
}

gfx::Rect OpenboxWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // the right end of the handle; the left one is in resize_areas()
  const gfx::Rect frame = frame_rect();
  const float end = std::min(handle_end + frame_width, frame.width() / 2);
  return {frame.x1 - end, frame.y1 - handle_height - frame_width, frame.x1,
          frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
OpenboxWindowDecorator::resize_areas() const {
  const gfx::Rect right = resize_rect();
  if (!has_area(right)) {
    return {};
  }
  // the ends of the handle; its middle moves the window, see region_at()
  const gfx::Rect frame = frame_rect();
  return {{.rect = {frame.x0, right.y0, frame.x0 + right.width(), frame.y1},
           .region = Region::left_bottom_corner},
          {.rect = right, .region = Region::right_bottom_corner}};
}

Region OpenboxWindowDecorator::region_at(gfx::Point where) const {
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
  if (title_bar_rect().contains(where)) {
    return Region::title_bar;
  }
  // a border that is not in resize_areas() moves the window
  const gfx::Rect frame = frame_rect();
  const gfx::Rect handle{frame.x0, frame.y1 - handle_height - frame_width,
                         frame.x1, frame.y1};
  return handle.contains(where) ? Region::bottom_border : Region::none;
}

void OpenboxWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void OpenboxWindowDecorator::draw(DrawContext& context) {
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
  fill(canvas, frame, theme_of(context.palette).line);
  if (has_title_bar()) {
    draw_title_bar(context);
  }
  draw_handle(context);
  canvas.restore();
}

void OpenboxWindowDecorator::draw_title_bar(DrawContext& context) const {
  const Accent accent = accent_of(context.palette);
  const gfx::Rect bar = title_bar_rect();
  fill(context.canvas, bar,
       gradient(bar,
                is_focus() ? accent.face : face_of(theme_of(context.palette))));
  gfx::Rect middle = bar;
  for (const Region button : buttons) {
    if (const gfx::Rect area = button_rect(button); has_area(area)) {
      draw_button(context, button, accent);
      middle.x1 = area.x0;
    }
  }
  draw_title(context, middle);
}

void OpenboxWindowDecorator::draw_button(DrawContext& context, Region button,
                                         const Accent& accent) const {
  gfx::Canvas& canvas = context.canvas;
  const gfx::Rect area = button_rect(button);
  // nothing but the sign until it is pressed; pressed it is blue also without
  // the focus
  const bool pressed = is_pressed(button);
  if (pressed) {
    draw_pressed(canvas, area, accent.pressed);
  }
  const std::span<const std::string_view> sign = sign_of(button);
  draw_pattern(canvas, box_in(area, size_of(sign)), sign, '#',
               pressed || is_focus()
                   ? accent.text
                   : context.palette.get(ColorRole::window_inactive_text));
}

void OpenboxWindowDecorator::draw_handle(DrawContext& context) const {
  const float height = handle_room();
  if (!(height > 0)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const gfx::Rect frame = frame_rect();
  const float bottom = frame.y1 - frame_width;
  const gfx::Rect bar{frame.x0 + frame_width, bottom - height + line_width,
                      frame.x1 - frame_width, bottom};
  // three rows, as measured: the steps between them are not even
  constexpr std::array places{0.0F, 0.2F, 0.52F};
  const Ends ends =
      is_focus() ? accent_of(context.palette).face : handle_of(theme);
  float top = bar.y0;
  for (const float place : places) {
    fill(canvas, {bar.x0, top, bar.x1, top + line_width},
         mix(ends.top, ends.bottom, place));
    top += line_width;
  }
  // two lines part its ends, which resize sideways, from its middle
  if (!is_resizable() || bar.width() <= 2 * handle_end) {
    return;
  }
  for (const float x :
       {bar.x0 + handle_end - line_width, bar.x1 - handle_end}) {
    fill(canvas, {x, bar.y0, x + line_width, bar.y1}, theme.line);
  }
}

void OpenboxWindowDecorator::draw_title(DrawContext& context,
                                        const gfx::Rect& box) const {
  constexpr float room = 3;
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
  const float left =
      std::floor((area.width() - system.string_width(shown, role)) / 2);
  canvas.save();
  canvas.clip_rect(area);
  const gfx::Point origin{area.x0 + std::max(0.0F, left), std::round(baseline)};
  const text::ShapedText shaped = system.shape(shown, role);
  const gfx::Color color = context.palette.get(
      is_focus() ? ColorRole::window_text : ColorRole::window_inactive_text);
  if (is_focus() && is_light(color)) {
    // its shadow, a pixel to the lower right
    constexpr float strength = 0.75F;
    shaped.draw(canvas, {origin.x + 1, origin.y + 1},
                {.color = hex(0x000000, strength)});
  }
  shaped.draw(canvas, origin, {.color = color});
  canvas.restore();
}

}  // namespace openboxlook::details
