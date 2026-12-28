// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfvwmlook/private/fvwm_window_decorator.hpp>

#include <libfvwmlook/private/fvwm_colors.hpp>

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
#include <utility>
#include <vector>

namespace fvwmlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::Border;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/fvwm-look.md, "Window frame".
// The frame around the window: a dark line, then a raised part
constexpr float frame_width = 7;
constexpr float gap = 1;
// Light and dark lines of a raised part
constexpr int edge_width = 2;
// The title: a line of its font and four pixels
constexpr float title_height = 22;
constexpr float title_bar_height = frame_width + title_height;
constexpr float button_size = title_height;
// How far a corner of the frame, which resizes in two directions, reaches along
// the edges: as far as the button beside it
constexpr float corner_length = title_bar_height;

// The buttons at the right, from there
constexpr std::array right_buttons{Region::zoom_button,
                                   Region::minimize_button};
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

constexpr float title_margin = 4;

bool has_area(const gfx::Rect& rect) {
  return std::isfinite(rect.x0) && std::isfinite(rect.y0) &&
         std::isfinite(rect.x1) && std::isfinite(rect.y1) &&
         rect.x1 > rect.x0 && rect.y1 > rect.y0;
}

void fill(gfx::Canvas& canvas, const gfx::Rect& rect, const gfx::Color& color) {
  if (has_area(rect)) {
    canvas.fill_rect(rect, {.color = color});
  }
}

// How far the corners of \a frame reach along its edges: at most half of them.
float corner_length_of(const gfx::Rect& frame) {
  return std::max(frame_width, std::min({corner_length, frame.width() / 2,
                                         frame.height() / 2}));
}

// The colors of a part that is pressed in.
Shades sunken(const Shades& shades) {
  return {
      .surface = shades.surface, .light = shades.dark, .dark = shades.light};
}

// Draws \a lines lines of a raised part along the inside of \a rect, at the
// sides in \a sides: light above and at the left, dark below and at the right.
// The pixels where a light and a dark line meet are dark.
void draw_edge(gfx::Canvas& canvas, gfx::Rect rect, const Shades& shades,
               int lines, BorderFlags sides = ngui::look::all_borders) {
  for (int i = 0; i < lines && has_area(rect); i++) {
    const gfx::Rect inner{rect.x0 + (sides.has(Border::left) ? 1.0F : 0.0F),
                          rect.y0 + (sides.has(Border::top) ? 1.0F : 0.0F),
                          rect.x1 - (sides.has(Border::right) ? 1.0F : 0.0F),
                          rect.y1 - (sides.has(Border::bottom) ? 1.0F : 0.0F)};
    fill(canvas, {rect.x0, rect.y0, rect.x1, inner.y0}, shades.light);
    fill(canvas, {rect.x0, rect.y0, inner.x0, rect.y1}, shades.light);
    fill(canvas, {rect.x0, inner.y1, rect.x1, rect.y1}, shades.dark);
    fill(canvas, {inner.x1, rect.y0, rect.x1, rect.y1}, shades.dark);
    rect = inner;
  }
}

void draw_part(gfx::Canvas& canvas, const gfx::Rect& rect, const Shades& shades,
               BorderFlags sides = ngui::look::all_borders) {
  fill(canvas, rect, shades.surface);
  draw_edge(canvas, rect, shades, edge_width, sides);
}

// The sign of \a button in the middle of \a area: a bar for the window's menu,
// a small square and a large one.
gfx::Rect symbol_in(const gfx::Rect& area, Region button) {
  constexpr float large = 12;
  constexpr float small = 6;
  const gfx::Size size{button == Region::minimize_button ? small : large,
                       button == Region::zoom_button ? large : small};
  const float x = area.x0 + std::floor((area.width() - size.w) / 2);
  const float y = area.y0 + std::floor((area.height() - size.h) / 2);
  return {x, y, x + size.w, y + size.h};
}

}  // namespace

