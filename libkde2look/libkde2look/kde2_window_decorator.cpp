// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde2look/private/kde2_window_decorator.hpp>

#include <libkde2look/private/kde2_colors.hpp>
#include <libkde2look/private/kde2_control_look.hpp>
#include <libkde2look/private/kde2_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/line.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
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
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace kde2look::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/kde2-look.md, "Window frame".
// The frame at the sides, and above a window without a title bar: a black line,
// a light one, the color of windows and a dark line around the content
constexpr float frame_width = 4;
constexpr float title_bar_height = 20;
constexpr float bottom_height = 8;

// The upper rows of the frame, above the buttons, resize the window
constexpr float resize_top = 3;

// The buttons, side by side, this far from the right and the upper edge of the
// frame, and what lies before the first: a line and a pixel
constexpr float button_size = 16;
constexpr float button_top = 3;
constexpr float button_inset = 4;
constexpr float buttons_line = 2;

// How far the color of the title runs down beside the content
constexpr float title_tail = 21;

// The dots after the title: their distance from it and from each other
constexpr float dots_gap = 5;
constexpr float dots_across = 3;
constexpr float dots_down = 4;

// The ends of the lower edge, by which the window is resized in two directions
constexpr float handle_width = 18;

// The buttons, from the right end on
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// How far a corner of the frame reaches along the edges: as far as the ends of
// the lower one
constexpr float corner_length = 22;

float corner_length_of(const gfx::Rect& frame) {
  return std::max(frame_width, std::min({corner_length, frame.width() / 2,
                                         frame.height() / 2}));
}

// The signs of the buttons, as measured
constexpr auto close_sign = std::to_array<std::string_view>(
    {"..........", "..#....#..", ".###..###.", "..######..", "...####...",
     "...####...", "..######..", ".###..###.", "..#....#..", ".........."});
constexpr auto zoom_sign = std::to_array<std::string_view>(
    {"..........", ".########.", ".########.", ".##....##.", ".##....##.",
     ".##....##.", ".##....##.", ".########.", ".########.", ".........."});
constexpr auto minimize_sign = std::to_array<std::string_view>(
    {"..........", "..........", "..........", "...####...", "...####...",
     "...####...", "...####...", "..........", "..........", ".........."});

std::span<const std::string_view> sign_of(Region button) {
  switch (button) {
    case Region::zoom_button:
      return zoom_sign;
    case Region::minimize_button:
      return minimize_sign;
    default:
      return close_sign;
  }
}

// The colors of the frame, which are shades of their own.
struct FrameColors {
  gfx::Color light{};  // of the color of windows
  gfx::Color dark{};
};

FrameColors frame_colors_of(const Theme& theme) {
  constexpr float light = 1.5F;
  constexpr float dark = 2;
  return {.light = lighter(theme.paper, light),
          .dark = darker(theme.paper, dark)};
}

// Fills \a rect from above with a gradient whose colors are those of the middle
// of each pixel; the first row is a step into it.
void fill_steps(gfx::Canvas& canvas, const gfx::Rect& rect,
                const gfx::Color& from, const gfx::Color& to, float first,
                float length) {
  if (!has_area(rect)) {
    return;
  }
  constexpr float half = 0.5F;
  const float start = rect.y0 - first + half;
  canvas.fill_rect(rect, {.gradient = gfx::LinearGradient{
                              .p0 = {rect.x0, start},
                              .p1 = {rect.x0, start + length},
                              .stops = {{{.offset = 0, .color = from},
                                         {.offset = 1, .color = to}}},
                              .count = 2}});
}

}  // namespace

Kde2WindowDecorator::Kde2WindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool Kde2WindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool Kde2WindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool Kde2WindowDecorator::is_enabled(Region button) const {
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

int Kde2WindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float Kde2WindowDecorator::bar_width() const {
  const auto count = static_cast<float>(button_count());
  return std::max(content_size().w, (count * button_size) + buttons_line);
}

gfx::Rect Kde2WindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + bottom_height};
}

gfx::Rect Kde2WindowDecorator::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> Kde2WindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content, without the pixels in its corners
  const gfx::Rect frame = frame_rect();
  const float bottom = std::max(0.0F, content_size().h);
  return {{frame.x0 + line_width, frame.y0, frame.x1 - line_width,
           frame.y0 + line_width},
          {frame.x0, frame.y0 + line_width, frame.x1, 0},
          {frame.x0, 0, 0, bottom},
          {frame.x1 - frame_width, 0, frame.x1, bottom},
          {frame.x0, bottom, frame.x1, frame.y1 - line_width},
          {frame.x0 + line_width, frame.y1 - line_width, frame.x1 - line_width,
           frame.y1}};
}

