// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnumixlook/private/numix_window_decorator.hpp>

#include <libnumixlook/private/numix_colors.hpp>
#include <libnumixlook/private/numix_control_look.hpp>
#include <libnumixlook/private/numix_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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
#include <cmath>
#include <string>
#include <vector>

namespace numixlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/numix-look.md, "Window frame".
// Without the line around the window, which lies outside the frame's rectangle
constexpr float title_bar_height = 26;
constexpr float window_radius = 1;
// around the window, with and without the focus
constexpr gfx::Color window_line = menu_fill;
constexpr Shadow window_shadow{
    .drop = 0, .blur = 14, .spread = 6, .opacity = 0.169F};
constexpr Shadow inactive_shadow{
    .drop = 0, .blur = 13, .spread = 4, .opacity = 0.187F};

// The buttons: signs 7 wide, of lines 2 wide
constexpr float button_size = 23;
constexpr float button_center = 16.5F;
constexpr float button_middle = 12.5F;
constexpr float button_distance = 27;
constexpr gfx::Color sign_rest = hex(0xDDDDDD);
constexpr gfx::Color sign_inactive = hex(0xAAAAAA);
constexpr float sign_pressed = 0.79F;  // the accent's tone
constexpr float sign_half = 3.5F;
constexpr float sign_line = 2;
constexpr float cross_half = 2.8F;
constexpr float cross_line = 2.3F;

constexpr float title_margin = 6;

// Where one takes the window to resize it: outside its edges, at its corners
// along both of them
constexpr float resize_outside = 5;
constexpr float resize_corner = 10;

constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// The sign of \a button in the middle of \a area.
void draw_button_sign(gfx::Canvas& canvas, Region button, const gfx::Rect& area,
                      const gfx::Color& color) {
  const float x = (area.x0 + area.x1) / 2;
  const float y = (area.y0 + area.y1) / 2;
  if (button == Region::minimize_button) {
    // half a pixel below the middle: it is an even number of pixels high
    const float top = y + 0.5F - (sign_line / 2);
    canvas.fill_rect({x - sign_half, top, x + sign_half, top + sign_line},
                     {.color = color});
    return;
  }
  if (button == Region::zoom_button) {
    const gfx::Rect outer{x - sign_half, y - sign_half, x + sign_half,
                          y + sign_half};
    canvas.fill_ring(
        {.rect = outer, .radii = {}},
        {.rect = outer.inset_by_copy(sign_line, sign_line), .radii = {}},
        {.color = color});
    return;
  }
  for (const float turn : {1.0F, -1.0F}) {
    const auto line =
        std::to_array<gfx::Point>({{x - cross_half, y - (turn * cross_half)},
                                   {x + cross_half, y + (turn * cross_half)}});
    canvas.stroke_polyline(line, false,
                           {.color = color, .stroke_width = cross_line});
  }
}

}  // namespace

NumixWindowDecorator::NumixWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool NumixWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool NumixWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool NumixWindowDecorator::is_enabled(Region button) const {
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

int NumixWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float NumixWindowDecorator::bar_width() const {
  const int count = button_count();
  const float needed =
      count == 0 ? 0
                 : (2 * button_center) +
                       (static_cast<float>(count - 1) * button_distance);
  return std::max(content_size().w, needed);
}

gfx::Rect NumixWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : 0;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {0, -top, width, size.h};
}

gfx::Rect NumixWindowDecorator::bounds() const {
  const gfx::Rect frame = frame_rect();
  if (!has_border()) {
    return frame;
  }
  const float reach = std::ceil(window_shadow.reach()) + line_width;
  return frame.inset_by_copy(-reach, -reach);
}

std::vector<gfx::Rect> NumixWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  std::vector<gfx::Rect> footprint;
  if (const gfx::Rect bar = title_bar_rect(); !bar.is_empty()) {
    footprint.push_back(bar);
  }
  if (const gfx::Rect corner = resize_rect(); !corner.is_empty()) {
    footprint.push_back(corner);
  }
  for (const ResizeArea& area : resize_areas()) {
    footprint.push_back(area.rect);
  }
  return footprint;
}

