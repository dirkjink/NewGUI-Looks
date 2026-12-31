// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libicewmlook/private/icewm_window_decorator.hpp>

#include <libicewmlook/private/icewm_colors.hpp>
#include <libicewmlook/private/icewm_control_look.hpp>
#include <libicewmlook/private/icewm_drawing.hpp>

#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/insets.hpp>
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

// All sizes and colors: docs/looks/icewm-look.md, "Window frame".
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
    : lookcommon::WindowFrame(text, {.order = buttons}) {}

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

gfx::Insets IceWMWindowDecorator::edges() const {
  const float border = border_width();
  const float top = border + (has_title_bar() ? title_height : 0);
  return {.left = border, .top = top, .right = border, .bottom = border};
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
  const int place = place_of(button);
  const float right = bar_width() - (static_cast<float>(place) * button_size);
  return {right - button_size, -title_height, right, 0};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
IceWMWindowDecorator::resize_areas() const {
  // the frame itself: strips along the edges, and corners of two arms each
  gfx::Insets grip = edges();
  grip.top = border_width();
  return resize_strips(grip, corner_within(corner_length, border_width()));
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
  const std::string shown = fitted_title(system, role, area.width());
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
