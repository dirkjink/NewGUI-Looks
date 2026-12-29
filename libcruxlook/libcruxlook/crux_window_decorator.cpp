// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcruxlook/private/crux_window_decorator.hpp>

#include <libcruxlook/private/crux_colors.hpp>
#include <libcruxlook/private/crux_control_look.hpp>
#include <libcruxlook/private/crux_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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
#include <cstdint>
#include <string>
#include <vector>

namespace cruxlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::Border;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/crux-look.md, "Window frame".
// The frame around the window: a black line, three colored ones and a black
// one, which is twice as wide at the right and below
constexpr float frame_left = 5;
constexpr float frame_width = 6;
// The title bar with the line above it and the one below it
constexpr float title_bar_height = 21;

// The buttons, this far from the window's upper edge, from its right one and
// from each other
constexpr gfx::Size button_size{13, 13};
constexpr float button_top = 4;
constexpr float button_inset = 7;
constexpr float button_gap = 2;
constexpr float button_step = button_size.w + button_gap;

// The title, from the content's left edge, and the first of the squares behind
// it
constexpr float title_left = 4;
constexpr float title_gap = 7;

// The squares the accent breaks into: the step of the stairs the bar ends in,
// and three that have come loose
constexpr float stair = 5;
constexpr float square = 6;
constexpr std::array<gfx::Point, 3> loose{{{10, 4}, {15, 9}, {27, 14}}};
constexpr float cascade_width = 36;

// The buttons, from the right end on
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// How far a corner of the frame, which resizes in two directions, reaches along
// the edges
constexpr float corner_length = 20;

float corner_length_of(const gfx::Rect& frame) {
  return std::max(frame_width, std::min({corner_length, frame.width() / 2,
                                         frame.height() / 2}));
}

// The sign of a button in \a box: a line, a window or a cross.
void draw_symbol(gfx::Canvas& canvas, const gfx::Rect& box, Region button,
                 const gfx::Color& color) {
  const auto part = [&](const gfx::Rect& place, float strength = 1) {
    fill(canvas, place.offset_by_copy(box.x0, box.y0),
         color.with_alpha(color.a * strength));
  };
  constexpr float half = 0.5F;
  switch (button) {
    case Region::minimize_button:
      part({4, 8, 9, 9});
      part({4, 7, 9, 8}, half);
      break;
    case Region::zoom_button:
      part({4, 4, 9, 6});
      part({4, 6, 9, 7}, half);
      part({4, 6, 5, 9});
      part({8, 6, 9, 9});
      part({5, 8, 8, 9});
      break;
    default: {
      // two strokes that cross, each a thin box on its corner
      constexpr float from = 3.8F;
      constexpr float to = 9.2F;
      constexpr float thick = 0.8F;
      const auto stroke = [&](float x0, float x1, float slope) {
        const std::array<gfx::Point, 4> corners{
            {{box.x0 + x0 - thick, box.y0 + from + (slope * thick)},
             {box.x0 + x0 + thick, box.y0 + from - (slope * thick)},
             {box.x0 + x1 + thick, box.y0 + to - (slope * thick)},
             {box.x0 + x1 - thick, box.y0 + to + (slope * thick)}}};
        canvas.fill_convex_polygon(corners, {.color = color});
      };
      stroke(from, to, 1);
      stroke(to, from, -1);
      break;
    }
  }
}

// The colors a part of the frame is drawn in: the accent, or without the focus
// a gray in its place.
gfx::Color colored(const Theme& theme, bool active, float step) {
  constexpr float pale = 0.84F;
  constexpr float on_dark = 0.55F;
  if (active) {
    return tone(theme.accent, step);
  }
  // paler steps around a gray
  constexpr float less = 0.25F;
  const float at = 1 + ((step - 1) * less);
  return theme.dark ? tone(tone(theme.paper, 1 + (on_dark * less)), at)
                    : tone(theme.paper, pale * at);
}

// A gray of the metal, which is lighter without the focus.
gfx::Color plain(const Theme& theme, bool active, std::uint8_t measured) {
  constexpr float paler = 0.4F;
  const gfx::Color color = metal(theme, measured);
  return active ? color : mix(color, metal(theme, 0xFF), paler);
}

// The metal of the title bar from \a rect.y0 to \a rect.y1.
void draw_metal_bar(gfx::Canvas& canvas, const Theme& theme,
                    const gfx::Rect& rect, bool active) {
  constexpr std::uint8_t top = 0xE0;
  constexpr std::uint8_t light = 0xEF;
  constexpr std::uint8_t middle = 0xD6;
  constexpr std::uint8_t bottom = 0x97;
  constexpr std::uint8_t last = 0x81;
  constexpr float light_at = 0.13F;
  constexpr float middle_at = 0.33F;
  fill(
      canvas, rect,
      gfx::Paint{
          .gradient = gfx::LinearGradient{
              .p0 = {rect.x0, rect.y0},
              .p1 = {rect.x0, rect.y1},
              .stops = {{{.offset = 0, .color = plain(theme, active, top)},
                         {.offset = light_at,
                          .color = plain(theme, active, light)},
                         {.offset = middle_at,
                          .color = plain(theme, active, middle)},
                         {.offset = 1, .color = plain(theme, active, bottom)}}},
              .count = 4}});
  gfx::Rect edge = rect;
  draw_lines(canvas, edge, plain(theme, active, last), Border::bottom);
}

