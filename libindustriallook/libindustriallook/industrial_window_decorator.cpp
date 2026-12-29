// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libindustriallook/private/industrial_window_decorator.hpp>

#include <libindustriallook/private/industrial_colors.hpp>
#include <libindustriallook/private/industrial_control_look.hpp>
#include <libindustriallook/private/industrial_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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
#include <string>
#include <vector>

namespace industriallook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::Border;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/industrial-look.md, "Window frame".
// The frame around the window: a black line, a light or dark edge, two pixels
// in the color of the border, and a black line around the content
constexpr float frame_width = 5;
constexpr float frame_radius = 5;
// The title bar between the black line above it and the one below it
constexpr float title_height = 19;
constexpr float title_bar_height = title_height + (2 * line_width);

// The buttons, this far from the upper line of the title bar, from the window's
// line and from each other
constexpr gfx::Size button_size{15, 15};
constexpr float button_top = 2;
constexpr float button_inset = 4;
constexpr float button_gap = 2;
constexpr float button_step = button_size.w + button_gap;

// How far below the title bar the border has got its lighter color
constexpr float side_run = 32;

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

// The sign of a button in \a box: a line, a window or a cross, 9 x 9.
void draw_symbol(gfx::Canvas& canvas, const gfx::Rect& box, Region button,
                 const gfx::Color& color) {
  constexpr float at = 3;
  const auto draw = [&](const gfx::Rect& part) {
    fill(canvas, part.offset_by_copy(box.x0 + at, box.y0 + at), color);
  };
  switch (button) {
    case Region::minimize_button:
      draw({0, 7, 9, 9});
      break;
    case Region::zoom_button:
      draw({0, 0, 9, 2});
      draw({0, 2, 1, 8});
      draw({8, 2, 9, 8});
      draw({0, 8, 9, 9});
      break;
    default:
      // the arms get closer until they meet, and apart again
      for (const float y : {0.0F, 8.0F}) {
        draw({0, y, 2, y + 1});
        draw({7, y, 9, y + 1});
      }
      for (const float y : {1.0F, 7.0F}) {
        draw({0, y, 3, y + 1});
        draw({6, y, 9, y + 1});
      }
      for (const float y : {2.0F, 6.0F}) {
        draw({1, y, 4, y + 1});
        draw({5, y, 8, y + 1});
      }
      draw({2, 3, 7, 4});
      draw({3, 4, 6, 5});
      draw({2, 5, 7, 6});
      break;
  }
}

}  // namespace

