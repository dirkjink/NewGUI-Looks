// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libqtcurvelook/private/qtcurve_window_decorator.hpp>

#include <libqtcurvelook/private/qtcurve_colors.hpp>
#include <libqtcurvelook/private/qtcurve_control_look.hpp>
#include <libqtcurvelook/private/qtcurve_drawing.hpp>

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
#include <ranges>
#include <string>
#include <vector>

namespace qtcurvelook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/qtcurve-look.md, "Window frame".
constexpr float frame_width = 4;
constexpr float frame_radius = 6;
// The title bar, whose upper rows are lighter
constexpr float caption_height = 19;
constexpr float light_height = 10;
constexpr float light_factor = 1.193F;
// Its buttons are disks; the last one stands apart from the others
constexpr gfx::Size button_size{13, 13};
constexpr float button_gap = 4;
constexpr float last_gap = 20;
constexpr float button_inset = 3;
// The room beside the title
constexpr float title_room = 5;
// How far from the content outwards one can take hold of a window to resize it,
// and how far along the frame from a corner
constexpr float resize_width = 4;
constexpr float resize_corner = 16;

// from left to right
constexpr std::array buttons{Region::minimize_button, Region::zoom_button,
                             Region::close_button};

// The sign of a button in \a area, 7 x 7: a cross (close), a line (minimize)
// or a window (maximize).
void draw_sign(gfx::Canvas& canvas, const gfx::Rect& area, Region button,
               const gfx::Color& color) {
  const auto draw = [&](const gfx::Rect& part) {
    fill(canvas, part.offset_by_copy(area.x0, area.y0), color);
  };
  if (button == Region::minimize_button) {
    draw({0, 5, 7, 7});
    return;
  }
  if (button == Region::zoom_button) {
    draw({0, 0, 7, 2});
    draw({0, 2, 1, 6});
    draw({6, 2, 7, 6});
    draw({0, 6, 7, 7});
    return;
  }
  for (const gfx::Rect& part : std::to_array<gfx::Rect>({{0, 0, 2, 1},
                                                         {5, 0, 7, 1},
                                                         {0, 1, 3, 2},
                                                         {4, 1, 7, 2},
                                                         {1, 2, 6, 3},
                                                         {2, 3, 5, 4},
                                                         {1, 4, 6, 5},
                                                         {0, 5, 3, 6},
                                                         {4, 5, 7, 6},
                                                         {0, 6, 2, 7},
                                                         {5, 6, 7, 7}})) {
    draw(part);
  }
}

}  // namespace

QtCurveWindowDecorator::QtCurveWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool QtCurveWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool QtCurveWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool QtCurveWindowDecorator::is_shown(Region button) const {
  if (!has_title_bar()) {
    return false;
  }
  const bool small = window_look() == WindowLook::floating;
  switch (button) {
    case Region::close_button:
      return is_closable();
    case Region::minimize_button:
      return !small && is_minimizable();
    case Region::zoom_button:
      return !small && is_zoomable();
    default:
      return false;
  }
}

float QtCurveWindowDecorator::bar_width() const {
  const auto shown = std::ranges::count_if(
      buttons, [this](Region button) { return is_shown(button); });
  return std::max(
      content_size().w,
      (static_cast<float>(shown) * (button_size.w + button_gap)) + last_gap);
}

float QtCurveWindowDecorator::edge() const {
  return window_look() == WindowLook::bordered ? line_width : frame_width;
}

gfx::Rect QtCurveWindowDecorator::box_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float side = edge();
  const float top = has_title_bar() ? caption_height : side;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-side, -top, width + side, size.h + side};
}

gfx::Rect QtCurveWindowDecorator::bounds() const {
  gfx::Rect bounds = box_rect();
  if (!has_border()) {
    return bounds;
  }
  if (is_resizable()) {
    // where one takes hold of a thin line, there is room outside it
    const float outside = std::max(0.0F, resize_width - edge());
    bounds = bounds.inset_by_copy(-outside, -outside);
  }
  return bounds;
}

