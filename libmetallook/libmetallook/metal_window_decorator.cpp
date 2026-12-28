// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmetallook/private/metal_window_decorator.hpp>

#include <libmetallook/private/metal_colors.hpp>
#include <libmetallook/private/metal_control_look.hpp>
#include <libmetallook/private/metal_drawing.hpp>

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
#include <ranges>
#include <string>
#include <vector>

namespace metallook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/metal-look.md, "Window frame".
// The frame: a line, a dark one, a light one, and a line. The two in its middle
// begin and end at some distance from the corners.
constexpr float frame_width = 4;
constexpr float corner_length = 14;
constexpr gfx::Color frame_dark = hex(0x333333);
// The title bar with the line below it, and its buttons
constexpr float caption_height = 22;
constexpr float button_size = 16;
constexpr float button_gap = 2;
constexpr float button_top = 3;
constexpr float button_right = 4;
// The room beside the title and around the bumps
constexpr float title_room = 5;
constexpr float bumps_top = 3;
constexpr float bumps_height = 16;
// How far from the content outwards one can take hold of a window to resize it,
// and how far along the frame from a corner
constexpr float resize_width = 4;
constexpr float resize_corner = 16;

// from left to right
constexpr std::array buttons{Region::minimize_button, Region::zoom_button,
                             Region::close_button};

// The colors of a sign.
struct SignInks {
  gfx::Color dark{};   // the outer line at the left and above
  gfx::Color body{};   // the line inside it
  gfx::Color shine{};  // the light line outside, at the right and below
  gfx::Color arrow{};  // arrows and the cross
  bool pressed = false;
};

// The box in the signs, a window from afar: two lines of which the outer one
// is darker at the left and above and the inner one at the other sides, and a
// light line outside. A pressed one is filled.
void draw_sign_box(gfx::Canvas& canvas, gfx::Rect box, const SignInks& inks) {
  gfx::Rect outside{box.x0 + 1, box.y0 + 1, box.x1 + 1, box.y1 + 1};
  draw_lines(canvas, outside, inks.shine, far_borders);
  if (inks.pressed) {
    fill(canvas, box, inks.body);
    draw_lines(canvas, box, inks.arrow);
    draw_lines(canvas, box, inks.dark);
    return;
  }
  gfx::Rect inside = box;
  draw_lines(canvas, inside, inks.body, far_borders);
  draw_lines(canvas, inside, inks.dark, lit_borders);
  draw_lines(canvas, inside, inks.dark, far_borders);
  draw_lines(canvas, inside, inks.body, lit_borders);
}

// The light line inside the box of the signs with an arrow.
void draw_sign_light(gfx::Canvas& canvas, const gfx::Rect& box,
                     const SignInks& inks) {
  constexpr float lines = 2;
  if (!inks.pressed) {
    gfx::Rect inside = box.inset_by_copy(lines, lines);
    draw_lines(canvas, inside, inks.shine, lit_borders);
  }
}

// A diagonal line of pixels, \a count long, that goes to the right, and down or
// up.
void draw_diagonal(gfx::Canvas& canvas, gfx::Point from, std::int32_t count,
                   float down, const gfx::Color& color) {
  for (std::int32_t i = 0; i < count; i++) {
    const float x = from.x + static_cast<float>(i);
    const float y = from.y + (static_cast<float>(i) * down);
    fill(canvas, {x, y, x + 1, y + 1}, color);
  }
}

