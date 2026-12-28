// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libworkbenchlook/private/workbench_window_decorator.hpp>

#include <libworkbenchlook/private/workbench_colors.hpp>
#include <libworkbenchlook/private/workbench_control_look.hpp>
#include <libworkbenchlook/private/workbench_drawing.hpp>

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

namespace workbenchlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/workbench-look.md, "Window frame".
// The frame: an edge outside, the color, and an edge inside
constexpr float border_width = 4;
// The title bar and its buttons, with both of their lines
constexpr float caption_height = 20;
constexpr float cell_width = 20;
constexpr float title_margin = 4;
// The button at the corner of a document window, as wide as a scroll bar
constexpr float corner_size = 18;
// The signs on the buttons
constexpr float sign_size = 11;
// How far along the frame from a corner one can take hold of it
constexpr float resize_corner = 20;

// from the left end of the title bar on, the last two at its right end
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// The colors of the signs.
struct Signs {
  gfx::Color line{};
  gfx::Color light{};
};

Signs signs_of(const Palette& palette, const Shades& shades) {
  return {.line = shades.dark,
          .light = palette.get(ColorRole::scroll_bar_thumb)};
}

// A box with a line around it.
void draw_box(gfx::Canvas& canvas, const gfx::Rect& rect,
              const gfx::Color& line, const gfx::Color& inside) {
  gfx::Rect area = rect;
  draw_lines(canvas, area, line);
  fill(canvas, area, inside);
}

// The upright box of the button that closes.
void draw_close_sign(gfx::Canvas& canvas, const gfx::Rect& area,
                     const Signs& signs) {
  constexpr float width = 4;
  draw_box(canvas, box_in(area, {width, sign_size}), signs.line, signs.light);
}

// The button that maximizes: a window, and the small one it was in its corner,
// each with its color inside.
void draw_zoom_sign(gfx::Canvas& canvas, const gfx::Rect& area,
                    const gfx::Color& line, const gfx::Color& large_color,
                    const gfx::Color& small_color) {
  constexpr float small = 6;
  const gfx::Rect box = box_in(area, {sign_size, sign_size});
  draw_box(canvas, box, line, large_color);
  draw_box(canvas,
           {box.x0, box.y0, std::min(box.x0 + small, box.x1),
            std::min(box.y0 + small, box.y1)},
           line, small_color);
}

// Two windows, one before the other.
void draw_depth_sign(gfx::Canvas& canvas, const gfx::Rect& area,
                     const Signs& signs, const gfx::Color& behind) {
  constexpr float window = 7;
  const gfx::Rect box = box_in(area, {sign_size, sign_size});
  draw_box(canvas,
           {box.x0, box.y0, std::min(box.x0 + window, box.x1),
            std::min(box.y0 + window, box.y1)},
           signs.line, behind);
  draw_box(canvas,
           {std::max(box.x1 - window, box.x0),
            std::max(box.y1 - window, box.y0), box.x1, box.y1},
           signs.line, signs.light);
}

// The triangle of the button that resizes, which points into the corner.
void draw_size_sign(gfx::Canvas& canvas, const gfx::Rect& area,
                    const Signs& signs) {
  constexpr std::int32_t lines = 9;
  constexpr auto size = static_cast<float>(lines);
  const gfx::Rect box = box_in(area, {size, size});
  for (std::int32_t i = 0; i < lines; i++) {
    const auto row = static_cast<float>(i);
    const float y = box.y0 + row;
    const float left = box.x1 - 1 - row;
    fill(canvas, {left, y, box.x1, y + 1}, signs.line);
    if (i + 1 < lines) {
      fill(canvas, {left + 1, y, box.x1 - 1, y + 1}, signs.light);
    }
  }
}

}  // namespace

WorkbenchWindowDecorator::WorkbenchWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool WorkbenchWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool WorkbenchWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool WorkbenchWindowDecorator::is_shown(Region button) const {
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

float WorkbenchWindowDecorator::content_width() const {
  // the title bar reaches over the frame at both sides
  const auto shown = std::ranges::count_if(
      buttons, [this](Region button) { return is_shown(button); });
  const float needed =
      has_title_bar()
          ? (static_cast<float>(shown) * cell_width) - (2 * border_width)
          : 0;
  return std::max(content_size().w, needed);
}

gfx::Rect WorkbenchWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? caption_height : border_width;
  return {-border_width, -top, content_width() + border_width,
          size.h + border_width};
}

gfx::Rect WorkbenchWindowDecorator::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> WorkbenchWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = frame_rect();
  const float bottom = std::max(0.0F, content_size().h);
  std::vector<gfx::Rect> footprint{
      {frame.x0, frame.y0, frame.x1, 0},
      {frame.x0, 0, 0, bottom},
      {std::max(0.0F, content_size().w), 0, frame.x1, bottom},
      {frame.x0, bottom, frame.x1, frame.y1}};
  if (const gfx::Rect corner = resize_rect(); !corner.is_empty()) {
    footprint.push_back(corner);
  }
  return footprint;
}

gfx::Rect WorkbenchWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // with its lines, over the whole frame
  const gfx::Rect frame = frame_rect();
  return {frame.x0, frame.y0, frame.x1, 0};
}

gfx::Rect WorkbenchWindowDecorator::button_rect(Region button) const {
  if (!is_shown(button)) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect bar = title_bar_rect();
  if (button == Region::close_button) {
    return {bar.x0, bar.y0, bar.x0 + cell_width, bar.y1};
  }
  const float right =
      button == Region::zoom_button && is_shown(Region::minimize_button)
          ? bar.x1 - cell_width
          : bar.x1;
  return {right - cell_width, bar.y0, right, bar.y1};
}

