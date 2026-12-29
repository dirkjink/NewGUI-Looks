// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libxfcelook/private/xfce_window_decorator.hpp>

#include <libxfcelook/private/xfce_colors.hpp>
#include <libxfcelook/private/xfce_control_look.hpp>
#include <libxfcelook/private/xfce_drawing.hpp>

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

namespace xfcelook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/xfce-look.md, "Window frame".
// The frame around the window: a black line, a light edge above and at the
// left, a double darker one below and at the right, and the color of the window
constexpr float frame_width = 6;
constexpr float title_bar_height = 22;
// How far the first rows of the frame begin from its sides: the corner of the
// black line, and of what is inside it
constexpr std::array<float, 5> outer_corner{5, 3, 2, 1, 1};
constexpr std::array<float, 4> inner_corner{4, 2, 1, 1};

// The tab with the title: how far it begins from the left edge of the frame,
// its distance from the buttons and its rows, the last of which is its line
constexpr float tab_left = 12;
constexpr float tab_gap = 5;
constexpr float tab_height = 20;

// The pieces in the color of the tab at the two lower corners
constexpr float piece_length = 15;
constexpr float piece_width = 5;

// The buttons, this far from the upper line of the title bar, from the window's
// line and from each other
constexpr gfx::Size button_size{17, 17};
constexpr float button_top = 2;
constexpr float button_inset = 5;
constexpr float button_gap = 2;
constexpr float button_step = button_size.w + button_gap;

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

// The signs of the buttons, as measured
constexpr auto close_sign = std::to_array<std::string_view>(
    {"##.....##", "###...###", ".###.###.", "..#####..", "...###...",
     "..#####..", ".###.###.", "###...###", "##.....##"});
constexpr auto zoom_sign = std::to_array<std::string_view>(
    {"#########", "#########", "##.....##", "##.....##", "##.....##",
     "##.....##", "##.....##", "#########", "#########"});
// a hole stays free of the shadow
constexpr auto minimize_sign = std::to_array<std::string_view>(
    {"#####", "#####", "##o##", "#####", "#####"});

// What is inside the black line. Its corners are cut in steps, so that nothing
// may be drawn with one rectangle there.
class Inside {
 public:
  Inside(gfx::Canvas& canvas, const gfx::Rect& rect)
      : canvas_(&canvas), rect_(rect) {}

  // Fills the part of \a area that lies inside.
  void fill(const gfx::Rect& area, const gfx::Color& color) const {
    fill_shape(*canvas_, rect_, inner_corner, area, color);
  }

  // Fills the part of \a area that lies in \a shape, whose first and last rows
  // begin at \a corner.
  static void fill_shape(gfx::Canvas& canvas, const gfx::Rect& shape,
                         std::span<const float> corner, const gfx::Rect& area,
                         const gfx::Color& color) {
    const auto rows = static_cast<float>(corner.size());
    if (shape.height() < 2 * rows || shape.width() < 2 * corner.front()) {
      details::fill(canvas, area & shape, color);
      return;
    }
    details::fill(
        canvas,
        area & gfx::Rect{shape.x0, shape.y0 + rows, shape.x1, shape.y1 - rows},
        color);
    float row = 0;
    for (const float cut : corner) {
      for (const float y : {shape.y0 + row, shape.y1 - row - line_width}) {
        details::fill(
            canvas,
            area & gfx::Rect{shape.x0 + cut, y, shape.x1 - cut, y + line_width},
            color);
      }
      row += line_width;
    }
  }

 private:
  gfx::Canvas* canvas_;
  gfx::Rect rect_;
};

// Draws the border: the color of windows and its edges. \a inside is what lies
// inside the black line.
void draw_border(gfx::Canvas& canvas, const gfx::Rect& inside,
                 const Surface& paper) {
  const Inside area(canvas, inside);
  area.fill(inside, paper.face);
  // light above and at the left, where it follows the corner
  constexpr float last_row = 2;  // of the corner in which it is wider
  area.fill({inside.x0, inside.y0, inside.x1, inside.y0 + line_width},
            paper.light);
  area.fill({inside.x0, inside.y0, inside.x0 + inner_corner.front(),
             inside.y0 + last_row},
            paper.light);
  area.fill({inside.x0, inside.y0, inside.x0 + last_row, inside.y0 + 4},
            paper.light);
  area.fill({inside.x0, inside.y0, inside.x0 + line_width, inside.y1},
            paper.light);
  // two darker lines below and at the right, also around the corners
  for (const float at : {2.0F, 1.0F}) {
    const gfx::Color& color = at > 1 ? paper.mid : paper.dark;
    area.fill({inside.x0, inside.y1 - at, inside.x1, inside.y1 - at + 1},
              color);
    area.fill({inside.x1 - at, inside.y0 + 4, inside.x1 - at + 1, inside.y1},
              color);
    area.fill(
        {inside.x1 - at - 1, inside.y0 + 2, inside.x1 - at, inside.y0 + 4},
        color);
  }
  area.fill({inside.x1 - 4, inside.y0 + 1, inside.x1 - 3, inside.y0 + 2},
            paper.light);
}