// The sign of a button in \a cell, 16 x 16: a box with a cross (close), a small
// one an arrow points to (minimize), and a large one an arrow points out of
// (maximize).
void draw_sign(gfx::Canvas& canvas, const gfx::Rect& cell, Region button,
               const SignInks& inks) {
  const auto at = [&cell](float x, float y) {
    return gfx::Point{cell.x0 + x, cell.y0 + y};
  };
  const auto area = [&cell](float x0, float y0, float x1, float y1) {
    return gfx::Rect{cell.x0 + x0, cell.y0 + y0, cell.x0 + x1, cell.y0 + y1};
  };
  if (button == Region::close_button) {
    constexpr std::int32_t length = 8;
    draw_sign_box(canvas, area(1, 1, 15, 15), inks);
    if (!inks.pressed) {
      draw_diagonal(canvas, at(5, 4), length, 1, inks.body);
      draw_diagonal(canvas, at(5, 12), length, -1, inks.shine);
    }
    draw_diagonal(canvas, at(4, 4), length, 1, inks.arrow);
    draw_diagonal(canvas, at(4, 11), length, -1, inks.arrow);
    return;
  }
  if (button == Region::minimize_button) {
    // the arrow comes from the right
    constexpr std::int32_t length = 4;
    const gfx::Rect box = area(1, 7, 8, 14);
    draw_sign_box(canvas, box, inks);
    draw_sign_light(canvas, box, inks);
    fill(canvas, area(10, 5, 14, 6), inks.shine);
    draw_diagonal(canvas, at(11, 3), length, -1, inks.shine);
    draw_diagonal(canvas, at(10, 3), length, -1, inks.arrow);
    fill(canvas, area(9, 1, 10, 5), inks.arrow);
    fill(canvas, area(10, 4, 13, 5), inks.arrow);
    return;
  }
  // the arrow begins in the box and goes on outside it
  constexpr std::int32_t inside = 5;
  constexpr std::int32_t outside = 2;
  const gfx::Rect box = area(2, 5, 12, 15);
  draw_sign_box(canvas, box, inks);
  draw_sign_light(canvas, box, inks);
  draw_diagonal(canvas, at(6, 11), inside - 1, -1, inks.shine);
  draw_diagonal(canvas, at(5, 11), inside, -1, inks.arrow);
  draw_diagonal(canvas, at(12, 4), outside, -1, inks.arrow);
  fill(canvas, area(11, 2, 15, 3), inks.arrow);
  fill(canvas, area(14, 2, 15, 6), inks.arrow);
}

}  // namespace

MetalWindowDecorator::MetalWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool MetalWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool MetalWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool MetalWindowDecorator::is_shown(Region button) const {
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

float MetalWindowDecorator::bar_width() const {
  const auto shown = std::ranges::count_if(
      buttons, [this](Region button) { return is_shown(button); });
  return std::max(
      content_size().w,
      (static_cast<float>(shown) * (button_size + button_gap)) + button_right);
}

float MetalWindowDecorator::edge() const {
  return window_look() == WindowLook::bordered ? line_width : frame_width;
}

gfx::Rect MetalWindowDecorator::box_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float side = edge();
  const float top = has_title_bar() ? side + caption_height : side;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-side, -top, width + side, size.h + side};
}

gfx::Rect MetalWindowDecorator::bounds() const {
  gfx::Rect bounds = box_rect();
  if (!has_border()) {
    return bounds;
  }
  if (is_resizable()) {
    // where one takes hold of a thin line, there is room outside it
    const float outside = resize_width - edge();
    bounds = bounds.inset_by_copy(-outside, -outside);
  }
  return bounds;
}

std::vector<gfx::Rect> MetalWindowDecorator::footprint() const {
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

gfx::Rect MetalWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // with the line below it
  return {0, -caption_height, bar_width(), 0};
}

gfx::Rect MetalWindowDecorator::button_rect(Region button) const {
  if (!is_shown(button)) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect bar = title_bar_rect();
  float right = bar.x1 - button_right;
  // those further to the right come first
  for (const Region other : std::views::reverse(buttons)) {
    if (other == button) {
      break;
    }
    if (is_shown(other)) {
      right -= button_size + button_gap;
    }
  }
  const float top = bar.y0 + button_top;
  return {right - button_size, top, right, top + button_size};
}

gfx::Rect MetalWindowDecorator::caption_rect() const {
  gfx::Rect area = title_bar_rect();
  for (const Region button : buttons) {
    if (is_shown(button)) {
      area.x1 = std::min(area.x1, button_rect(button).x0);
    }
  }
  return area;
}

