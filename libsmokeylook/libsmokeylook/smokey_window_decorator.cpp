// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsmokeylook/private/smokey_window_decorator.hpp>

#include <libsmokeylook/private/smokey_colors.hpp>
#include <libsmokeylook/private/smokey_control_look.hpp>
#include <libsmokeylook/private/smokey_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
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

namespace smokeylook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/smokey-look.md, "Window frame".
// The border at the sides, below and above a window without a title bar: a line
// and two pixels in the color of windows
constexpr float frame_width = 3;
constexpr float title_height = 19;
// how much of the border resizes above
constexpr float resize_top = 3;

// The title bar between its two lines, and the rows of its upper part
constexpr float bar_top = 18;
constexpr float bar_bottom = 1;
constexpr float upper_rows = 7;

// The buttons: each has as much of the bar below the rows that resize, up to
// the content's end
constexpr gfx::Size button_size{18, 15};
constexpr float button_right = 0;
constexpr float least_title = 30;
// the round glass at its right, which begins a row above it
constexpr gfx::Size glass_size{14, 15};

// The title: its distance from the end of the bar and from the buttons
constexpr float title_left = 4;
constexpr float title_right = 4;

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

// The signs of the buttons, as measured: '#' is black, a digit so many tenths
// of it, as their edges are soft
constexpr auto close_rows = std::to_array<std::string_view>(
    {"45....54", "2#6..6#3", ".5#54#5.", "..8##8..", "..6666..", ".472164.",
     "273..373", "33....33"});
constexpr auto zoom_rows = std::to_array<std::string_view>(
    {".....22.....", "...6####6...", "..8#6336#8..", ".6#3....3#6.",
     ".#6......6#.", "2#3......3#2", "2#3......3#2", ".84......48.",
     ".472....274.", "..57422475..", "...467763..."});
constexpr auto minimize_rows =
    std::to_array<std::string_view>({".33.", "3##3", "1661"});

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

// Where a sign begins in the glass.
gfx::Point sign_place(Region button) {
  switch (button) {
    case Region::minimize_button:
      return {5, 6};
    case Region::zoom_button:
      return {1, 2};
    default:
      return {3, 4};
  }
}

// The place of the glass in a button's area.
gfx::Rect glass_in(const gfx::Rect& area) {
  return {area.x1 - glass_size.w, area.y0 - 1, area.x1,
          area.y0 - 1 + glass_size.h};
}

// A translucent black that turns into white, or into another black, from the
// top of \a rect down.
gfx::Paint glass(const gfx::Rect& rect, const gfx::Color& upper,
                 const gfx::Color& lower) {
  constexpr float half = 0.5F;
  constexpr float below = 0.52F;
  return {.gradient = gfx::LinearGradient{
              .p0 = {rect.x0, rect.y0},
              .p1 = {rect.x0, rect.y1},
              .stops = {{{.offset = 0, .color = upper},
                         {.offset = half, .color = upper.with_alpha(0)},
                         {.offset = below, .color = lower.with_alpha(0)},
                         {.offset = 1, .color = lower}}},
              .count = 4}};
}

// How much there is of a streak at \a part of the way along the title bar:
// nothing at the left end, more and more towards the middle, and nothing behind
// the buttons.
float streak_strength(float part) {
  constexpr float full_from = 0.55F;
  constexpr float full_to = 0.82F;
  constexpr float gone = 0.97F;
  if (part <= 0 || part >= gone) {
    return 0;
  }
  if (part < full_from) {
    const float way = part / full_from;
    return way * way;
  }
  return part <= full_to ? 1 : (gone - part) / (gone - full_to);
}

}  // namespace