FvwmWindowDecorator::FvwmWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool FvwmWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool FvwmWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool FvwmWindowDecorator::is_enabled(Region button) const {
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

int FvwmWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float FvwmWindowDecorator::bar_width() const {
  return std::max(content_size().w,
                  static_cast<float>(button_count()) * button_size);
}

gfx::Rect FvwmWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect FvwmWindowDecorator::bounds() const {
  // fvwm's windows have no shadow
  return frame_rect();
}

std::vector<gfx::Rect> FvwmWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = frame_rect();
  const float bottom = std::max(0.0F, content_size().h);
  return {{frame.x0, frame.y0, frame.x1, 0},
          {frame.x0, 0, 0, bottom},
          {frame.x1 - frame_width, 0, frame.x1, bottom},
          {frame.x0, bottom, frame.x1, frame.y1}};
}

gfx::Rect FvwmWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // the frame above it resizes the window
  return {0, -title_height, bar_width(), 0};
}

gfx::Rect FvwmWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // that of the window's menu at the left, the others from the right, without
  // gaps for the ones the window does without
  float x = 0;
  if (button != Region::close_button) {
    x = bar_width() - button_size;
    for (const Region other : right_buttons) {
      if (other == button) {
        break;
      }
      if (is_enabled(other)) {
        x -= button_size;
      }
    }
  }
  return {x, -title_height, x + button_size, 0};
}

gfx::Rect FvwmWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
FvwmWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame itself: strips along the edges, and corners of two arms each
  const gfx::Rect frame = frame_rect();
  const float corner = corner_length_of(frame);
  const float left = frame.x0 + frame_width;
  const float right = frame.x1 - frame_width;
  const float top = frame.y0 + frame_width;
  const float bottom = frame.y1 - frame_width;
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
      {.rect = {to_x, bottom, right, frame.y1},
       .region = Region::right_bottom_corner},
      {.rect = {right, to_y, frame.x1, bottom},
       .region = Region::right_bottom_corner}};
}

Region FvwmWindowDecorator::region_at(gfx::Point where) const {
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

void FvwmWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

Shades FvwmWindowDecorator::frame_shades(const Palette& palette) const {
  return shades_of(palette.get(is_focus() ? ColorRole::window_tab
                                          : ColorRole::window_inactive_tab));
}

void FvwmWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = frame_shades(palette);
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  // the gaps between the parts
  fill(canvas, frame, shades.dark);
  if (is_resizable()) {
    draw_parts(canvas, shades, corner_length_of(frame));
  } else {
    draw_ring(canvas, shades);
  }
  // a title bar wider than its content: the window goes on below it
  fill(canvas, {0, 0, frame.x1 - frame_width, frame.y1 - frame_width},
       palette.get(ColorRole::panel_background));
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }
  draw_title(context);
  for (const Region button : buttons) {
    draw_button(context, button);
  }
}

void FvwmWindowDecorator::draw_parts(gfx::Canvas& canvas, const Shades& shades,
                                     float corner) const {
  const gfx::Rect frame = frame_rect();
  // where the parts begin and end, whose last line is the dark one of an edge
  const float left = frame.x0 + gap;
  const float right = frame.x1 - frame_width + gap;
  const float top = frame.y0 + gap;
  const float bottom = frame.y1 - frame_width + gap;
  const float inner_left = frame.x0 + frame_width;
  const float inner_top = frame.y0 + frame_width;
  const float from_x = frame.x0 + corner;
  const float to_x = frame.x1 - corner + gap;
  const float from_y = frame.y0 + corner;
  const float to_y = frame.y1 - corner;

  for (const auto& [y0, y1] :
       {std::pair{top, inner_top}, std::pair{bottom, frame.y1}}) {
    draw_part(canvas, {from_x, y0, to_x, y1}, shades);
    draw_part(canvas, {left, y0, from_x, y1}, shades);
    draw_part(canvas, {to_x, y0, frame.x1, y1}, shades);
  }
  for (const auto& [x0, x1] :
       {std::pair{left, inner_left}, std::pair{right, frame.x1}}) {
    draw_part(canvas, {x0, from_y, x1, to_y}, shades);
    draw_part(canvas, {x0, top, x1, from_y}, shades);
    draw_part(canvas, {x0, to_y, x1, frame.y1}, shades);
  }

  // The arms of a corner are one part: where they meet it has the lines of the
  // two outer sides, and in the inner corner those of both arms.
  constexpr auto lines = static_cast<float>(edge_width);
  struct Joint {
    gfx::Rect rect{};
    BorderFlags sides;
    gfx::Point inner{};  // the left upper pixel of the inner corner
    bool upper_left_light = false;
    bool lower_right_light = false;
  };
  const std::array joints{
      Joint{.rect = {left, top, inner_left, inner_top},
            .sides = BorderFlags(Border::left) | Border::top,
            .inner = {inner_left - lines, inner_top - lines},
            .upper_left_light = false,
            .lower_right_light = false},
      Joint{.rect = {right, top, frame.x1, inner_top},
            .sides = BorderFlags(Border::right) | Border::top,
            .inner = {right, inner_top - lines},
            .upper_left_light = false,
            .lower_right_light = true},
      Joint{.rect = {left, bottom, inner_left, frame.y1},
            .sides = BorderFlags(Border::left) | Border::bottom,
            .inner = {inner_left - lines, bottom},
            .upper_left_light = false,
            .lower_right_light = true},
      Joint{.rect = {right, bottom, frame.x1, frame.y1},
            .sides = BorderFlags(Border::right) | Border::bottom,
            .inner = {right, bottom},
            .upper_left_light = true,
            .lower_right_light = true}};
  for (const Joint& joint : joints) {
    draw_part(canvas, joint.rect, shades, joint.sides);
    const auto [x, y] = joint.inner;
    fill(canvas, {x, y, x + lines, y + lines},
         joint.lower_right_light ? shades.light : shades.dark);
    if (joint.upper_left_light != joint.lower_right_light) {
      fill(canvas, {x, y, x + 1, y + 1}, shades.dark);
    }
  }
}

