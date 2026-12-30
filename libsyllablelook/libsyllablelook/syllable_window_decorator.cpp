// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsyllablelook/private/syllable_window_decorator.hpp>

#include <libsyllablelook/private/syllable_colors.hpp>
#include <libsyllablelook/private/syllable_control_look.hpp>
#include <libsyllablelook/private/syllable_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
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
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace syllablelook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/syllable-look.md, "Window frame".
// The border at the sides, below and above a window without a title bar
constexpr float frame_width = 5;
constexpr float title_height = 25;
// how much of the border resizes above
constexpr float resize_top = 4;

// The buttons: below the rows that resize. Each has its place, counted from
// the right end of the title bar, whether the others are there or not.
constexpr gfx::Size button_size{24, 18};
constexpr float zoom_place = 27;
constexpr float minimize_place = 52;
constexpr float buttons_width = minimize_place + button_size.w;
constexpr float least_title = 30;

// The title: its distance from the start of the bar and from the buttons
constexpr float title_start = 6;
constexpr float title_room = 4;

// How far a corner of the frame, which resizes in two directions, reaches along
// the edges above and below, and up the sides
constexpr float corner_length = 16;
constexpr float corner_height = 8;

float corner_length_of(const gfx::Rect& frame) {
  return std::max(frame_width, std::min(corner_length, frame.width() / 2));
}

// The buttons from the right end of the title bar on
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// The signs of the buttons, as measured
constexpr auto close_rows = std::to_array<std::string_view>(
    {"##....##", "###..###", ".######.", "..####..", "..####..", ".######.",
     "###..###", "##....##"});
constexpr auto zoom_rows = std::to_array<std::string_view>(
    {"########", "########", "#......#", "#......#", "#......#", "#......#",
     "#......#", "########"});
constexpr auto minimize_rows = std::to_array<std::string_view>(
    {"........", "........", "........", "........", "........", "........",
     "########", "########"});

std::span<const std::string_view> sign_of(Region button) {
  switch (button) {
    case Region::minimize_button:
      return minimize_rows;
    case Region::zoom_button:
      return zoom_rows;
    default:
      return close_rows;
  }
}

// Fills \a rect with the colors of \a run, which the middles of its rows have.
void fill_run(gfx::Canvas& canvas, const gfx::Rect& rect, const Run& run) {
  const float rows = rect.height();
  if (!has_area(rect) || rows < 4) {
    return;
  }
  constexpr float middle_of_row = 0.5F;
  const float steps = rows - 1;
  const float half = std::floor(rows / 2);
  canvas.fill_rect(
      rect, {.gradient = gfx::LinearGradient{
                 .p0 = {rect.x0, rect.y0 + middle_of_row},
                 .p1 = {rect.x0, rect.y1 - middle_of_row},
                 .stops = {{{.offset = 0, .color = run.from},
                            {.offset = (half - 1) / steps, .color = run.before},
                            {.offset = half / steps, .color = run.after},
                            {.offset = 1, .color = run.to}}},
                 .count = 4}});
}

// The same with colors that change evenly from \a first to \a last.
void fill_evenly(gfx::Canvas& canvas, const gfx::Rect& rect,
                 const gfx::Color& first, const gfx::Color& last) {
  if (!has_area(rect)) {
    return;
  }
  constexpr float middle_of_row = 0.5F;
  canvas.fill_rect(rect, {.gradient = gfx::LinearGradient{
                              .p0 = {rect.x0, rect.y0 + middle_of_row},
                              .p1 = {rect.x0, rect.y1 - middle_of_row},
                              .stops = {{{.offset = 0, .color = first},
                                         {.offset = 1, .color = last}}},
                              .count = 2}});
}

// A button of the title bar without its sign: a line without its corners,
// another one inside it, and a surface that gets darker downwards.
void draw_plate(gfx::Canvas& canvas, const gfx::Rect& rect,
                const ButtonColors& colors) {
  const float left = rect.x0 + line_width;
  const float right = rect.x1 - line_width;
  const float top = rect.y0 + line_width;
  const float bottom = rect.y1 - line_width;
  fill(canvas, {left, rect.y0, right, top}, colors.top);
  fill(canvas, {left, bottom, right, rect.y1}, colors.bottom);
  fill_run(canvas, {rect.x0, top, left, bottom}, colors.sides);
  fill_run(canvas, {right, top, rect.x1, bottom}, colors.sides);

  const gfx::Rect inner{left, top, right, bottom};
  const gfx::Rect inside = inner.inset_by_copy(line_width, line_width);
  fill(canvas, {inner.x0, inner.y0, inner.x1, inside.y0}, colors.corner);
  fill(canvas, {inner.x0, inside.y1, inner.x1, inner.y1}, colors.corner_below);
  fill(canvas, {inside.x0, inner.y0, inside.x1, inside.y0}, colors.inner_top);
  fill(canvas, {inside.x0, inside.y1, inside.x1, inner.y1},
       colors.inner_bottom);
  fill_run(canvas, {inner.x0, inside.y0, inside.x0, inside.y1},
           colors.inner_sides);
  fill_run(canvas, {inside.x1, inside.y0, inner.x1, inside.y1},
           colors.inner_sides);
  fill_evenly(canvas, inside, colors.first, colors.last);
}

}  // namespace

SyllableWindowDecorator::SyllableWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool SyllableWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool SyllableWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool SyllableWindowDecorator::is_enabled(Region button) const {
  if (!has_title_bar()) {
    return false;
  }
  switch (button) {
    case Region::close_button:
      return is_closable();
    case Region::minimize_button:
      return is_minimizable();
    case Region::zoom_button:
      return is_zoomable() && is_resizable();
    default:
      return false;
  }
}

