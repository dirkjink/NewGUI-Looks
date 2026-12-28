// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenmentlook/private/enlightenment_window_decorator.hpp>

#include <libenlightenmentlook/private/enlightenment_colors.hpp>
#include <libenlightenmentlook/private/enlightenment_control_look.hpp>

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
#include <string>
#include <vector>

namespace enlightenmentlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/enlightenment-look.md, "Window frame".
// There is no line around the window.
constexpr float title_bar_height = 23;

// The buttons are signs alone. Each takes a square as high as the title bar;
// the close button keeps some room from the others.
constexpr float button_size = 23;
constexpr float close_gap = 6;
constexpr float cross_half = 3.6F;
constexpr float sign_half = 2.5F;
constexpr float sign_line = 2;
// The sign of a button the mouse holds
constexpr Shade held_sign{.light = hex(0x303030), .dark = hex(0xDCDCDC)};

// The title stands this far left of the middle, between the window's icon and
// the buttons, and keeps clear of them by the margin.
constexpr float title_shift = 15;
constexpr float title_margin = 5;

// Where one takes the window to resize it: outside its edges, at its corners
// along both of them
constexpr float resize_outside = 5;
constexpr float resize_corner = 10;

constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// The sign of \a button in the middle of \a area.
void draw_sign(gfx::Canvas& canvas, Region button, const gfx::Rect& area,
               const gfx::Color& color) {
  const float x = (area.x0 + area.x1) / 2;
  const float y = (area.y0 + area.y1) / 2;
  const gfx::Paint paint{.color = color, .stroke_width = sign_line};
  if (button == Region::close_button) {
    for (const float slope : {1.0F, -1.0F}) {
      const auto line = std::to_array<gfx::Point>(
          {{x - cross_half, y - (slope * cross_half)},
           {x + cross_half, y + (slope * cross_half)}});
      canvas.stroke_polyline(line, false, paint);
    }
    return;
  }
  // an angle: up to make the window large, down to put it away
  const float rise = (button == Region::zoom_button ? -1.0F : 1.0F) * 1.25F;
  const auto angle = std::to_array<gfx::Point>(
      {{x - sign_half, y - rise}, {x, y + rise}, {x + sign_half, y - rise}});
  canvas.stroke_polyline(angle, false, paint);
}

}  // namespace

EnlightenmentWindowDecorator::EnlightenmentWindowDecorator(
    const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool EnlightenmentWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool EnlightenmentWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool EnlightenmentWindowDecorator::is_enabled(Region button) const {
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

int EnlightenmentWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float EnlightenmentWindowDecorator::buttons_width() const {
  const int count = button_count();
  const float gap =
      is_enabled(Region::close_button) && count > 1 ? close_gap : 0;
  return (static_cast<float>(count) * button_size) + gap;
}

float EnlightenmentWindowDecorator::bar_width() const {
  return std::max(content_size().w, buttons_width());
}

gfx::Rect EnlightenmentWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : 0;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {0, -top, width, size.h};
}

gfx::Rect EnlightenmentWindowDecorator::bounds() const {
  const gfx::Rect frame = frame_rect();
  if (!has_border()) {
    return frame;
  }
  // room for the larger one of the shadows, in whole pixels
  gfx::Rect bounds = frame;
  for (const Shadow& shadow : {active_shadow, inactive_shadow}) {
    const float reach = std::ceil(shadow.reach());
    bounds.x0 = std::min(bounds.x0, frame.x0 - reach);
    bounds.y0 = std::min(bounds.y0, std::floor(frame.y0 - reach + shadow.drop));
    bounds.x1 = std::max(bounds.x1, frame.x1 + reach);
    bounds.y1 = std::max(bounds.y1, std::ceil(frame.y1 + reach + shadow.drop));
  }
  return bounds;
}

std::vector<gfx::Rect> EnlightenmentWindowDecorator::footprint() const {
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

gfx::Rect EnlightenmentWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect frame = frame_rect();
  return {frame.x0, frame.y0, frame.x1, 0};
}

gfx::Rect EnlightenmentWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right, without gaps for the buttons the window does without
  float right = bar_width();
  for (const Region other : buttons) {
    if (other == button) {
      break;
    }
    if (is_enabled(other)) {
      right -= button_size + (other == Region::close_button ? close_gap : 0);
    }
  }
  return {right - button_size, -title_bar_height, right,
          button_size - title_bar_height};
}

gfx::Rect EnlightenmentWindowDecorator::resize_rect() const {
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
EnlightenmentWindowDecorator::resize_areas() const {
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

Region EnlightenmentWindowDecorator::region_at(gfx::Point where) const {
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

void EnlightenmentWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void EnlightenmentWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !frame.is_finite() || frame.is_empty()) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  // the shadow of the window, not under its content
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  draw_shadow(canvas, {.rect = frame, .radii = {}},
              is_focus() ? active_shadow : inactive_shadow);
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }

  const gfx::Rect bar = title_bar_rect();
  canvas.fill_rect(
      bar, {.color = palette.get(is_focus() ? ColorRole::window_tab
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

void EnlightenmentWindowDecorator::draw_button(DrawContext& context,
                                               Region button) const {
  const gfx::Rect area = button_rect(button);
  if (area.is_empty()) {
    return;
  }
  // the theme shows only that the mouse holds it
  const Palette& palette = context.palette;
  const gfx::Color rest = palette.get(
      is_focus() ? ColorRole::window_text : ColorRole::window_inactive_text);
  draw_sign(context.canvas, button, area,
            is_pressed(button) ? held_sign.for_palette(palette) : rest);
}

void EnlightenmentWindowDecorator::draw_title(DrawContext& context) const {
  if (title().empty()) {
    return;
  }
  const float left = title_margin;
  const float right = bar_width() - buttons_width() - title_margin;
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
  const text::FontHeight height = system.height(role);
  const float baseline =
      (-title_bar_height / 2) + ((height.ascent - height.descent) / 2);
  const float width = system.string_width(shown, role);
  const float x = std::clamp(((bar_width() - width) / 2) - title_shift, left,
                             std::max(left, right - width));
  system.shape(shown, role)
      .draw(context.canvas, {x, baseline},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
}

}  // namespace enlightenmentlook::details