void FvwmWindowDecorator::draw_ring(gfx::Canvas& canvas,
                                    const Shades& shades) const {
  const gfx::Rect frame = frame_rect();
  draw_part(canvas, {frame.x0 + gap, frame.y0 + gap, frame.x1, frame.y1},
            shades);
  // the inner side: dark above and at the left, light below and at the right
  constexpr auto lines = static_cast<float>(edge_width);
  constexpr float inner = frame_width - lines;
  draw_edge(canvas,
            {frame.x0 + inner, frame.y0 + inner, frame.x1 - inner + gap,
             frame.y1 - inner + gap},
            sunken(shades), edge_width);
  // the line around the content
  fill(canvas,
       {frame.x0 + frame_width, frame.y0 + frame_width,
        frame.x1 - frame_width + gap, frame.y1 - frame_width + gap},
       shades.dark);
}

void FvwmWindowDecorator::draw_button(DrawContext& context,
                                      Region button) const {
  gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  if (button != Region::close_button) {
    // over the line beside the title bar, where the frame's next part begins
    area.x0 += gap;
    area.x1 += gap;
  }
  const Shades shades = frame_shades(context.palette);
  gfx::Canvas& canvas = context.canvas;
  draw_part(canvas, area, is_pressed(button) ? sunken(shades) : shades);
  // the line above the content stays dark
  fill(canvas, {area.x0, area.y1 - gap, area.x1, area.y1}, shades.dark);
  const gfx::Rect symbol = symbol_in(area, button);
  draw_edge(canvas, symbol, shades, 1);
  // unlike the parts, the signs are light where left and lower line meet
  fill(canvas, {symbol.x0, symbol.y1 - 1, symbol.x0 + 1, symbol.y1},
       shades.light);
}

void FvwmWindowDecorator::draw_title(DrawContext& context) const {
  // between the buttons, a surface of its own
  gfx::Rect area = title_bar_rect();
  area.x0 = std::max(area.x0, button_rect(Region::close_button).x1);
  for (const Region button : right_buttons) {
    if (is_enabled(button)) {
      area.x1 = std::min(area.x1, button_rect(button).x0);
    }
  }
  area.x1 += gap;
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  draw_part(canvas, area, frame_shades(context.palette));
  const float room = area.width() - (2 * title_margin);
  if (title().empty() || !(room > 0)) {
    return;
  }
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::bold;
  const std::string shown =
      system.string_width(title(), role) <= room
          ? title()
          : system.truncate(title(), room, text::TruncationMode::end, role);
  const float width = system.string_width(shown, role);
  const text::FontHeight height = system.height(role);
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(canvas,
            {std::round((area.x0 + area.x1 - width) / 2), std::round(baseline)},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace fvwmlook::details