std::vector<gfx::Rect> QtCurveWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = box_rect();
  const float bottom = std::max(0.0F, content_size().h);
  std::vector<gfx::Rect> footprint{
      {frame.x0, frame.y0, frame.x1, 0},
      {frame.x0, 0, 0, bottom},
      {std::max(0.0F, content_size().w), 0, frame.x1, bottom},
      {frame.x0, bottom, frame.x1, frame.y1}};
  for (const ResizeArea& area : resize_areas()) {
    footprint.push_back(area.rect);
  }
  return footprint;
}

gfx::Rect QtCurveWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // its upper rows and its ends resize the window like the frame
  return {0, button_inset - caption_height, bar_width(), 0};
}

gfx::Rect QtCurveWindowDecorator::bar_rect() const {
  const gfx::Rect frame = box_rect();
  return {frame.x0, frame.y0, frame.x1, 0};
}

gfx::Rect QtCurveWindowDecorator::button_rect(Region button) const {
  if (!is_shown(button)) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect bar = bar_rect();
  float right = bar.x1 - button_inset;
  // those further to the right come first
  for (const Region other : std::views::reverse(buttons)) {
    if (other == button) {
      break;
    }
    if (is_shown(other)) {
      right -= button_size.w +
               (other == Region::close_button ? last_gap : button_gap);
    }
  }
  const float top = bar.y0 + button_inset;
  return {right - button_size.w, top, right, top + button_size.h};
}

gfx::Rect QtCurveWindowDecorator::caption_rect() const {
  gfx::Rect area = bar_rect();
  for (const Region button : buttons) {
    if (is_shown(button)) {
      area.x1 = std::min(area.x1, button_rect(button).x0);
    }
  }
  return area;
}

gfx::Rect QtCurveWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // the corner of the frame; resize_areas() has what is beside it
  const gfx::Rect outside = bounds();
  const gfx::Rect frame = box_rect();
  return {frame.x1 - edge(), frame.y1 - edge(), outside.x1, outside.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
QtCurveWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame, whose ends resize by the corner
  const gfx::Rect frame = box_rect();
  const gfx::Rect outside = bounds();
  const float corner = std::max(
      0.0F, std::min({resize_corner, frame.width() / 3, frame.height() / 3}));
  const float left = frame.x0 + edge();
  const float right = frame.x1 - edge();
  // the last button of a title bar reaches into the frame
  const float beside = has_title_bar() ? frame.x1 - button_inset : right;
  const float top = frame.y0 + (has_title_bar() ? button_inset : edge());
  const float bottom = frame.y1 - edge();
  const float from_x = frame.x0 + corner;
  const float to_x = frame.x1 - corner;
  const float from_y = frame.y0 + corner;
  const float to_y = frame.y1 - corner;
  return {
      {.rect = {outside.x0, from_y, left, to_y}, .region = Region::left_border},
      {.rect = {right, from_y, outside.x1, to_y},
       .region = Region::right_border},
      {.rect = {from_x, outside.y0, to_x, top}, .region = Region::top_border},
      {.rect = {from_x, bottom, to_x, outside.y1},
       .region = Region::bottom_border},
      {.rect = {outside.x0, outside.y0, from_x, top},
       .region = Region::left_top_corner},
      {.rect = {outside.x0, top, left, from_y},
       .region = Region::left_top_corner},
      {.rect = {to_x, outside.y0, outside.x1, top},
       .region = Region::right_top_corner},
      {.rect = {beside, top, outside.x1, from_y},
       .region = Region::right_top_corner},
      {.rect = {outside.x0, bottom, from_x, outside.y1},
       .region = Region::left_bottom_corner},
      {.rect = {outside.x0, to_y, left, bottom},
       .region = Region::left_bottom_corner},
      {.rect = {to_x, bottom, outside.x1, outside.y1},
       .region = Region::right_bottom_corner},
      {.rect = {right, to_y, outside.x1, bottom},
       .region = Region::right_bottom_corner}};
}