IndustrialWindowDecorator::IndustrialWindowDecorator(
    const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool IndustrialWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool IndustrialWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool IndustrialWindowDecorator::is_enabled(Region button) const {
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

int IndustrialWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float IndustrialWindowDecorator::bar_width() const {
  const auto count = static_cast<float>(button_count());
  return std::max(content_size().w, count * button_step);
}

gfx::Rect IndustrialWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect IndustrialWindowDecorator::bounds() const {
  // the window managers of the time drew no shadow
  return frame_rect();
}

std::vector<gfx::Rect> IndustrialWindowDecorator::footprint() const {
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

gfx::Rect IndustrialWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the frame, which resizes, and the line below it
  constexpr float resize_top = 3;
  return {0, resize_top - title_bar_height, bar_width(), 0};
}

gfx::Rect IndustrialWindowDecorator::button_rect(Region button) const {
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

gfx::Rect IndustrialWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
IndustrialWindowDecorator::resize_areas() const {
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

Region IndustrialWindowDecorator::region_at(gfx::Point where) const {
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

void IndustrialWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void IndustrialWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  const Theme theme = theme_of(context.palette);
  const gfx::Color line =
      context.palette.get(is_focus() ? ColorRole::window_border
                                     : ColorRole::window_inactive_border);
  const Caption caption = caption_of(theme, is_focus());
  const auto round = [](const gfx::Rect& rect, float radius) {
    return gfx::RRect{.rect = rect, .radii = gfx::Radii::uniform(radius)};
  };
  const gfx::Rect inside = frame.inset_by_copy(line_width, line_width);
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  canvas.fill_rrect(round(frame, frame_radius), {.color = line});
  if (has_area(inside)) {
    canvas.clip_rrect(round(inside, frame_radius - line_width));
    draw_sides(context, inside, caption);
    if (has_title_bar()) {
      draw_bar(context, {inside.x0, inside.y0, inside.x1, 0}, caption);
    }
    // light above and at the left, dark below and at the right
    gfx::Rect edge = inside;
    draw_lines(canvas, edge, caption.dark,
               BorderFlags(Border::right) | Border::bottom);
    draw_lines(canvas, edge, caption.light,
               BorderFlags(Border::left) | Border::top);
    if (has_title_bar()) {
      draw_buttons(context, caption);
    }
  }
  canvas.restore();
}

void IndustrialWindowDecorator::draw_sides(DrawContext& context,
                                           const gfx::Rect& area,
                                           const Caption& caption) const {
  // the border beside and below the content, and the line around that
  gfx::Canvas& canvas = context.canvas;
  fill(canvas, area, caption.side);
  if (has_title_bar()) {
    // the first row has the darkest color
    constexpr float half = line_width / 2;
    const gfx::Rect upper{area.x0, 0, area.x1, std::min(side_run + 1, area.y1)};
    fill(canvas, upper,
         gradient({area.x0, half, area.x1, side_run + half}, caption.side_top,
                  caption.side));
  }
  if (is_focus()) {
    const gfx::Size size = content_size();
    const float top = has_title_bar() ? 0 : -line_width;
    fill(canvas,
         gfx::Rect{-line_width, top, bar_right() + line_width,
                   size.h + line_width},
         hex(0x000000));
  }
}

float IndustrialWindowDecorator::bar_right() const {
  return has_title_bar() ? bar_width() : content_size().w;
}

void IndustrialWindowDecorator::draw_bar(DrawContext& context,
                                         const gfx::Rect& bar,
                                         const Caption& caption) const {
  gfx::Canvas& canvas = context.canvas;
  fill(canvas, bar,
       gradient(inset_sides(bar, line_width,
                            BorderFlags(Border::top) | Border::bottom),
                caption.top, caption.bottom));
  if (is_focus()) {
    fill(canvas, gfx::Rect{bar.x0, bar.y1 - line_width, bar.x1, bar.y1},
         hex(0x000000));
  }
  draw_title(context, {bar.x0, bar.y0, buttons_left(), bar.y1 - line_width});
}

void IndustrialWindowDecorator::draw_buttons(DrawContext& context,
                                             const Caption& caption) const {
  for (const Region button : buttons) {
    draw_button(context, button, caption);
  }
}

float IndustrialWindowDecorator::buttons_left() const {
  float left = frame_rect().x1 - line_width;
  for (const Region region : buttons) {
    if (const gfx::Rect button = button_rect(region); has_area(button)) {
      left = std::min(left, button.x0);
    }
  }
  return left;
}

void IndustrialWindowDecorator::draw_button(DrawContext& context, Region button,
                                            const Caption& caption) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Rect inside = area.inset_by_copy(line_width, line_width);
  // the bar shows through all of it
  gfx::Rect side = area.inset_by_copy(line_width, 0);
  draw_lines(canvas, side, caption.rim,
             BorderFlags(Border::top) | Border::bottom);
  side = area.inset_by_copy(0, line_width);
  draw_lines(canvas, side, caption.rim,
             BorderFlags(Border::left) | Border::right);
  constexpr float corner = 0.5F;
  for (const float x : {area.x0, area.x1 - line_width}) {
    for (const float y : {area.y0, area.y1 - line_width}) {
      fill(canvas, gfx::Rect{x, y, x + line_width, y + line_width},
           caption.rim.with_alpha(caption.rim.a * corner));
    }
  }
  const bool held = is_pressed(button);
  gfx::Color face = hover() == button ? caption.hover : caption.face;
  if (held) {
    face = caption.held;
  }
  fill(canvas, inside, face);
  draw_symbol(canvas, area, button, held ? caption.held_sign : caption.sign);
}

void IndustrialWindowDecorator::draw_title(DrawContext& context,
                                           const gfx::Rect& bar) const {
  constexpr float room = 6;
  const gfx::Rect area = bar.inset_by_copy(room, 0);
  if (!has_area(area) || title().empty()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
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
  const text::ShapedText written = system.shape(shown, role);
  const auto draw = [&](float by, const gfx::Color& color) {
    written.draw(canvas, {std::round(left) + by, std::round(baseline) + by},
                 {.color = color});
  };
  if (is_focus() && is_light(context.palette.get(ColorRole::window_text))) {
    // a shadow of two steps
    constexpr float far_shadow = 0.23F;
    constexpr float near_shadow = 0.5F;
    draw(2 * line_width, hex(0x000000, far_shadow));
    draw(line_width, hex(0x000000, near_shadow));
  }
  draw(0, context.palette.get(is_focus() ? ColorRole::window_text
                                         : ColorRole::window_inactive_text));
  canvas.restore();
}

}  // namespace industriallook::details
