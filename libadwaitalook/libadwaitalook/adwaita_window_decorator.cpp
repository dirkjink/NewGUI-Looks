// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libadwaitalook/private/adwaita_window_decorator.hpp>

#include <libadwaitalook/private/adwaita_colors.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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

namespace adwaitalook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/adwaita-look.md, "Window frame".
constexpr float outline_width = 1;
constexpr Shade outline{.light = hex(0x000000, 0.05F), .dark = hex(0x3C3C40)};
constexpr Shade inactive_outline{.light = hex(0x000000, 0.05F),
                                 .dark = hex(0x313134)};
constexpr float title_bar_height = 47;
constexpr float title_line = 1;
constexpr float corner_radius = 15;
constexpr Shadow active_shadow{
    .drop = 0, .blur = 15, .spread = 0, .opacity = 0.36F};
constexpr Shadow inactive_shadow{
    .drop = 0, .blur = 15, .spread = 0, .opacity = 0.15F};

// The buttons: circles of the text color at a low opacity.
constexpr float button_size = 24;
constexpr float button_center = 23;
constexpr float button_distance = 37;
constexpr float button_idle = 0.1F;
constexpr float button_hover = 0.15F;
constexpr float button_pressed = 0.3F;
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

AdwaitaWindowDecorator::AdwaitaWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool AdwaitaWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool AdwaitaWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool AdwaitaWindowDecorator::is_enabled(Region button) const {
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

int AdwaitaWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float AdwaitaWindowDecorator::bar_width() const {
  const int count = button_count();
  const float needed =
      count == 0 ? 0
                 : (2 * button_center) +
                       (static_cast<float>(count - 1) * button_distance);
  return std::max(content_size().w, needed);
}

float AdwaitaWindowDecorator::bottom_radius() const {
  return has_title_bar()
             ? std::max(0.0F, std::min({corner_radius, content_size().h,
                                        bar_width() / 2}))
             : 0;
}

gfx::RRect AdwaitaWindowDecorator::content_shape() const {
  if (!has_title_bar()) {
    return WindowDecorator::content_shape();
  }
  // as wide as the title bar: the corners are the window's, also where the
  // content is narrower
  const float radius = bottom_radius();
  return {.rect = {0, 0, bar_width(), content_size().h},
          .radii = {.tl = 0, .tr = 0, .br = radius, .bl = radius}};
}

gfx::Rect AdwaitaWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : 0;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-outline_width, -top - outline_width, width + outline_width,
          size.h + outline_width};
}

gfx::Rect AdwaitaWindowDecorator::bounds() const {
  const gfx::Rect frame = frame_rect();
  if (!has_border()) {
    return frame;
  }
  // room for the larger shadow, so that the bounds stay when the focus moves
  const float reach = active_shadow.reach();
  return {frame.x0 - reach, frame.y0 - reach + active_shadow.drop,
          frame.x1 + reach, frame.y1 + reach + active_shadow.drop};
}

std::vector<gfx::Rect> AdwaitaWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  const gfx::Size size = content_size();
  const gfx::Rect frame = frame_rect();
  std::vector<gfx::Rect> footprint{{frame.x0, frame.y0, frame.x1, 0},
                                   {frame.x0, 0, 0, size.h},
                                   {size.w, 0, frame.x1, size.h},
                                   {frame.x0, size.h, frame.x1, frame.y1}};
  if (const gfx::Rect corner = resize_rect(); !corner.is_empty()) {
    footprint.push_back(corner);
  }
  for (const ResizeArea& area : resize_areas()) {
    footprint.push_back(area.rect);
  }
  return footprint;
}

gfx::Rect AdwaitaWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect frame = frame_rect();
  return {frame.x0, frame.y0, frame.x1, 0};
}

gfx::Rect AdwaitaWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right, without gaps for the buttons the window does without
  float x = bar_width() - button_center;
  for (const Region other : buttons) {
    if (other == button) {
      break;
    }
    if (is_enabled(other)) {
      x -= button_distance;
    }
  }
  const float y = button_center - title_bar_height;
  const float half = button_size / 2;
  return {x - half, y - half, x + half, y + half};
}

gfx::Rect AdwaitaWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  const gfx::Size size = content_size();
  const gfx::Rect frame = frame_rect();
  // at most a third of a small content, which keeps its middle
  return {size.w - std::max(0.0F, std::min(resize_corner, size.w / 3)),
          size.h - std::max(0.0F, std::min(resize_corner, size.h / 3)),
          frame.x1 + resize_outside, frame.y1 + resize_outside};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
AdwaitaWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // strips along the outline and out into the shadow, squares at the
  // corners; the right bottom corner is resize_rect()
  const gfx::Rect frame = frame_rect();
  const float width = std::max(0.0F, frame.width());
  const float height = std::max(0.0F, frame.height());
  const float corner = std::min({resize_corner, width / 3, height / 3});
  const float out = resize_outside;
  const float in = outline_width;
  return {{.rect = {frame.x0 - out, frame.y0 + corner, frame.x0 + in,
                    frame.y1 - corner},
           .region = Region::left_border},
          {.rect = {frame.x1 - in, frame.y0 + corner, frame.x1 + out,
                    frame.y1 - corner},
           .region = Region::right_border},
          {.rect = {frame.x0 + corner, frame.y0 - out, frame.x1 - corner,
                    frame.y0 + in},
           .region = Region::top_border},
          {.rect = {frame.x0 + corner, frame.y1 - in, frame.x1 - corner,
                    frame.y1 + out},
           .region = Region::bottom_border},
          {.rect = {frame.x0 - out, frame.y0 - out, frame.x0 + corner,
                    frame.y0 + in},
           .region = Region::left_top_corner},
          {.rect = {frame.x1 - corner, frame.y0 - out, frame.x1 + out,
                    frame.y0 + in},
           .region = Region::right_top_corner},
          {.rect = {frame.x0 - out, frame.y1 - corner, frame.x0 + in,
                    frame.y1 + out},
           .region = Region::left_bottom_corner}};
}

Region AdwaitaWindowDecorator::region_at(gfx::Point where) const {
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

void AdwaitaWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void AdwaitaWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !frame.is_finite() || frame.is_empty()) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const float radius = has_title_bar() ? corner_radius : 0;
  const float bottom = bottom_radius();
  // the window's shape, grown by the outline where that is asked for
  const auto shape = [radius, bottom](const gfx::Rect& rect, float by) {
    const float above = radius > 0 ? radius + by : 0;
    const float below = bottom > 0 ? bottom + by : 0;
    return gfx::RRect{
        .rect = rect,
        .radii = {.tl = above, .tr = above, .br = below, .bl = below}};
  };

  // the shadow of the window inside its outline, not under the content
  const gfx::Size size = content_size();
  canvas.save();
  // but in the squares of its round corners, where the shadow shows
  for (const gfx::Rect& content :
       {gfx::Rect{0, 0, size.w, size.h - bottom},
        gfx::Rect{bottom, size.h - bottom, size.w - bottom, size.h}}) {
    if (!content.is_empty()) {
      canvas.clip_out_rect(content);
    }
  }
  const gfx::Rect inside = frame.inset_by_copy(outline_width, outline_width);
  draw_shadow(canvas, shape(inside.is_empty() ? frame : inside, 0),
              is_focus() ? active_shadow : inactive_shadow);
  canvas.restore();

  const gfx::RRect outer = shape(frame, outline_width);
  const Shade& line = is_focus() ? outline : inactive_outline;
  if (inside.is_empty()) {
    canvas.fill_rrect(outer, {.color = line.for_palette(palette)});
    return;
  }
  canvas.fill_ring(outer, shape(inside, 0),
                   {.color = line.for_palette(palette)});
  if (!has_title_bar()) {
    return;
  }

  const gfx::Rect bar{0, -title_bar_height, bar_width(), 0};
  canvas.fill_rrect(
      {.rect = bar, .radii = {.tl = radius, .tr = radius, .br = 0, .bl = 0}},
      {.color = palette.get(is_focus() ? ColorRole::window_tab
                                       : ColorRole::window_inactive_tab)});
  canvas.fill_rect(
      {bar.x0, -title_line, bar.x1, 0},
      {.color = palette.get(is_focus() ? ColorRole::window_border
                                       : ColorRole::window_inactive_border)});
  // a title bar wider than its content: the window goes on below it
  if (bar.x1 > size.w && size.h > 0) {
    canvas.save();
    canvas.clip_rect({std::max(0.0F, size.w), 0, bar.x1, size.h});
    canvas.fill_rrect(content_shape(),
                      {.color = palette.get(ColorRole::panel_background)});
    canvas.restore();
  }
  for (const Region button : buttons) {
    draw_button(context, button);
  }
  draw_title(context);
}

void AdwaitaWindowDecorator::draw_button(DrawContext& context,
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
    const float line = half - (symbol_stroke / 2);
    canvas.stroke_rect({x - line, y - line, x + line, y + line},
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

void AdwaitaWindowDecorator::draw_title(DrawContext& context) const {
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
  const std::string shown =
      system.string_width(title(), role) <= right - left
          ? title()
          : system.truncate(title(), right - left, text::TruncationMode::end,
                            role);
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

}  // namespace adwaitalook::details