Region QtCurveWindowDecorator::region_at(gfx::Point where) const {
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

void QtCurveWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void QtCurveWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = box_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  draw_frame(context);
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }
  draw_caption(context);
  for (const Region button : buttons) {
    draw_button(context, button);
  }
}

gfx::Color QtCurveWindowDecorator::frame_color(const Palette& palette) const {
  return over(palette.get(is_focus() ? ColorRole::window_tab
                                     : ColorRole::window_inactive_tab),
              theme_of(palette).panel);
}

void QtCurveWindowDecorator::draw_frame(DrawContext& context) const {
  gfx::Canvas& canvas = context.canvas;
  gfx::Rect box = box_rect();
  const gfx::Color color = frame_color(context.palette);
  if (edge() < frame_width) {
    draw_lines(canvas, box, shade(color, factor::line));
    return;
  }
  // one color, which gets lighter towards the upper edge
  const gfx::Radii radii = gfx::Radii::uniform(frame_radius);
  fill_round(canvas, box, radii, {.color = color});
  if (has_title_bar()) {
    const gfx::Rect upper{box.x0, box.y0, box.x1, box.y0 + light_height};
    canvas.save();
    canvas.clip_rrect({.rect = box, .radii = radii});
    fill(canvas, upper, face_paint(upper, face_of(color, light_factor, 1)));
    canvas.restore();
  }
  // where the content is narrower than the buttons
  fill(canvas, {0, 0, bar_width(), content_size().h},
       theme_of(context.palette).panel);
}

void QtCurveWindowDecorator::draw_button(DrawContext& context,
                                         Region button) const {
  const gfx::Rect cell = button_rect(button);
  if (!has_area(cell)) {
    return;
  }
  const bool pressed = is_pressed(button);
  const bool hovered = hover() == button;
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color color = frame_color(context.palette);
  const auto disk = [&canvas](const gfx::Rect& rect, const gfx::Paint& paint) {
    fill_round(canvas, rect, gfx::Radii::uniform(rect.width() / 2), paint);
  };
  // a disk with a dark line, darker below; nearly one color while it is held
  Face face = face_of(color, 1.07F, 0.92F);
  if (pressed) {
    face = face_of(color, 0.85F, 0.81F);
  } else if (hovered) {
    face = face_of(color, 1.11F, 0.96F);
  }
  disk(cell, {.color = shade(color, factor::line)});
  const gfx::Rect inside = cell.inset_by_copy(line_width, line_width);
  disk(inside, face_paint(inside, face));
  // the sign is fainter than the title until the mouse is over it
  constexpr float faint = 0.65F;
  constexpr float fainter = 0.35F;
  constexpr float sign_at = 3;
  gfx::Color sign = context.palette.get(
      is_focus() ? ColorRole::window_text : ColorRole::window_inactive_text);
  if (!hovered && !pressed) {
    sign = sign.with_alpha(is_focus() ? faint : fainter);
  } else if (button == Region::close_button && !pressed) {
    sign = hex(0xBE5252);
  }
  const float by = sign_at + (pressed ? line_width : 0);
  draw_sign(canvas, cell.offset_by_copy(by, by), button, sign);
}

void QtCurveWindowDecorator::draw_caption(DrawContext& context) const {
  const gfx::Rect area =
      caption_rect().inset_by_copy(edge() + title_room, line_width);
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
  // in the middle of the window, or as near to it as the buttons let it
  const float width = system.string_width(shown, role);
  const gfx::Rect bar = bar_rect();
  const float middle = std::round(((bar.x0 + bar.x1) - width) / 2);
  const float x = std::max(area.x0, std::min(middle, area.x1 - width));
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(canvas, {x, std::round(baseline)},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace qtcurvelook::details
