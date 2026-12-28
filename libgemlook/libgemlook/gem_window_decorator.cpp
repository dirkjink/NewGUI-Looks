// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgemlook/private/gem_window_decorator.hpp>

#include <libgemlook/private/gem_colors.hpp>
#include <libgemlook/private/gem_control_look.hpp>
#include <libgemlook/private/gem_drawing.hpp>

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
#include <cstdint>
#include <string>
#include <vector>

namespace gemlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/gem-look.md, "Window frame".
// The black line around the window and below the title bar
constexpr float frame_line = line_width;
// The title bar with the line below it, and one of its buttons with the double
// line beside it
constexpr float caption_height = 18;
constexpr float cell_width = 19;
constexpr float cell_line = 2;
// What the pattern of the title bar leaves free beside the title
constexpr float title_room = 8;
// The frame of a dialog: a line, a gap, and a thick line
constexpr float dialog_gap = 2;
constexpr float dialog_line = 2;
constexpr float dialog_frame = frame_line + dialog_gap + dialog_line;
// The box at the corner of a document window, as wide as a scroll bar
constexpr float corner_size = 19;
// The signs on the buttons
constexpr std::int32_t sign_width = 7;
constexpr std::int32_t sign_height = 11;
// How far outside the frame, and how far along it from a corner, one can take
// hold of the window to resize it
constexpr float resize_outside = 4;
constexpr float resize_corner = 20;

// from the left end of the title bar on, the last two at its right end
constexpr std::array buttons{Region::close_button, Region::minimize_button,
                             Region::zoom_button};

// How far the lines in the sign of \a button are from its middle in \a row, in
// pixels; the sign that resizes and the one that minimizes have others.
std::int32_t spread_of(Region button, std::int32_t row) {
  constexpr std::int32_t half = sign_width / 2;
  constexpr std::int32_t middle = sign_height / 2;
  // from the middle row on, rounded
  const std::int32_t away = row < middle ? middle - row : row - middle;
  const std::int32_t cross = ((away * half * 2) + middle) / (2 * middle);
  return button == Region::close_button ? cross : half - cross;
}

// The sign of a button in the middle of \a cell: a black box, on which white
// lines are a cross (close), a diamond (maximize), one from corner to corner
// (resize) or a bar below (minimize).
void draw_sign(gfx::Canvas& canvas, const gfx::Rect& cell, Region button,
               const gfx::Color& dark, const gfx::Color& light) {
  const gfx::Rect box = box_in(
      cell, {static_cast<float>(sign_width), static_cast<float>(sign_height)});
  if (box.width() < sign_width || box.height() < sign_height) {
    return;
  }
  fill(canvas, box, dark);
  const auto dot = [&](std::int32_t column, std::int32_t row) {
    const float x = box.x0 + static_cast<float>(column);
    const float y = box.y0 + static_cast<float>(row);
    fill(canvas, {x, y, x + 1, y + 1}, light);
  };
  if (button == Region::minimize_button) {
    constexpr float inset = 1;
    constexpr float height = 2;
    fill(canvas,
         {box.x0 + inset, box.y1 - inset - height, box.x1 - inset,
          box.y1 - inset},
         light);
    return;
  }
  if (button == Region::right_bottom_corner) {
    for (std::int32_t column = 0; column < sign_width; column++) {
      dot(column, sign_height - 2 - column);
    }
    return;
  }
  for (std::int32_t row = 0; row < sign_height; row++) {
    const std::int32_t spread = spread_of(button, row);
    dot((sign_width / 2) - spread, row);
    if (spread > 0) {
      dot((sign_width / 2) + spread, row);
    }
  }
}

}  // namespace

GemWindowDecorator::GemWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool GemWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool GemWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool GemWindowDecorator::is_shown(Region button) const {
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

float GemWindowDecorator::bar_width() const {
  const auto shown = std::ranges::count_if(
      buttons, [this](Region button) { return is_shown(button); });
  return std::max(content_size().w, static_cast<float>(shown) * cell_width);
}

float GemWindowDecorator::edge() const {
  return window_look() == WindowLook::modal ? dialog_frame : frame_line;
}

gfx::Rect GemWindowDecorator::box_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float side = edge();
  const float top = has_title_bar() ? side + caption_height : side;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-side, -top, width + side, size.h + side};
}

gfx::Rect GemWindowDecorator::bounds() const {
  gfx::Rect bounds = box_rect();
  if (!has_border()) {
    return bounds;
  }
  if (is_resizable()) {
    // with the strips around it that resize, in which nothing but the shadow
    // is drawn
    return bounds.inset_by_copy(-resize_outside, -resize_outside);
  }
  if (has_title_bar()) {
    bounds.x1 += shadow_width;
    bounds.y1 += shadow_width;
  }
  return bounds;
}

std::vector<gfx::Rect> GemWindowDecorator::footprint() const {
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
  if (has_title_bar()) {
    // the shadow, which begins a pixel from the corner
    footprint.emplace_back(frame.x1, frame.y0 + line_width,
                           frame.x1 + shadow_width, frame.y1 + shadow_width);
    footprint.emplace_back(frame.x0 + line_width, frame.y1, frame.x1,
                           frame.y1 + shadow_width);
  }
  if (const gfx::Rect corner = resize_rect(); !corner.is_empty()) {
    footprint.push_back(corner);
  }
  for (const ResizeArea& area : resize_areas()) {
    footprint.push_back(area.rect);
  }
  return footprint;
}

gfx::Rect GemWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // with the line below it
  return {0, -caption_height, bar_width(), 0};
}