gfx::Rect MetalWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // the corner of the frame; resize_areas() has what is beside it
  const gfx::Rect outside = bounds();
  const gfx::Rect frame = box_rect();
  return {frame.x1 - edge(), frame.y1 - edge(), outside.x1, outside.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
MetalWindowDecorator::resize_areas() const {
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
  const float top = frame.y0 + edge();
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

Region MetalWindowDecorator::region_at(gfx::Point where) const {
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

void MetalWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void MetalWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = box_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = frame_theme(context.palette);
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  // the window's color where the content is narrower than the buttons, too
  gfx::Rect inside = frame;
  fill(canvas, frame, theme.panel);
  draw_lines(canvas, inside, theme.frame, ngui::look::all_borders, edge());
  if (edge() == frame_width) {
    draw_grooves(canvas, frame, theme);
  }
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }
  const gfx::Rect bar = title_bar_rect();
  fill(canvas, bar,
       context.palette.get(is_focus() ? ColorRole::window_tab
                                      : ColorRole::window_inactive_tab));
  fill(canvas, {bar.x0, bar.y1 - line_width, bar.x1, bar.y1}, theme.strong);
  draw_caption(context, theme);
  for (const Region button : buttons) {
    draw_button(context, theme, button);
  }
}

Theme MetalWindowDecorator::frame_theme(const Palette& palette) const {
  Theme theme = theme_of(palette);
  if (!is_focus()) {
    theme.frame =
        over(palette.get(ColorRole::window_inactive_border), theme.panel);
    theme.strong = theme.shade;
  }
  return theme;
}

void MetalWindowDecorator::draw_grooves(gfx::Canvas& canvas,
                                        const gfx::Rect& frame,
                                        const Theme& theme) {
  // a dark line and a light one, which lies a pixel further to the right and
  // below
  const auto draw = [&](float inset, const gfx::Color& color) {
    const float shift = inset - 1;
    const float x0 = frame.x0 + corner_length + shift;
    const float x1 = frame.x1 - corner_length + shift;
    const float y0 = frame.y0 + corner_length + shift;
    const float y1 = frame.y1 - corner_length + shift;
    const float left = frame.x0 + inset;
    const float right = frame.x1 - frame_width + inset;
    const float top = frame.y0 + inset;
    const float bottom = frame.y1 - frame_width + inset;
    fill(canvas, {x0, top, x1, top + line_width}, color);
    fill(canvas, {x0, bottom, x1, bottom + line_width}, color);
    fill(canvas, {left, y0, left + line_width, y1}, color);
    fill(canvas, {right, y0, right + line_width, y1}, color);
  };
  draw(1, frame_dark);
  draw(2, theme.strong);
}

void MetalWindowDecorator::draw_button(DrawContext& context, const Theme& theme,
                                       Region button) const {
  const gfx::Rect cell = button_rect(button);
  if (!has_area(cell)) {
    return;
  }
  // The signs of a window without the focus keep their colors. On the dark
  // colors of the look their dark lines are light.
  constexpr gfx::Color black = hex(0x000000);
  constexpr gfx::Color white = hex(0xFFFFFF);
  const bool bright = text_on(theme.light) != white;
  fill(context.canvas, cell, face_paint(cell, face_of(theme, cell.height())));
  draw_sign(context.canvas, cell, button,
            {.dark = bright ? frame_dark : theme.text,
             .body = context.palette.get(ColorRole::window_border),
             .shine = theme.light,
             .arrow = bright ? black : white,
             .pressed = is_pressed(button)});
}

void MetalWindowDecorator::draw_caption(DrawContext& context,
                                        const Theme& theme) const {
  gfx::Rect area = caption_rect();
  area.y1 -= line_width;
  area = area.inset_by_copy(title_room, 0);
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::bold;
  float end = area.x0;
  if (!title().empty()) {
    const std::string shown =
        system.string_width(title(), role) <= area.width()
            ? title()
            : system.truncate(title(), area.width(), text::TruncationMode::end,
                              role);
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
    end += std::ceil(system.string_width(shown, role)) + title_room;
  }
  // the bumps fill what the title leaves free
  const float top = area.y0 + bumps_top;
  draw_bumps(canvas, {end, top, area.x1, top + bumps_height}, theme.light,
             theme.frame);
}

}  // namespace metallook::details
