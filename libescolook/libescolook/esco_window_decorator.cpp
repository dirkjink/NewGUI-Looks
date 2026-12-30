// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libescolook/private/esco_window_decorator.hpp>

#include <libescolook/private/esco_colors.hpp>
#include <libescolook/private/esco_control_look.hpp>
#include <libescolook/private/esco_drawing.hpp>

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
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace escolook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::Border;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/esco-look.md, "Window frame".
// The frame at the sides, below and above a window without a title bar: a line,
// one in the color of windows, a light one, the accent and the line around the
// content, or the other way round with a dark one
constexpr float frame_width = 5;
constexpr float title_height = 21;
// how much of the frame resizes above
constexpr float resize_top = 3;

// The rows a title bar's gradient takes; the last ones are beside the content
constexpr float gradient_rows = 21;

// The buttons: a square each, with nothing but its sign at rest
constexpr float button_size = 16;
constexpr float button_top = 18;
constexpr float least_title = 30;

// The tab behind the title: its place above the content, the steps of its
// slanted side, how far its lower line goes on, and its distance from the
// buttons
constexpr gfx::Size tab_rows{15, 16};
constexpr float tab_tail = 2;
constexpr float tab_gap = 5;
// from the end of the slanted side to the title, and from that to the line
constexpr float title_left = 10;
constexpr float title_right = 7;

// How far a corner of the frame, which resizes in two directions, reaches along
// the edges
constexpr float corner_length = 20;

float corner_length_of(const gfx::Rect& frame) {
  return std::max(frame_width, std::min({corner_length, frame.width() / 2,
                                         frame.height() / 2}));
}

// The buttons from the right end of the title bar on
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// The signs of the buttons, as measured, from the fourth row and column on:
// '#' is the sign, 's' its shadow, which only a raised or pressed button has
constexpr auto close_rows = std::to_array<std::string_view>(
    {"##.....##.", "###...###s", ".###.###ss", "..#####ss.", "...###ss..",
     "..#####...", ".###s###..", "###ss.###.", "##ss...##s", ".ss.....ss"});
constexpr auto zoom_rows = std::to_array<std::string_view>(
    {"#########.", "#sssssss#s", "#sssssss#s", "#########s", "#sssssss#s",
     "#s......#s", "#s......#s", "#s......#s", "#########s", ".sssssssss"});
constexpr auto minimize_rows = std::to_array<std::string_view>(
    {"..........", "..........", "..........", "..........", "..........",
     "#########.", "#sssssss#.", "#sssssss#.", "#########.", ".ssssssss."});
// at rest two of them are filled
constexpr auto flat_zoom_rows = std::to_array<std::string_view>(
    {"#########.", "#########.", "#########.", "#.......#.", "#.......#.",
     "#.......#.", "#.......#.", "#.......#.", "#########.", ".........."});
constexpr auto flat_minimize_rows = std::to_array<std::string_view>(
    {"..........", "..........", "..........", "..........", "..........",
     "########..", "########..", "########..", "..........", ".........."});
constexpr float sign_inset = 3;
constexpr float sign_size = 10;

std::span<const std::string_view> sign_of(Region button, bool raised) {
  switch (button) {
    case Region::minimize_button:
      return raised ? std::span<const std::string_view>(minimize_rows)
                    : flat_minimize_rows;
    case Region::zoom_button:
      return raised ? std::span<const std::string_view>(zoom_rows)
                    : flat_zoom_rows;
    default:
      return close_rows;
  }
}

}  // namespace

EscoWindowDecorator::EscoWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool EscoWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool EscoWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool EscoWindowDecorator::is_enabled(Region button) const {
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

float EscoWindowDecorator::buttons_width() const {
  return button_size *
         static_cast<float>(std::ranges::count_if(
             buttons, [this](Region button) { return is_enabled(button); }));
}

float EscoWindowDecorator::bar_width() const {
  return std::max(content_size().w, buttons_width() + least_title);
}

gfx::Rect EscoWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_height : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect EscoWindowDecorator::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> EscoWindowDecorator::footprint() const {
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

gfx::Rect EscoWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the frame, which resizes, and the content
  return {0, resize_top - title_height, bar_width(), 0};
}

gfx::Rect EscoWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right end on, without gaps for the ones the window does without
  int place = 0;
  for (const Region other : buttons) {
    if (other == button) {
      break;
    }
    place += is_enabled(other) ? 1 : 0;
  }
  const float right = bar_width() - (static_cast<float>(place) * button_size);
  return {right - button_size, -button_top, right, button_size - button_top};
}