gfx::Rect WorkbenchWindowDecorator::caption_rect() const {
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

gfx::Rect WorkbenchWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect frame = frame_rect();
  const gfx::Size size = content_size();
  // in a very small window it would cover what is in the middle
  constexpr float least = 2 * corner_size;
  if (window_look() == WindowLook::document && size.w > least &&
      size.h > least) {
    // the button where the scroll bars meet; it covers the content
    return {size.w - corner_size, size.h - corner_size, size.w, size.h};
  }
  return {frame.x1 - border_width, frame.y1 - border_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
WorkbenchWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame, whose ends resize by the corner; above the title bar its line
  const gfx::Rect frame = frame_rect();
  const float corner = std::max(
      0.0F, std::min({resize_corner, frame.width() / 3, frame.height() / 3}));
  const float left = frame.x0 + border_width;
  const float right = frame.x1 - border_width;
  const float top = frame.y0 + (has_title_bar() ? edge_width : border_width);
  const float bottom = frame.y1 - border_width;
  const float from_x = frame.x0 + corner;
  const float to_x = frame.x1 - corner;
  const float from_y = frame.y0 + corner;
  const float to_y = frame.y1 - corner;
  return {
      {.rect = {frame.x0, from_y, left, to_y}, .region = Region::left_border},
      {.rect = {right, from_y, frame.x1, to_y}, .region = Region::right_border},
      {.rect = {from_x, frame.y0, to_x, top}, .region = Region::top_border},
      {.rect = {from_x, bottom, to_x, frame.y1},
       .region = Region::bottom_border},
      {.rect = {frame.x0, frame.y0, from_x, top},
       .region = Region::left_top_corner},
      {.rect = {frame.x0, top, left, from_y},
       .region = Region::left_top_corner},
      {.rect = {to_x, frame.y0, frame.x1, top},
       .region = Region::right_top_corner},
      {.rect = {right, top, frame.x1, from_y},
       .region = Region::right_top_corner},
      {.rect = {frame.x0, bottom, from_x, frame.y1},
       .region = Region::left_bottom_corner},
      {.rect = {frame.x0, to_y, left, bottom},
       .region = Region::left_bottom_corner},
      {.rect = {to_x, bottom, frame.x1, frame.y1},
       .region = Region::right_bottom_corner},
      {.rect = {right, to_y, frame.x1, bottom},
       .region = Region::right_bottom_corner}};
}

Region WorkbenchWindowDecorator::region_at(gfx::Point where) const {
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

void WorkbenchWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void WorkbenchWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  const Shades shades =
      shades_of(over(palette.get(is_focus() ? ColorRole::window_tab
                                            : ColorRole::window_inactive_tab),
                     palette.get(ColorRole::panel_background)));
  const gfx::Size size = content_size();
  const gfx::Rect inner{0, 0, frame.x1 - border_width, frame.y1 - border_width};
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  gfx::Rect area = frame;
  draw_surface(canvas, area, shades, Edge::raised, shades.surface);
  // the edge around the content, which the title bar covers above
  area = inner.inset_by_copy(-edge_width, -edge_width);
  draw_edge(canvas, area, shades, Edge::sunken);
  if (size.w < inner.width()) {
    // the buttons of a very small window need more room than its content
    fill(canvas, {std::max(0.0F, size.w), 0, inner.x1, inner.y1},
         palette.get(ColorRole::panel_background));
  }
  canvas.restore();
  if (const gfx::Rect corner = resize_rect();
      has_area(corner) && corner.x1 <= size.w) {
    gfx::Rect piece = corner;
    draw_surface(canvas, piece, shades, Edge::raised, shades.surface);
    draw_size_sign(canvas, piece, signs_of(palette, shades));
  }
  if (!has_title_bar()) {
    return;
  }
  draw_caption(context, shades);
  draw_buttons(context, shades);
}

void WorkbenchWindowDecorator::draw_buttons(DrawContext& context,
                                            const Shades& shades) const {
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color gray = context.palette.get(ColorRole::panel_background);
  const Signs signs = signs_of(context.palette, shades);
  for (const Region button : buttons) {
    gfx::Rect piece = button_rect(button);
    if (!has_area(piece)) {
      continue;
    }
    // pressed it keeps its color, but the first two signs do not: the box turns
    // gray, the two windows exchange their colors
    const bool pressed = is_pressed(button);
    draw_surface(canvas, piece, shades, pressed ? Edge::sunken : Edge::raised,
                 shades.surface);
    if (button == Region::close_button) {
      draw_close_sign(
          canvas, piece,
          {.line = signs.line, .light = pressed ? gray : signs.light});
    } else if (button == Region::zoom_button) {
      draw_zoom_sign(canvas, piece, signs.line,
                     pressed ? signs.light : shades.surface,
                     pressed ? shades.surface : signs.light);
    } else {
      draw_depth_sign(canvas, piece, signs, gray);
    }
  }
}

void WorkbenchWindowDecorator::draw_caption(DrawContext& context,
                                            const Shades& shades) const {
  gfx::Rect area = caption_rect();
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  draw_surface(canvas, area, shades, Edge::raised, shades.surface);
  const float room = area.width() - (2 * title_margin);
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
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(
          canvas, {area.x0 + title_margin, std::round(baseline)},
          {.color = palette.get(is_focus() ? ColorRole::window_text
                                           : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace workbenchlook::details