gfx::Rect Kde2WindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the frame, which resizes, and the content
  return {0, resize_top - title_bar_height, bar_width(), 0};
}

gfx::Rect Kde2WindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right, without gaps for the ones the window does without
  int place = 0;
  for (const Region other : buttons) {
    if (other == button) {
      break;
    }
    place += is_enabled(other) ? 1 : 0;
  }
  const gfx::Rect frame = frame_rect();
  const float right =
      frame.x1 - button_inset - (static_cast<float>(place) * button_size);
  const float top = frame.y0 + button_top;
  return {right - button_size, top, right, top + button_size};
}

gfx::Rect Kde2WindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - bottom_height, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
Kde2WindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame itself: strips along the edges, and corners of two arms each
  const gfx::Rect frame = frame_rect();
  const float corner = corner_length_of(frame);
  const float left = frame.x0 + frame_width;
  const float right = frame.x1 - frame_width;
  const float top = frame.y0 + (has_title_bar() ? resize_top : frame_width);
  const float bottom = frame.y1 - bottom_height;
  const float from_x = frame.x0 + corner;
  const float to_x = frame.x1 - corner;
  // a low window has its corners in the upper and the lower edge alone
  const float from_y = std::clamp(frame.y0 + corner, top, bottom);
  const float to_y = std::clamp(frame.y1 - corner, from_y, bottom);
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

Region Kde2WindowDecorator::region_at(gfx::Point where) const {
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

void Kde2WindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void Kde2WindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  const Theme theme = theme_of(context.palette);
  const FrameColors colors = frame_colors_of(theme);
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  const gfx::Rect inside = frame.inset_by_copy(line_width, line_width);
  fill(canvas, inside, theme.paper);
  draw_outline(
      canvas, frame,
      context.palette.get(is_focus() ? ColorRole::window_border
                                     : ColorRole::window_inactive_border));
  draw_edge(canvas, inside, colors.light, colors.dark);
  draw_lower_edge(canvas, inside, theme);
  // the line around the content
  draw_outline(canvas,
               {-line_width, -line_width, frame.x1 - frame_width + line_width,
                size.h + line_width},
               colors.dark);
  for (const float x : {-line_width, frame.x1 - frame_width}) {
    for (const float y : {-line_width, size.h}) {
      fill(canvas, {x, y, x + line_width, y + line_width}, colors.dark);
    }
  }
  if (has_title_bar()) {
    draw_title_area(context);
    for (const Region button : buttons) {
      draw_button(context, button);
    }
  }
  canvas.restore();
}

void Kde2WindowDecorator::draw_lower_edge(gfx::Canvas& canvas,
                                          const gfx::Rect& inside,
                                          const Theme& theme) const {
  const FrameColors colors = frame_colors_of(theme);
  const float top = content_size().h + line_width;
  const float bottom = inside.y1 - line_width;
  const float left = inside.x0 + line_width;
  const float right = inside.x1 - line_width;
  fill(canvas, {inside.x0, top, right, top + line_width}, colors.light);
  if (!is_focus()) {
    fill(canvas, {left, top + line_width, right, bottom}, theme.mid);
  }
  // its ends, when there is something between them
  constexpr float lines = 2 * line_width;
  if (right - left < 2 * (handle_width + lines)) {
    return;
  }
  const auto divide = [&](float x) {
    fill(canvas, {x, top, x + line_width, bottom}, colors.dark);
    fill(canvas, {x + line_width, top, x + lines, bottom}, colors.light);
  };
  const float row = top + line_width;
  fill(canvas, {left, row, left + handle_width, bottom}, theme.mid);
  divide(left + handle_width);
  fill(canvas, {right - handle_width, row, right, bottom}, theme.mid);
  divide(right - handle_width - lines);
}

