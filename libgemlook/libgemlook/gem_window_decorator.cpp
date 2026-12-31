// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgemlook/private/gem_window_decorator.hpp>

#include <libgemlook/private/gem_colors.hpp>
#include <libgemlook/private/gem_control_look.hpp>
#include <libgemlook/private/gem_drawing.hpp>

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

// All sizes and colors: docs/looks/gem-look.md, "Window frame".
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
    : lookcommon::WindowFrame(text,
                              {.order = buttons, .small_only_closes = true}) {}

float GemWindowDecorator::bar_width() const {
  const int shown = button_count();
  return std::max(content_size().w, static_cast<float>(shown) * cell_width);
}

float GemWindowDecorator::edge() const {
  return window_look() == WindowLook::modal ? dialog_frame : frame_line;
}

gfx::Insets GemWindowDecorator::edges() const {
  const float side = edge();
  const float top = has_title_bar() ? side + caption_height : side;
  return {.left = side, .top = top, .right = side, .bottom = side};
}

gfx::Rect GemWindowDecorator::bounds() const {
  gfx::Rect bounds = frame_rect();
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
  const gfx::Rect frame = frame_rect();
  std::vector<gfx::Rect> footprint = sides(content_size().w);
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
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect bar = title_bar_rect();
  if (button == Region::close_button) {
    return {bar.x0, bar.y0, bar.x0 + cell_width, bar.y1};
  }
  const float right =
      button == Region::minimize_button && is_enabled(Region::zoom_button)
          ? bar.x1 - cell_width
          : bar.x1;
  return {right - cell_width, bar.y0, right, bar.y1};
}

gfx::Rect GemWindowDecorator::caption_rect() const {
  gfx::Rect area = title_bar_rect();
  for (const Region button : buttons) {
    if (!is_enabled(button)) {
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
  const gfx::Rect frame = frame_rect();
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
  // strips along the line around the window and outside it, whose ends resize
  // by the corner
  return resize_strips({.left = frame_line,
                        .top = frame_line,
                        .right = frame_line,
                        .bottom = frame_line},
                       corner_within(resize_corner, 0, 3), resize_outside);
}

void GemWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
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
  const std::string shown = fitted_title(system, role, room);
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