gfx::Rect EscoWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
EscoWindowDecorator::resize_areas() const {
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

Region EscoWindowDecorator::region_at(gfx::Point where) const {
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

void EscoWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void EscoWindowDecorator::draw(DrawContext& context) {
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
  draw_edge(context);
  if (has_title_bar()) {
    draw_title_bar(context);
  }
  canvas.restore();
}

void EscoWindowDecorator::draw_edge(DrawContext& context) const {
  gfx::Canvas& canvas = context.canvas;
  const gfx::Rect frame = frame_rect();
  const Theme theme = theme_of(context.palette);
  fill(canvas, frame, theme.paper);
  gfx::Rect edge = frame;
  draw_lines(
      canvas, edge,
      context.palette.get(is_focus() ? ColorRole::window_border
                                     : ColorRole::window_inactive_border));
  if (!is_focus()) {
    return;
  }
  // above and at the left a line in the color of windows stays
  edge.x0 += line_width;
  edge.y0 += line_width;
  const gfx::Color accent = context.palette.get(ColorRole::window_tab);
  draw_face(canvas, edge, frame_face(accent));
  const gfx::Rect content{0, 0, frame.x1 - frame_width, content_size().h};
  if (has_title_bar()) {
    // below the light line and beside that at the left
    const float top = edge.y0 + line_width;
    draw_face(canvas,
              {edge.x0 + line_width, top, content.x1 + line_width,
               top + gradient_rows},
              accent_face(accent));
  }
  gfx::Rect around = content.inset_by_copy(-line_width, -line_width);
  draw_lines(canvas, around, theme.ink);
}

void EscoWindowDecorator::draw_title_bar(DrawContext& context) const {
  for (const Region button : buttons) {
    draw_button(context, button);
  }
  // the tab ends before the buttons
  const float width = bar_width();
  const float right = width - buttons_width() - tab_gap;
  draw_title(context, {title_left, -button_top, right, -line_width});
}

void EscoWindowDecorator::draw_button(DrawContext& context,
                                      Region button) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const gfx::Rect sign{area.x0 + sign_inset, area.y0 + sign_inset,
                       area.x0 + sign_inset + sign_size,
                       area.y0 + sign_inset + sign_size};
  const bool pressed = is_pressed(button);
  if (const bool raised = is_focus() && hover() == button;
      !pressed && !raised) {
    // only the sign
    draw_pattern(canvas, sign, sign_of(button, false), '#',
                 is_focus()
                     ? text_on(context.palette.get(ColorRole::window_tab))
                     : context.palette.get(ColorRole::window_inactive_text));
    return;
  }
  // pressed the light comes from below, and the inner line lies on the other
  // side
  const Face face = pressed ? pressed_face(theme) : hover_face(theme);
  draw_face(canvas, area, face);
  if (!pressed) {
    gfx::Rect outer = area;
    draw_lines(canvas, outer, theme.line,
               BorderFlags(Border::right) | Border::bottom);
  }
  const gfx::Rect inside = area.inset_by_copy(line_width, line_width);
  gfx::Rect inner = inside;
  draw_lines(canvas, inner, pressed ? theme.line : theme.shade,
             pressed ? BorderFlags(Border::left) | Border::top
                     : BorderFlags(Border::right) | Border::bottom);
  const std::span<const std::string_view> rows = sign_of(button, true);
  draw_pattern(canvas, sign, rows, 's', pressed ? face.light : theme.shade);
  draw_pattern(canvas, sign, rows, '#', theme.ink);
}

void EscoWindowDecorator::draw_title(DrawContext& context,
                                     const gfx::Rect& area) const {
  // the title, and the tab around it, which grows with it from the right end
  const float slant = title_left + tab_rows.w;
  const gfx::Rect room{area.x0 + slant, area.y0 + line_width,
                       area.x1 - title_right, area.y1 - line_width};
  if (!has_area(room) || title().empty()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
  const float most = room.width();
  const std::string shown =
      system.string_width(title(), role) <= most
          ? title()
          : system.truncate(title(), most, text::TruncationMode::end, role);
  const float left =
      std::floor(std::max(room.x0, room.x1 - system.string_width(shown, role)));
  if (is_focus()) {
    const gfx::Color line = theme_of(context.palette).line;
    const gfx::Rect tab{left - slant, area.y0, area.x1, area.y0 + tab_rows.h};
    draw_cut_box(canvas, tab, tab_rows.w, false, white, line);
    fill(canvas, {tab.x0 - tab_tail, tab.y1 - line_width, tab.x0, tab.y1},
         line);
  }
  const text::FontHeight height = system.height(role);
  const float baseline =
      area.y0 + (tab_rows.h / 2) + ((height.ascent - height.descent) / 2);
  canvas.save();
  canvas.clip_rect(room);
  system.shape(shown, role)
      .draw(canvas, {left, std::round(baseline)},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace escolook::details