SmokeyWindowDecorator::SmokeyWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool SmokeyWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool SmokeyWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool SmokeyWindowDecorator::is_enabled(Region button) const {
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

float SmokeyWindowDecorator::buttons_width() const {
  return button_size.w *
         static_cast<float>(std::ranges::count_if(
             buttons, [this](Region button) { return is_enabled(button); }));
}

float SmokeyWindowDecorator::bar_width() const {
  return std::max(content_size().w,
                  buttons_width() + button_right + least_title);
}

gfx::Rect SmokeyWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_height : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect SmokeyWindowDecorator::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> SmokeyWindowDecorator::footprint() const {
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

gfx::Rect SmokeyWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the frame, which resizes, and the content
  return {0, resize_top - title_height, bar_width(), 0};
}

gfx::Rect SmokeyWindowDecorator::button_rect(Region button) const {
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
  const float right =
      bar_width() - button_right - (static_cast<float>(place) * button_size.w);
  const float top = resize_top - title_height;
  return {right - button_size.w, top, right, top + button_size.h};
}

gfx::Rect SmokeyWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
SmokeyWindowDecorator::resize_areas() const {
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

Region SmokeyWindowDecorator::region_at(gfx::Point where) const {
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

void SmokeyWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void SmokeyWindowDecorator::draw(DrawContext& context) {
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

void SmokeyWindowDecorator::draw_edge(DrawContext& context) const {
  gfx::Canvas& canvas = context.canvas;
  gfx::Rect inside = frame_rect();
  // the same without the focus
  draw_lines(
      canvas, inside,
      context.palette.get(is_focus() ? ColorRole::window_border
                                     : ColorRole::window_inactive_border));
  // the stripes of the frame go on in those of menus
  constexpr float step = 4;
  const float rows = std::ceil(-inside.y0 / step) * step;
  canvas.save();
  canvas.clip_rect(inside);
  draw_paper(canvas, {inside.x0, -rows, inside.x1, inside.y1},
             theme_of(context.palette));
  canvas.restore();
}

void SmokeyWindowDecorator::draw_title_bar(DrawContext& context) const {
  gfx::Canvas& canvas = context.canvas;
  const float width = bar_width();
  const gfx::Rect frame = frame_rect();
  const gfx::Rect bar{frame.x0 + line_width, -bar_top, frame.x1 - line_width,
                      -bar_bottom};
  const TitleFaces faces = title_faces(theme_of(context.palette));
  const float middle = bar.y0 + upper_rows;
  draw_face(canvas, {bar.x0, bar.y0, bar.x1, middle}, faces.upper);
  draw_face(canvas, {bar.x0, middle, bar.x1, bar.y1}, faces.lower);
  fill(canvas, {bar.x0, bar.y1, bar.x1, bar.y1 + line_width}, faces.lower.line);
  draw_streaks(canvas, bar);
  for (const Region button : buttons) {
    draw_button(context, button);
  }
  const float right = width - button_right - buttons_width() - title_right;
  draw_title(context, {title_left, bar.y0, right, bar.y1});
}

void SmokeyWindowDecorator::draw_streaks(gfx::Canvas& canvas,
                                         const gfx::Rect& bar) {
  // as measured: one every 12 pixels, two of which stay free, and it leans by
  // four pixels to the right over the height of the bar
  constexpr float step = 12;
  constexpr float streak = 10;
  constexpr float lean = 2;
  constexpr float first = 4;
  constexpr float strongest = 0.125F;
  // more than that are on no screen
  constexpr float most = 1024;
  const auto count = static_cast<int>(std::min(bar.width() / step, most));
  canvas.save();
  canvas.clip_rect(bar);
  for (int i = 0; i < count; i++) {
    const float left = first + (static_cast<float>(i) * step);
    const float middle = left + (streak / 2) - bar.x0;
    const float alpha = strongest * streak_strength(middle / bar.width());
    if (alpha > 0) {
      const std::array<gfx::Point, 4> corners{{{left + lean, bar.y0},
                                               {left + streak + lean, bar.y0},
                                               {left + streak - lean, bar.y1},
                                               {left - lean, bar.y1}}};
      canvas.fill_convex_polygon(corners, {.color = white.with_alpha(alpha)});
    }
  }
  canvas.restore();
}

void SmokeyWindowDecorator::draw_button(DrawContext& context,
                                        Region button) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Rect disk = glass_in(area);
  constexpr float rim = 1.4F;
  const gfx::Rect inside = disk.inset_by_copy(rim, rim);
  // of the size of an ellipse: no radius is larger than half of a side
  const gfx::Radii round = gfx::Radii::uniform(disk.height() / 2);
  const gfx::RRect outer{.rect = disk, .radii = round};
  const gfx::RRect inner{.rect = inside, .radii = round};
  if (is_pressed(button)) {
    // the whole glass gets darker, most at its lower rim
    const auto shade = [&disk](float upper, float lower) {
      return gfx::Paint{
          .gradient = gfx::LinearGradient{
              .p0 = {disk.x0, disk.y0},
              .p1 = {disk.x0, disk.y1},
              .stops = {{{.offset = 0, .color = black.with_alpha(upper)},
                         {.offset = 1, .color = black.with_alpha(lower)}}},
              .count = 2}};
    };
    canvas.fill_ellipse(inside, shade(0.12F, 0.24F));
    canvas.fill_ring(outer, inner, shade(0.34F, 0.64F));
  } else {
    canvas.fill_ellipse(
        inside, glass(disk, black.with_alpha(0.04F), white.with_alpha(0.26F)));
    canvas.fill_ring(
        outer, inner,
        glass(disk, black.with_alpha(0.48F), white.with_alpha(0.34F)));
  }
  const gfx::Point place = sign_place(button);
  const std::span<const std::string_view> rows = sign_of(button);
  draw_sign(canvas,
            {disk.x0 + place.x, disk.y0 + place.y,
             disk.x0 + place.x + static_cast<float>(rows.front().size()),
             disk.y0 + place.y + static_cast<float>(rows.size())},
            rows, black, 1);
}

void SmokeyWindowDecorator::draw_title(DrawContext& context,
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
}

}  // namespace smokeylook::details