// The accent of the title bar in \a part, a piece of the bar \a bar.
void draw_colored_part(gfx::Canvas& canvas, const Theme& theme,
                       const gfx::Rect& bar, const gfx::Rect& part,
                       bool active) {
  if (!has_area(part)) {
    return;
  }
  constexpr float light = 1.41F;
  constexpr float from = 1.22F;
  constexpr float to = 0.7F;
  constexpr float dark = 0.51F;
  canvas.save();
  canvas.clip_rect(part);
  fill(canvas, bar,
       gradient(bar, colored(theme, active, from), colored(theme, active, to)));
  gfx::Rect edge = bar;
  draw_lines(canvas, edge, colored(theme, active, light), Border::top);
  draw_lines(canvas, edge, colored(theme, active, dark), Border::bottom);
  canvas.restore();
}

}  // namespace

CruxWindowDecorator::CruxWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool CruxWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool CruxWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool CruxWindowDecorator::is_enabled(Region button) const {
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

int CruxWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float CruxWindowDecorator::bar_width() const {
  const auto count = static_cast<float>(button_count());
  return std::max(content_size().w, count * button_step);
}

gfx::Rect CruxWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : frame_left;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_left, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect CruxWindowDecorator::bounds() const {
  // the window manager drew no shadow
  return frame_rect();
}

std::vector<gfx::Rect> CruxWindowDecorator::footprint() const {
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

gfx::Rect CruxWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the frame, which resizes, and the content
  constexpr float resize_top = 3;
  return {0, resize_top - title_bar_height, bar_width(), 0};
}

gfx::Rect CruxWindowDecorator::button_rect(Region button) const {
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
      frame.x1 - button_inset - (static_cast<float>(place) * button_step);
  const float top = frame.y0 + button_top;
  return {right - button_size.w, top, right, top + button_size.h};
}

gfx::Rect CruxWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
CruxWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame itself: strips along the edges, and corners of two arms each
  const gfx::Rect frame = frame_rect();
  const float corner = corner_length_of(frame);
  const float left = frame.x0 + frame_left;
  const float right = frame.x1 - frame_width;
  // a title bar is lower than the frame is wide elsewhere
  const float top =
      has_title_bar() ? title_bar_rect().y0 : frame.y0 + frame_left;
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

Region CruxWindowDecorator::region_at(gfx::Point where) const {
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

void CruxWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void CruxWindowDecorator::draw(DrawContext& context) {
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
  // both black lines, and what lies between them
  fill(canvas, frame,
       context.palette.get(is_focus() ? ColorRole::window_border
                                      : ColorRole::window_inactive_border));
  draw_sides(context, frame);
  if (has_title_bar()) {
    draw_bar(context, {frame.x0 + line_width, frame.y0 + line_width,
                       frame.x1 - (2 * line_width), -line_width});
    for (const Region button : buttons) {
      draw_button(context, button);
    }
  }
  canvas.restore();
}

void CruxWindowDecorator::draw_sides(DrawContext& context,
                                     const gfx::Rect& frame) const {
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const bool active = is_focus();
  constexpr std::array<float, 3> steps{1.26F, 0.96F, 0.72F};
  constexpr std::array<std::uint8_t, 3> grays{0xEF, 0xCF, 0x7E};
  // the lines between the black ones
  const gfx::Rect inside{frame.x0 + line_width, frame.y0 + line_width,
                         frame.x1 - (2 * line_width),
                         frame.y1 - (2 * line_width)};
  // where the accent below ends: after two fifths, in squares
  constexpr float share = 0.37F;
  constexpr float start = 28;
  constexpr float block = 5;
  constexpr float gap = 3;
  const float end = std::min(
      inside.x0 + std::floor((frame.width() * share) + start), inside.x1);
  gfx::Rect left = inside;
  for (std::size_t i = 0; i < steps.size(); i++) {
    const gfx::Color color = colored(theme, active, steps.at(i));
    const gfx::Color gray = plain(theme, active, grays.at(i));
    const auto from_left = static_cast<float>(i);
    const auto from_edge = static_cast<float>(steps.size() - 1 - i);
    draw_lines(canvas, left, color, Border::left);
    const float x = inside.x1 - from_edge - line_width;
    fill(canvas, gfx::Rect{x, inside.y0, x + line_width, inside.y1 - from_edge},
         gray);
    const float y = inside.y1 - from_edge - line_width;
    fill(canvas,
         gfx::Rect{inside.x0 + 3 - from_left, y, inside.x1 - from_edge,
                   y + line_width},
         gray);
    // the last part and the two that have come loose, each with a dark end
    float at = end;
    for (float first = inside.x0 + from_left; at - first > 0;) {
      const float last = std::min(at, inside.x1 - from_edge);
      fill(canvas, gfx::Rect{first, y, last, y + line_width}, color);
      fill(canvas, gfx::Rect{last - line_width, y, last, y + line_width},
           shadow(active ? 0.5F : 0.15F));
      if (at > end + block + gap || last < at) {
        break;
      }
      first = at + gap;
      at += block + gap;
    }
    if (!has_title_bar()) {
      const float top = inside.y0 + from_left;
      fill(canvas,
           gfx::Rect{inside.x0 + from_left, top, inside.x1 - from_edge,
                     top + line_width},
           gray);
    }
  }
}

void CruxWindowDecorator::draw_bar(DrawContext& context,
                                   const gfx::Rect& bar) const {
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const bool active = is_focus();
  draw_metal_bar(canvas, theme, bar, active);

  // the title, as much of it as leaves room for the squares
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
  const float room =
      std::max(0.0F, buttons_left() - title_left - title_gap - cascade_width);
  const std::string shown =
      system.string_width(title(), role) <= room
          ? title()
          : system.truncate(title(), room, text::TruncationMode::end, role);
  const float width = shown.empty() ? 0 : system.string_width(shown, role);

  // the accent ends in stairs, and squares have come loose from it
  const float end = title_left + std::ceil(std::min(width, room)) + title_gap;
  const float limit = std::max(bar.x0, buttons_left() - button_gap);
  constexpr float dark_end = 0.55F;
  constexpr float pale_end = 0.12F;
  const float edge = active ? dark_end : pale_end;
  canvas.save();
  canvas.clip_rect({bar.x0, bar.y0, limit, bar.y1});
  const int steps = static_cast<int>(std::ceil(bar.height() / stair));
  for (int step = 0; step < steps; step++) {
    const float along = static_cast<float>(step) * stair;
    const float y = bar.y0 + along;
    const float right = end + along;
    const gfx::Rect part{bar.x0, y, right, std::min(y + stair, bar.y1)};
    // its shadow on the metal, then its dark end
    fill(canvas, part.offset_by_copy(line_width, line_width), shadow(edge / 3));
    draw_colored_part(canvas, theme, bar, part, active);
    fill(canvas, gfx::Rect{right - line_width, part.y0, right, part.y1},
         shadow(edge));
  }
  for (const gfx::Point& each : loose) {
    const gfx::Rect box{end + each.x, bar.y0 + each.y, end + each.x + square,
                        std::min(bar.y0 + each.y + square, bar.y1)};
    fill(canvas, box.offset_by_copy(line_width, line_width), shadow(edge / 3));
    draw_colored_part(canvas, theme, bar, box, active);
    gfx::Rect lines = box;
    draw_lines(canvas, lines, shadow(edge), lower);
    draw_lines(canvas, lines, hex(0xFFFFFF, edge * 0.7F), upper);
  }
  canvas.restore();

  if (shown.empty() || !(room > 0)) {
    return;
  }
  const text::FontHeight height = system.height(role);
  const float baseline =
      ((bar.y0 + bar.y1) / 2) + ((height.ascent - height.descent) / 2);
  canvas.save();
  canvas.clip_rect({title_left, bar.y0, title_left + room, bar.y1});
  system.shape(shown, role)
      .draw(canvas, {title_left, std::round(baseline)},
            {.color = context.palette.get(
                 active ? ColorRole::window_text
                        : ColorRole::window_inactive_text)});
  canvas.restore();
}

float CruxWindowDecorator::buttons_left() const {
  float left = frame_rect().x1 - button_inset;
  for (const Region region : buttons) {
    if (const gfx::Rect button = button_rect(region); has_area(button)) {
      left = std::min(left, button.x0);
    }
  }
  return left;
}

void CruxWindowDecorator::draw_button(DrawContext& context,
                                      Region button) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  constexpr Plate rest{
      .light = 0xF7, .second = 0, .from = 0xDF, .to = 0xB6, .shade = 0x8F};
  constexpr Plate hot{
      .light = 0xFE, .second = 0, .from = 0xFF, .to = 0xEE, .shade = 0xBA};
  constexpr Plate held{
      .light = 0xAD, .second = 0, .from = 0x9E, .to = 0x7D, .shade = 0x64};
  const Plate* plate = &rest;
  if (is_pressed(button)) {
    plate = &held;
  } else if (hover() == button) {
    plate = &hot;
  }
  gfx::Rect inside = area;
  constexpr std::uint8_t line = 0x6C;
  constexpr std::uint8_t dark = 0x3C;
  draw_lines(canvas, inside, metal(theme, line), upper);
  draw_lines(canvas, inside, metal(theme, dark), lower);
  draw_plate(canvas, theme, inside, *plate);
  const float strength = is_focus() ? 1.0F : 0.6F;
  draw_symbol(canvas, area, button, theme.ink.with_alpha(strength));
}

}  // namespace cruxlook::details
