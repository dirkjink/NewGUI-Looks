// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libyarulook/private/yaru_window_decorator.hpp>

#include <libyarulook/private/yaru_colors.hpp>

#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/insets.hpp>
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
#include <string>
#include <vector>

namespace yarulook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/yaru-measurements.md, "Window frame".
constexpr float outline_width = 1;
constexpr Shade outline{.light = hex(0x000000, 0.23F),
                        .dark = hex(0x000000, 0.75F)};
constexpr Shade inactive_outline{.light = hex(0x000000, 0.18F),
                                 .dark = hex(0x000000, 0.75F)};
constexpr float title_bar_height = 37;
constexpr float title_line = 1;
constexpr float corner_radius = 12;
constexpr Shadow active_shadow{
    .drop = 3, .blur = 9, .spread = 1, .opacity = 0.5F};
constexpr Shadow inactive_shadow{
    .drop = 2, .blur = 6, .spread = 2, .opacity = 0.2F};

// The buttons: circles of the text color at a low opacity.
constexpr float button_size = 22;
constexpr float button_center = 18;
constexpr float button_distance = 34;
constexpr float button_idle = 0.1F;
constexpr float button_hover = 0.15F;
constexpr float button_pressed = 0.25F;
// Their symbols: 8 px across, strokes of 2 px
constexpr float symbol_half = 4;
constexpr float symbol_stroke = 2;

constexpr float title_margin = 12;

// Where one takes the window to resize it: at its edges and as far outside
// them, at its corners along both edges
constexpr float resize_outside = 5;
constexpr float resize_corner = 10;

constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

}  // namespace

YaruWindowDecorator::YaruWindowDecorator(const text::TextSystem& text)
    : lookcommon::ShadowFrame(text, {.order = buttons},
                              {.corner = resize_corner,
                               .outside = resize_outside,
                               .inside = outline_width}) {}

float YaruWindowDecorator::bar_width() const {
  const int count = button_count();
  const float needed =
      count == 0 ? 0
                 : (2 * button_center) +
                       (static_cast<float>(count - 1) * button_distance);
  return std::max(content_size().w, needed);
}

gfx::Insets YaruWindowDecorator::edges() const {
  const float top = has_title_bar() ? title_bar_height : 0;
  return {.left = outline_width,
          .top = top + outline_width,
          .right = outline_width,
          .bottom = outline_width};
}

gfx::Rect YaruWindowDecorator::bounds() const {
  const gfx::Rect frame = frame_rect();
  if (!has_border()) {
    return frame;
  }
  // room for the larger shadow, so that the bounds stay when the focus moves
  const float reach = active_shadow.reach();
  return {frame.x0 - reach, frame.y0 - reach + active_shadow.drop,
          frame.x1 + reach, frame.y1 + reach + active_shadow.drop};
}

std::vector<gfx::Rect> YaruWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  std::vector<gfx::Rect> footprint = sides(content_size().w);
  if (const gfx::Rect corner = resize_rect(); !corner.is_empty()) {
    footprint.push_back(corner);
  }
  for (const ResizeArea& area : resize_areas()) {
    footprint.push_back(area.rect);
  }
  return footprint;
}

gfx::Rect YaruWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right, without gaps for the buttons the window does without
  const float x = bar_width() - button_center -
                  (static_cast<float>(place_of(button)) * button_distance);
  const float y = button_center - title_bar_height;
  const float half = button_size / 2;
  return {x - half, y - half, x + half, y + half};
}

Region YaruWindowDecorator::region_at(gfx::Point where) const {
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
  if (!frame_rect().contains(where)) {
    return Region::none;
  }
  const gfx::Size size = content_size();
  const bool left = where.x < 0;
  const bool right = where.x >= size.w;
  if (where.y < 0) {
    if (left) {
      return Region::left_top_corner;
    }
    return right ? Region::right_top_corner : Region::top_border;
  }
  if (where.y >= size.h) {
    if (left) {
      return Region::left_bottom_corner;
    }
    return right ? Region::right_bottom_corner : Region::bottom_border;
  }
  if (left) {
    return Region::left_border;
  }
  return right ? Region::right_border : Region::none;
}

void YaruWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !frame.is_finite() || frame.is_empty()) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const float radius = has_title_bar() ? corner_radius : 0;
  const auto top_rounded = [](const gfx::Rect& rect, float by) {
    return gfx::RRect{.rect = rect,
                      .radii = {.tl = by, .tr = by, .br = 0, .bl = 0}};
  };

  // the shadow of the window inside its outline, not under the content
  const gfx::Size size = content_size();
  canvas.save();
  const gfx::Rect content{0, 0, size.w, size.h};
  if (!content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  const gfx::Rect inside = frame.inset_by_copy(outline_width, outline_width);
  draw_shadow(canvas, top_rounded(inside.is_empty() ? frame : inside, radius),
              is_focus() ? active_shadow : inactive_shadow);
  canvas.restore();

  const gfx::RRect outer =
      top_rounded(frame, radius > 0 ? radius + outline_width : 0);
  const Shade& line = is_focus() ? outline : inactive_outline;
  if (inside.is_empty()) {
    canvas.fill_rrect(outer, {.color = line.for_palette(palette)});
    return;
  }
  canvas.fill_ring(outer, top_rounded(inside, radius),
                   {.color = line.for_palette(palette)});
  if (!has_title_bar()) {
    return;
  }

  const gfx::Rect bar{0, -title_bar_height, bar_width(), 0};
  canvas.fill_rrect(
      top_rounded(bar, radius),
      {.color = palette.get(is_focus() ? ColorRole::window_tab
                                       : ColorRole::window_inactive_tab)});
  canvas.fill_rect(
      {bar.x0, -title_line, bar.x1, 0},
      {.color = palette.get(is_focus() ? ColorRole::window_border
                                       : ColorRole::window_inactive_border)});
  // a title bar wider than its content: the window goes on below it
  if (bar.x1 > size.w && size.h > 0) {
    canvas.fill_rect({std::max(0.0F, size.w), 0, bar.x1, size.h},
                     {.color = palette.get(ColorRole::panel_background)});
  }
  for (const Region button : buttons) {
    draw_button(context, button);
  }
  draw_title(context);
}

void YaruWindowDecorator::draw_button(DrawContext& context,
                                      Region button) const {
  const gfx::Rect circle = button_rect(button);
  if (circle.is_empty()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color color = context.palette.get(
      is_focus() ? ColorRole::window_text : ColorRole::window_inactive_text);
  float opacity = button_idle;
  if (is_pressed(button)) {
    opacity = button_pressed;
  } else if (hover() == button) {
    opacity = button_hover;
  }
  canvas.fill_ellipse(circle, {.color = color.with_alpha(opacity)});

  const float x = (circle.x0 + circle.x1) / 2;
  const float y = (circle.y0 + circle.y1) / 2;
  const float half = symbol_half;
  if (button == Region::minimize_button) {
    // a bar at the symbol's foot
    canvas.fill_rect({x - half, y + half - symbol_stroke, x + half, y + half},
                     {.color = color});
    return;
  }
  if (button == Region::zoom_button) {
    canvas.stroke_rect({x - half, y - half, x + half, y + half},
                       {.color = color, .stroke_width = symbol_stroke});
    return;
  }
  // one polygon each way would darken the crossing of a translucent color;
  // the text colors are opaque
  const float reach = half - (symbol_stroke / 4);
  const gfx::Paint stroke{.color = color, .stroke_width = symbol_stroke};
  const auto falling = std::to_array<gfx::Point>(
      {{x - reach, y - reach}, {x + reach, y + reach}});
  const auto rising = std::to_array<gfx::Point>(
      {{x - reach, y + reach}, {x + reach, y - reach}});
  canvas.stroke_polyline(falling, false, stroke);
  canvas.stroke_polyline(rising, false, stroke);
}

void YaruWindowDecorator::draw_title(DrawContext& context) const {
  if (title().empty()) {
    return;
  }
  // in the middle of the window, but clear of the buttons
  const float left = title_margin;
  const int count = button_count();
  const float used =
      count == 0 ? 0
                 : button_center + (button_size / 2) +
                       (static_cast<float>(count - 1) * button_distance);
  const float right = bar_width() - used - title_margin;
  if (!(right > left)) {
    return;
  }
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::bold;
  const std::string shown = fitted_title(system, role, right - left);
  const float width = system.string_width(shown, role);
  const float centered = (bar_width() - width) / 2;
  const float x = std::max(left, std::min(centered, right - width));
  const text::FontHeight height = system.height(role);
  const float baseline =
      button_center - title_bar_height + ((height.ascent - height.descent) / 2);
  system.shape(shown, role)
      .draw(context.canvas, {x, baseline},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
}

}  // namespace yarulook::details