float SyllableWindowDecorator::bar_width() const {
  return std::max(content_size().w, buttons_width + least_title);
}

float SyllableWindowDecorator::title_end() const {
  // up to the first button there is
  float end = bar_width();
  for (const Region button : buttons) {
    if (is_enabled(button)) {
      end = button_rect(button).x0;
    }
  }
  return end - title_room;
}

gfx::Rect SyllableWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_height : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect SyllableWindowDecorator::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> SyllableWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = frame_rect();
  const float bottom = std::max(0.0F, content_size().h);
  return {{frame.x0, frame.y0, frame.x1, 0},
          {frame.x0, 0, 0, bottom},
          {content_size().w, 0, frame.x1, bottom},
          {frame.x0, bottom, frame.x1, frame.y1}};
}

gfx::Rect SyllableWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the frame, which resizes, and the content
  return {0, resize_top - title_height, bar_width(), 0};
}

gfx::Rect SyllableWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // one the window does without leaves its place empty
  float place = 0;
  if (button == Region::zoom_button) {
    place = zoom_place;
  } else if (button == Region::minimize_button) {
    place = minimize_place;
  }
  const float right = bar_width() - place;
  const float top = resize_top - title_height;
  return {right - button_size.w, top, right, top + button_size.h};
}

gfx::Rect SyllableWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
SyllableWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame itself: strips along the edges, and corners of two arms each
  const gfx::Rect frame = frame_rect();
  const float corner = corner_length_of(frame);
  const float left = frame.x0 + frame_width;
  const float right = frame.x1 - frame_width;
  const float top = frame.y0 + (has_title_bar() ? resize_top : frame_width);
  const float bottom = frame.y1 - frame_width;
  const float from_x = frame.x0 + corner;
  const float to_x = frame.x1 - corner;
  // above, a corner is no higher than the edge
  const float to_y = std::max(top, frame.y1 - corner_height);
  return {
      {.rect = {frame.x0, top, left, to_y}, .region = Region::left_border},
      {.rect = {right, top, frame.x1, to_y}, .region = Region::right_border},
      {.rect = {from_x, frame.y0, to_x, top}, .region = Region::top_border},
      {.rect = {from_x, bottom, to_x, frame.y1},
       .region = Region::bottom_border},
      {.rect = {frame.x0, frame.y0, from_x, top},
       .region = Region::left_top_corner},
      {.rect = {to_x, frame.y0, frame.x1, top},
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

Region SyllableWindowDecorator::region_at(gfx::Point where) const {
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

void SyllableWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void SyllableWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  const Theme theme = theme_of(context.palette);
  const gfx::Color accent = context.palette.get(ColorRole::window_tab);
  const FrameColors colors =
      is_focus() ? focused_frame(accent) : plain_frame(theme, accent);
  draw_edge(canvas, colors);
  if (has_title_bar()) {
    for (const Region button : buttons) {
      draw_button(canvas, button, colors);
    }
    draw_title(context,
               {title_start, frame.y0 + resize_top, title_end(), -line_width});
  }
  canvas.restore();
}

void SyllableWindowDecorator::draw_edge(gfx::Canvas& canvas,
                                        const FrameColors& colors) const {
  const gfx::Rect frame = frame_rect();
  gfx::Rect inside = frame;
  draw_lines(canvas, inside, colors.line);
  fill(canvas, inside, colors.side);
  if (has_title_bar()) {
    // as measured, it goes on beside the line above the content
    fill_evenly(canvas, {inside.x0, inside.y0 + line_width, inside.x1, 0},
                colors.first, colors.last);
  }
  // the light line has the upper corner at the right, the dark one the lower
  // one at the left
  gfx::Rect edge = inside;
  draw_lines(canvas, edge, colors.shadow, Border::right);
  edge = inside;
  draw_lines(canvas, edge, colors.light,
             BorderFlags(Border::left) | Border::top);
  edge = inside;
  draw_lines(canvas, edge, colors.shadow, Border::bottom);

  // around the content
  constexpr float reach = frame_width - line_width;
  gfx::Rect content{frame.x0 + reach, -line_width, frame.x1 - reach,
                    frame.y1 - reach};
  if (has_area(content)) {
    draw_lines(canvas, content, colors.content);
  }
}

void SyllableWindowDecorator::draw_button(gfx::Canvas& canvas, Region button,
                                          const FrameColors& frame) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  // the one under the mouse is not marked
  const ButtonColors& colors = is_pressed(button) ? frame.held : frame.button;
  draw_plate(canvas, area, colors);
  draw_sign(canvas, area, sign_of(button), colors.sign, 1);
}

void SyllableWindowDecorator::draw_title(DrawContext& context,
                                         const gfx::Rect& area) const {
  if (!has_area(area) || title().empty()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
  const float most = area.width();
  const std::string shown =
      system.string_width(title(), role) <= most
          ? title()
          : system.truncate(title(), most, text::TruncationMode::end, role);
  const text::ShapedText text = system.shape(shown, role);
  const text::FontHeight height = system.height(role);
  const float baseline = std::round(((area.y0 + area.y1) / 2) +
                                    ((height.ascent - height.descent) / 2));
  canvas.save();
  canvas.clip_rect(area);
  text.draw(canvas, {area.x0, baseline},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace syllablelook::details