// Draws the pieces in the accent at the two lower corners.
void draw_pieces(gfx::Canvas& canvas, const gfx::Rect& inside,
                 const Surface& accent) {
  // an angle at either side: a piece of the border below and one beside it
  const float length =
      std::min({piece_length, inside.width() / 2, inside.height()});
  if (length < piece_length) {
    return;
  }
  const Inside area(canvas, inside);
  const float top = inside.y1 - length;
  const float below = inside.y1 - piece_width;
  const auto draw = [&](bool left) {
    // a rectangle from \a from to \a to pixels from the side of the window
    const auto from_side = [&](float from, float to, float y0, float y1) {
      return left ? gfx::Rect{inside.x0 + from, y0, inside.x0 + to, y1}
                  : gfx::Rect{inside.x1 - to, y0, inside.x1 - from, y1};
    };
    const gfx::Color& outer = left ? accent.light : accent.dark;
    area.fill(from_side(0, piece_width, top, inside.y1), accent.face);
    area.fill(from_side(0, length, below, inside.y1), accent.face);
    // the edge inside, and the ends
    area.fill(from_side(left ? 1 : 0, piece_width, top, top + 1), accent.dark);
    area.fill(from_side(piece_width - 1, piece_width, top, below), accent.dark);
    area.fill(from_side(piece_width, length, below, below + 1), accent.dark);
    area.fill(from_side(length - 1, length, below, inside.y1), accent.dark);
    // the outer edge, which follows the corner
    area.fill(from_side(0, 1, top + 1, inside.y1 - 4), outer);
    area.fill(from_side(1, 2, inside.y1 - 4, inside.y1 - 2), outer);
    area.fill(from_side(2, 4, inside.y1 - 2, inside.y1 - 1), accent.dark);
    area.fill(from_side(0, length, inside.y1 - 1, inside.y1), accent.dark);
  };
  draw(true);
  draw(false);
}

}  // namespace

XfceWindowDecorator::XfceWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool XfceWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool XfceWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool XfceWindowDecorator::is_enabled(Region button) const {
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

int XfceWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float XfceWindowDecorator::bar_width() const {
  const auto count = static_cast<float>(button_count());
  return std::max(content_size().w, count * button_step);
}

gfx::Rect XfceWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect XfceWindowDecorator::bounds() const {
  // xfwm4 4.0 draws no shadow
  return frame_rect();
}

std::vector<gfx::Rect> XfceWindowDecorator::footprint() const {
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

gfx::Rect XfceWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the frame, which resizes, and the content
  constexpr float resize_top = 3;
  return {0, resize_top - title_bar_height, bar_width(), 0};
}

gfx::Rect XfceWindowDecorator::button_rect(Region button) const {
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
  const float right = frame.x1 - line_width - button_inset -
                      (static_cast<float>(place) * button_step);
  const float top = frame.y0 + line_width + button_top;
  return {right - button_size.w, top, right, top + button_size.h};
}

gfx::Rect XfceWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
XfceWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame itself: strips along the edges, and corners of two arms each
  const gfx::Rect frame = frame_rect();
  const float corner = corner_length_of(frame);
  const float left = frame.x0 + frame_width;
  const float right = frame.x1 - frame_width;
  // the last button of a title bar reaches into the frame
  const float beside = std::max(right, frame.x1 - line_width - button_inset);
  // a title bar is lower than the frame is wide elsewhere
  const float top =
      has_title_bar() ? title_bar_rect().y0 : frame.y0 + frame_width;
  const float bottom = frame.y1 - frame_width;
  const float from_x = frame.x0 + corner;
  const float to_x = frame.x1 - corner;
  const float from_y = frame.y0 + corner;
  const float to_y = frame.y1 - corner;
  return {
      {.rect = {frame.x0, from_y, left, to_y}, .region = Region::left_border},
      {.rect = {beside, from_y, frame.x1, to_y},
       .region = Region::right_border},
      {.rect = {from_x, frame.y0, to_x, top}, .region = Region::top_border},
      {.rect = {from_x, bottom, to_x, frame.y1},
       .region = Region::bottom_border},
      {.rect = {frame.x0, frame.y0, from_x, top},
       .region = Region::left_top_corner},
      {.rect = {frame.x0, top, left, from_y},
       .region = Region::left_top_corner},
      {.rect = {to_x, frame.y0, frame.x1, top},
       .region = Region::right_top_corner},
      {.rect = {beside, top, frame.x1, from_y},
       .region = Region::right_top_corner},
      {.rect = {frame.x0, bottom, from_x, frame.y1},
       .region = Region::left_bottom_corner},
      {.rect = {frame.x0, to_y, left, bottom},
       .region = Region::left_bottom_corner},
      {.rect = {to_x, bottom, right, frame.y1},
       .region = Region::right_bottom_corner},
      {.rect = {beside, to_y, frame.x1, bottom},
       .region = Region::right_bottom_corner}};
}