void Kde2WindowDecorator::draw_title_area(DrawContext& context) const {
  const gfx::Rect frame = frame_rect();
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const FrameColors colors = frame_colors_of(theme);
  const gfx::Rect inside = frame.inset_by_copy(line_width, line_width);
  constexpr float light = 1.5F;
  constexpr float mid = 1.2F;
  constexpr float low = 1.1F;
  const gfx::Color color = is_focus() ? theme.chosen : theme.paper;
  const gfx::Color upper = lighter(color, light);

  // the color of the title
  const float end = title_end();
  const gfx::Rect box{inside.x0 + line_width, inside.y0 + line_width, end,
                      -line_width};
  fill(canvas, {inside.x0, inside.y0, end, box.y0}, upper);
  constexpr float steps = 18;
  fill_steps(canvas, box, color, darker(color, low), 1, steps);

  // it runs down at the left edge, to two pixels across it
  const float tail = std::min(title_tail, content_size().h);
  fill(canvas, {inside.x0, box.y0, box.x0, tail + line_width}, upper);
  fill(canvas, {box.x0, -line_width, box.x0 + line_width, tail},
       darker(color, mid));
  if (tail == title_tail) {
    fill(canvas, {box.x0, tail, box.x0 + line_width, tail + line_width},
         line_color);
    fill(canvas,
         {inside.x0, tail + line_width, box.x0, tail + (2 * line_width)},
         line_color);
  }

  // before the buttons a line in a darker tone
  if (button_count() > 0) {
    constexpr float dark = 2;
    fill(canvas, {end, inside.y0, end + line_width, -line_width},
         is_focus() ? darker(theme.chosen, dark) : colors.dark);
  }
  const float after = draw_title(context, box);
  if (is_focus()) {
    draw_dots(canvas, {after, box.y0, end, box.y1}, theme.chosen);
  }
}

float Kde2WindowDecorator::title_end() const {
  const auto count = static_cast<float>(button_count());
  const gfx::Rect frame = frame_rect();
  return count > 0
             ? frame.x1 - button_inset - (count * button_size) - buttons_line
             : frame.x1 - (2 * line_width);
}

void Kde2WindowDecorator::draw_dots(gfx::Canvas& canvas, const gfx::Rect& area,
                                    const gfx::Color& color) {
  // a window's width is not bounded, a screen's is
  constexpr float longest = 8192;
  const float left = area.x0 + dots_gap;
  const float width = std::min(area.x1 - left - (2 * line_width), longest);
  if (!has_area(area) || !(width > 0)) {
    return;
  }
  constexpr float tone = 1.5F;
  constexpr float half = 0.5F;
  const gfx::Color light = lighter(color, tone);
  const gfx::Color dark = darker(color, tone);
  const int across = static_cast<int>(std::ceil(width / dots_across));
  const int down = static_cast<int>(area.height() / dots_down);
  std::vector<gfx::Line> lines;
  lines.reserve(2 * static_cast<std::size_t>(across) *
                static_cast<std::size_t>(down));
  const auto dot = [&](float x, float y, const gfx::Color& shade) {
    lines.push_back({.p0 = {x, y + half},
                     .p1 = {x + line_width, y + half},
                     .color = shade});
  };
  for (int row = 0; row < down; row++) {
    const float y =
        area.y0 + (2 * line_width) + (static_cast<float>(row) * dots_down);
    for (int i = 0; i < across; i++) {
      const float x = left + (static_cast<float>(i) * dots_across);
      dot(x, y, light);
      dot(x + line_width, y + line_width, dark);
    }
  }
  canvas.draw_lines(lines, line_width, gfx::Paint::Cap::butt);
}

void Kde2WindowDecorator::draw_button(DrawContext& context,
                                      Region button) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const FrameColors colors = frame_colors_of(theme);
  const bool held = is_pressed(button);
  // sunk into the frame, a dark line, and in it a box with light edges
  gfx::Rect edge = area;
  draw_edge(canvas, edge, theme.mid, colors.light);
  edge = edge.inset_by_copy(line_width, line_width);
  draw_lines(canvas, edge, colors.dark);
  draw_edge(canvas, edge, held ? theme.mid : colors.light,
            held ? colors.light : theme.mid);
  const gfx::Rect face = edge.inset_by_copy(line_width, line_width);
  // measured in light and in dark windows, which differ
  const float from = theme.dark ? 1.167F : 1.059F;
  const float to = theme.dark ? 0.85F : 0.827F;
  fill_steps(canvas, face, lighter(theme.paper, from), lighter(theme.paper, to),
             0, face.height());
  const gfx::Color plain = theme.dark ? hex(0xFFFFFF) : hex(0x000000);
  const float by = held ? line_width : 0;
  canvas.save();
  canvas.clip_rect(face);
  draw_pattern(canvas, face.offset_by_copy(by, by), sign_of(button), '#',
               held ? hex(0x808080) : plain);
  canvas.restore();
}

float Kde2WindowDecorator::draw_title(DrawContext& context,
                                      const gfx::Rect& box) const {
  constexpr float room = 4;
  const gfx::Rect area = box.inset_by_copy(room, 0);
  if (!has_area(area) || title().empty()) {
    return box.x0;
  }
  gfx::Canvas& canvas = context.canvas;
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::bold;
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
  return std::min(area.x1,
                  std::ceil(area.x0 + system.string_width(shown, role)));
}

}  // namespace kde2look::details
