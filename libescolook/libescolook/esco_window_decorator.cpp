// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libescolook/private/esco_window_decorator.hpp>

#include <libescolook/private/esco_colors.hpp>
#include <libescolook/private/esco_control_look.hpp>
#include <libescolook/private/esco_drawing.hpp>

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
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace escolook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::look::Border;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/looks/esco-look.md, "Window frame".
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
    : lookcommon::WindowFrame(
          text, {.order = buttons, .zoom_needs_resizing = true}) {}

float EscoWindowDecorator::buttons_width() const {
  return button_size *
         static_cast<float>(std::ranges::count_if(
             buttons, [this](Region button) { return is_enabled(button); }));
}

float EscoWindowDecorator::bar_width() const {
  return std::max(content_size().w, buttons_width() + least_title);
}

gfx::Insets EscoWindowDecorator::edges() const {
  const float top = has_title_bar() ? title_height : frame_width;
  return {.left = frame_width,
          .top = top,
          .right = frame_width,
          .bottom = frame_width};
}

std::vector<gfx::Rect> EscoWindowDecorator::footprint() const {
  return sides(content_size().w);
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
  const int place = place_of(button);
  const float right = bar_width() - (static_cast<float>(place) * button_size);
  return {right - button_size, -button_top, right, button_size - button_top};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
EscoWindowDecorator::resize_areas() const {
  // the frame itself: strips along the edges, and corners of two arms each
  gfx::Insets grip = edges();
  grip.top = has_title_bar() ? resize_top : frame_width;
  return resize_strips(grip, corner_within(corner_length, frame_width));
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
  const std::string shown = fitted_title(system, role, most);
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