Region XfceWindowDecorator::region_at(gfx::Point where) const {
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

void XfceWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void XfceWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  const Theme theme = theme_of(context.palette);
  const Surface paper = surface_of(theme.paper);
  const Surface accent = surface_of(is_focus() ? theme.chosen : theme.pressed);
  const gfx::Color line =
      context.palette.get(is_focus() ? ColorRole::window_border
                                     : ColorRole::window_inactive_border);
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  Inside::fill_shape(canvas, frame, outer_corner, frame, line);
  const gfx::Rect inside = frame.inset_by_copy(line_width, line_width);
  if (has_area(inside)) {
    draw_border(canvas, inside, paper);
    draw_pieces(canvas, inside, accent);
    if (has_title_bar()) {
      draw_tab(context, accent);
      // the line above the content
      constexpr float cut = 7;
      fill(canvas, gfx::Rect{frame.x0 + cut, -line_width, frame.x1 - cut, 0},
           paper.mid);
      for (const Region button : buttons) {
        draw_button(context, button, paper);
      }
    }
  }
  canvas.restore();
}

void XfceWindowDecorator::draw_tab(DrawContext& context,
                                   const Surface& accent) const {
  const gfx::Rect frame = frame_rect();
  const float top = frame.y0 + line_width;
  const gfx::Rect tab{frame.x0 + tab_left, top, tab_end(), top + tab_height};
  // the last rows get narrower: how far their line is from the side, and how
  // long it is
  struct Row {
    float inset = 0;
    float length = 1;
  };
  constexpr std::array<Row, 5> last{{{.inset = 1},
                                     {.inset = 1},
                                     {.inset = 2},
                                     {.inset = 3, .length = 2},
                                     {.inset = 5}}};
  if (tab.width() < 2 * (last.back().inset + 1)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const float straight = tab.y1 - static_cast<float>(last.size());
  fill(canvas, {tab.x0, tab.y0, tab.x1, straight}, accent.face);
  fill(canvas, {tab.x0 + 1, tab.y0, tab.x1 - 1, tab.y0 + 1}, accent.light);
  for (const float x : {tab.x0, tab.x1 - 1}) {
    fill(canvas, {x, tab.y0 + 1, x + 1, straight}, accent.dark);
  }
  float y = straight;
  for (const Row& row : last) {
    const float left = tab.x0 + row.inset;
    const float right = tab.x1 - row.inset;
    fill(canvas, {left, y, right, y + 1}, accent.dark);
    if (y + 1 < tab.y1) {
      fill(canvas, {left + row.length, y, right - row.length, y + 1},
           accent.face);
    }
    y += 1;
  }
  draw_title(context, tab);
}

float XfceWindowDecorator::tab_end() const {
  float left = frame_rect().x1 - tab_left + tab_gap;
  for (const Region region : buttons) {
    if (const gfx::Rect button = button_rect(region); has_area(button)) {
      left = std::min(left, button.x0);
    }
  }
  return left - tab_gap;
}

void XfceWindowDecorator::draw_button(DrawContext& context, Region button,
                                      const Surface& paper) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  gfx::Color face = paper.face;
  if (is_pressed(button)) {
    // a sunk box, whose upper right and lower left corner stay free
    face = paper.mid;
    fill(canvas, area.inset_by_copy(line_width, line_width), face);
    fill(canvas, {area.x0, area.y0, area.x1 - 1, area.y0 + 1}, paper.dark);
    fill(canvas, {area.x0, area.y0, area.x0 + 1, area.y1 - 1}, paper.dark);
    fill(canvas, {area.x0 + 1, area.y1 - 1, area.x1, area.y1}, paper.light);
    fill(canvas, {area.x1 - 1, area.y0 + 1, area.x1, area.y1}, paper.light);
  }
  std::span<const std::string_view> sign = close_sign;
  if (button != Region::close_button) {
    sign = button == Region::zoom_button
               ? std::span<const std::string_view>(zoom_sign)
               : std::span<const std::string_view>(minimize_sign);
  }
  const auto width = static_cast<float>(sign.front().size());
  const gfx::Rect place = gfx::Rect{0, 0, width, width}.offset_by_copy(
      area.x0 + ((area.width() - width) / 2),
      area.y0 + ((area.height() - width) / 2));
  const auto draw = [&](float by, const gfx::Color& color) {
    draw_pattern(canvas, place.offset_by_copy(0, by), sign, '#', color);
  };
  // two shades below it, one when it is gray itself
  if (is_focus()) {
    draw(2, paper.mid);
    draw(1, paper.dark);
    draw(0, theme_of(context.palette).ink);
  } else {
    draw(1, paper.mid);
    draw(0, paper.dark);
  }
  draw_pattern(canvas, place, sign, 'o', face);
}

void XfceWindowDecorator::draw_title(DrawContext& context,
                                     const gfx::Rect& tab) const {
  constexpr float room = 6;
  const gfx::Rect area = tab.inset_by_copy(room, 0);
  if (!has_area(area) || title().empty()) {
    return;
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
  // in the middle
  const float left = std::max(
      area.x0, (area.x0 + area.x1 - system.string_width(shown, role)) / 2);
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(canvas, {std::round(left), std::round(baseline)},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace xfcelook::details