gfx::Rect NumixWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect frame = frame_rect();
  return {frame.x0, frame.y0, frame.x1, 0};
}

gfx::Rect NumixWindowDecorator::button_rect(Region button) const {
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
  const float y = button_middle - title_bar_height;
  const float half = button_size / 2;
  return {x - half, y - half, x + half, y + half};
}

gfx::Rect NumixWindowDecorator::resize_rect() const {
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
NumixWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // strips along the edges, out in the shadow, squares at the corners; the
  // right bottom corner is resize_rect()
  const gfx::Rect frame = frame_rect();
  const float width = std::max(0.0F, frame.width());
  const float height = std::max(0.0F, frame.height());
  const float corner = std::min({resize_corner, width / 3, height / 3});
  const float out = resize_outside;
  return {
      {.rect = {frame.x0 - out, frame.y0 + corner, frame.x0, frame.y1 - corner},
       .region = Region::left_border},
      {.rect = {frame.x1, frame.y0 + corner, frame.x1 + out, frame.y1 - corner},
       .region = Region::right_border},
      {.rect = {frame.x0 + corner, frame.y0 - out, frame.x1 - corner, frame.y0},
       .region = Region::top_border},
      {.rect = {frame.x0 + corner, frame.y1, frame.x1 - corner, frame.y1 + out},
       .region = Region::bottom_border},
      {.rect = {frame.x0 - out, frame.y0 - out, frame.x0 + corner, frame.y0},
       .region = Region::left_top_corner},
      {.rect = {frame.x1 - corner, frame.y0 - out, frame.x1 + out, frame.y0},
       .region = Region::right_top_corner},
      {.rect = {frame.x0 - out, frame.y1 - corner, frame.x0, frame.y1 + out},
       .region = Region::left_bottom_corner}};
}

Region NumixWindowDecorator::region_at(gfx::Point where) const {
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
  // the window's edges are in resize_areas(), outside it
  return Region::none;
}

void NumixWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void NumixWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !frame.is_finite() || frame.is_empty()) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  // the window's shape: round above, square below
  const float radius = has_title_bar() ? window_radius : 0;
  const gfx::Radii radii{.tl = radius, .tr = radius, .br = 0, .bl = 0};

  // the shadow of the window, not under its content
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  const float outer = radius > 0 ? radius + line_width : 0;
  const gfx::RRect outline{
      .rect = frame.inset_by_copy(-line_width, -line_width),
      .radii = {.tl = outer, .tr = outer, .br = 0, .bl = 0}};
  const gfx::RRect window{.rect = frame, .radii = radii};
  draw_shadow(canvas, outline, is_focus() ? window_shadow : inactive_shadow);
  canvas.restore();
  canvas.fill_ring(outline, window, {.color = window_line});
  if (!has_title_bar()) {
    return;
  }

  const gfx::Rect bar = title_bar_rect();
  canvas.fill_rrect(
      {.rect = bar, .radii = radii},
      {.color = palette.get(is_focus() ? ColorRole::window_tab
                                       : ColorRole::window_inactive_tab)});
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

void NumixWindowDecorator::draw_button(DrawContext& context,
                                       Region button) const {
  const gfx::Rect area = button_rect(button);
  if (area.is_empty()) {
    return;
  }
  // every sign in the accent under the mouse
  gfx::Color sign = is_focus() ? sign_rest : sign_inactive;
  if (is_pressed(button) || hover() == button) {
    sign = legible_on(accent_of(context.palette), window_line);
  }
  if (is_pressed(button)) {
    sign = toned(sign, sign_pressed);
  }
  draw_button_sign(context.canvas, button, area, sign);
}

void NumixWindowDecorator::draw_title(DrawContext& context) const {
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
      button_middle - title_bar_height + ((height.ascent - height.descent) / 2);
  system.shape(shown, role)
      .draw(context.canvas, {x, baseline},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
}

}  // namespace numixlook::details