gfx::Rect GemWindowDecorator::button_rect(Region button) const {
  if (!is_shown(button)) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect bar = title_bar_rect();
  if (button == Region::close_button) {
    return {bar.x0, bar.y0, bar.x0 + cell_width, bar.y1};
  }
  const float right =
      button == Region::minimize_button && is_shown(Region::zoom_button)
          ? bar.x1 - cell_width
          : bar.x1;
  return {right - cell_width, bar.y0, right, bar.y1};
}

gfx::Rect GemWindowDecorator::caption_rect() const {
  gfx::Rect area = title_bar_rect();
  for (const Region button : buttons) {
    if (!is_shown(button)) {
      continue;
    }
    const gfx::Rect cell = button_rect(button);
    if (button == Region::close_button) {
      area.x0 = cell.x1;
    } else {
      area.x1 = std::min(area.x1, cell.x0);
    }
  }
  return area;
}

gfx::Rect GemWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect frame = box_rect();
  const gfx::Size size = content_size();
  // in a very small window it would cover what is in the middle
  constexpr float least = 2 * corner_size;
  if (window_look() == WindowLook::document && size.w > least &&
      size.h > least) {
    // the box where the scroll bars meet; it covers the content
    return {size.w - corner_size, size.h - corner_size, size.w, size.h};
  }
  return {frame.x1 - frame_line, frame.y1 - frame_line,
          frame.x1 + resize_outside, frame.y1 + resize_outside};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
GemWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // strips along the line around the window and outside it, whose ends resize
  // by the corner
  const gfx::Rect frame = box_rect();
  const gfx::Rect outside =
      frame.inset_by_copy(-resize_outside, -resize_outside);
  const float corner = std::max(
      0.0F, std::min({resize_corner, frame.width() / 3, frame.height() / 3}));
  const float left = frame.x0 + frame_line;
  const float right = frame.x1 - frame_line;
  const float top = frame.y0 + frame_line;
  const float bottom = frame.y1 - frame_line;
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
      {.rect = {right, top, outside.x1, from_y},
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

Region GemWindowDecorator::region_at(gfx::Point where) const {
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

void GemWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void GemWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = box_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Inks inks = frame_inks(context.palette);
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  if (has_title_bar()) {
    draw_shadow(canvas, frame, inks.ink);
  }
  // white where the content is narrower than the buttons, too
  gfx::Rect inside = frame;
  draw_box(canvas, inside, inks.ink, inks.paper);
  if (window_look() == WindowLook::modal) {
    inside = inside.inset_by_copy(dialog_gap, dialog_gap);
    draw_lines(canvas, inside, inks.ink, ngui::look::all_borders, dialog_line);
  }
  canvas.restore();
  const gfx::Color sign =
      is_focus() ? inks.ink
                 : context.palette.get(ColorRole::window_inactive_text);
  if (gfx::Rect corner = resize_rect();
      has_area(corner) && corner.x1 <= size.w) {
    draw_box(canvas, corner, inks.ink, inks.paper);
    draw_sign(canvas, corner, Region::right_bottom_corner, sign, inks.paper);
  }
  if (!has_title_bar()) {
    return;
  }
  const gfx::Rect bar = title_bar_rect();
  fill(canvas, {bar.x0, bar.y1 - frame_line, bar.x1, bar.y1}, inks.ink);
  draw_caption(context, inks);
  for (const Region button : buttons) {
    draw_button(context, inks, sign, button);
  }
}

Inks GemWindowDecorator::frame_inks(const Palette& palette) const {
  return inks_from(palette.get(is_focus() ? ColorRole::window_tab
                                          : ColorRole::window_inactive_tab),
                   palette.get(is_focus() ? ColorRole::window_border
                                          : ColorRole::window_inactive_border));
}

void GemWindowDecorator::draw_button(DrawContext& context, const Inks& inks,
                                     const gfx::Color& sign,
                                     Region button) const {
  const gfx::Rect cell = button_rect(button);
  if (!has_area(cell)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  // the double line at the side of the title
  const bool first = button == Region::close_button;
  const gfx::Rect piece{first ? cell.x0 : cell.x0 + cell_line, cell.y0,
                        first ? cell.x1 - cell_line : cell.x1,
                        cell.y1 - frame_line};
  const float line = first ? piece.x1 : cell.x0;
  fill(canvas, {line, cell.y0, line + cell_line, piece.y1}, inks.ink);
  // pressed, it exchanges black and white
  const bool pressed = is_pressed(button);
  fill(canvas, piece, pressed ? inks.ink : inks.paper);
  draw_sign(canvas, piece, button, pressed ? inks.paper : sign,
            pressed ? inks.ink : inks.paper);
}

void GemWindowDecorator::draw_caption(DrawContext& context,
                                      const Inks& inks) const {
  gfx::Rect area = caption_rect();
  area.y1 -= frame_line;
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  if (is_focus()) {
    draw_pattern(canvas, area, inks.paper, inks.gray);
  }
  const float room = area.width() - (2 * title_room);
  if (title().empty() || !(room > 0)) {
    return;
  }
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
  const std::string shown =
      system.string_width(title(), role) <= room
          ? title()
          : system.truncate(title(), room, text::TruncationMode::end, role);
  const text::FontHeight height = system.height(role);
  const float width = std::ceil(system.string_width(shown, role));
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  const float start =
      area.x0 + std::max(title_room, std::floor((area.width() - width) / 2));
  canvas.save();
  canvas.clip_rect(area);
  fill(canvas,
       {start - title_room, area.y0, start + width + title_room, area.y1},
       inks.paper);
  system.shape(shown, role)
      .draw(
          canvas, {start, std::round(baseline)},
          {.color = palette.get(is_focus() ? ColorRole::window_text
                                           : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace gemlook::details
