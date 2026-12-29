// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libserenityoslook/private/serenityos_window_decorator.hpp>

#include <libserenityoslook/private/serenityos_colors.hpp>
#include <libserenityoslook/private/serenityos_control_look.hpp>
#include <libserenityoslook/private/serenityos_drawing.hpp>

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
#include <cstdint>
#include <string>
#include <vector>

namespace serenityoslook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ArrowDirection;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/serenityos-look.md, "Window frame".
// The frame around the window, whose edge is two lines
constexpr float frame_width = 4;
// The title bar, that of a floating window, and the line below it
constexpr float caption_height = 19;
constexpr float small_caption_height = 15;
constexpr float caption_gap = 1;
// The buttons, which touch each other, and how far they lie from the title
// bar's edges
constexpr gfx::Size button_size{15, 15};
constexpr float button_inset = 2;
constexpr float sign_depth = 3;
constexpr float title_margin = 3;
// The shadow of the title, as part of the title bar's color
constexpr float shadow_tone = 0.6F;
// The stripes beside the title: every other row, so far from the title bar's
// edges, the title and the buttons
constexpr float stripe_period = 2;
constexpr float stripe_gap = 4;
constexpr float stripe_inset = 2;

constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// Whether a window of this look has a small title bar.
bool is_small(WindowLook look) { return look == WindowLook::floating; }

float caption_height_of(WindowLook look) {
  return is_small(look) ? small_caption_height : caption_height;
}

// A cross of 8 x 8 with strokes of 2, in the middle of \a area.
void draw_cross(gfx::Canvas& canvas, const gfx::Rect& area,
                const gfx::Color& color) {
  constexpr float size = 8;
  constexpr std::int32_t rows = 4;
  const gfx::Rect box = box_in(area, {size, size});
  for (std::int32_t row = 0; row < rows; row++) {
    // both strokes, from the outside in; the lower half is the same mirrored
    const auto from_edge = static_cast<float>(row);
    const float x0 = box.x0 + std::max(0.0F, from_edge - 1);
    const float x1 = std::min(box.x0 + from_edge + 2, box.x0 + (size / 2));
    const float width = x1 - x0;
    const float right = box.x1 - (x1 - box.x0);
    for (const float y :
         {box.y0 + from_edge, box.y1 - from_edge - line_width}) {
      fill(canvas, {x0, y, x1, y + line_width}, color);
      fill(canvas, {right, y, right + width, y + line_width}, color);
    }
  }
}

// The sign of \a button in the middle of \a area.
void draw_sign(gfx::Canvas& canvas, const gfx::Rect& area, Region button,
               const gfx::Color& color) {
  if (button == Region::close_button) {
    draw_cross(canvas, area, color);
    return;
  }
  draw_arrow(
      canvas, area,
      button == Region::zoom_button ? ArrowDirection::up : ArrowDirection::down,
      color, sign_depth, ArrowTip::pair);
}

}  // namespace

SerenityOsWindowDecorator::SerenityOsWindowDecorator(
    const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool SerenityOsWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool SerenityOsWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool SerenityOsWindowDecorator::is_enabled(Region button) const {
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

float SerenityOsWindowDecorator::bar_width() const {
  // room for all buttons and their distance from the edges
  const auto shown = static_cast<float>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
  return std::max(content_size().w,
                  (shown * button_size.w) + (2 * button_inset));
}

gfx::Rect SerenityOsWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  constexpr float border = frame_width;
  const float top =
      has_title_bar() ? border + caption_height_of(window_look()) + caption_gap
                      : border;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-border, -top, width + border, size.h + border};
}

gfx::Rect SerenityOsWindowDecorator::bounds() const {
  // with the room for the shadow, also in dark colors, which have none: the
  // window asks before it is drawn
  const gfx::Rect frame = frame_rect();
  return has_border() ? frame.inset_by_copy(-shadow_reach, -shadow_reach)
                      : frame;
}

std::vector<gfx::Rect> SerenityOsWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = frame_rect();
  const float bottom = std::max(0.0F, content_size().h);
  return {{frame.x0, frame.y0, frame.x1, 0},
          {frame.x0, 0, 0, bottom},
          {std::max(0.0F, content_size().w), 0, frame.x1, bottom},
          {frame.x0, bottom, frame.x1, frame.y1}};
}

gfx::Rect SerenityOsWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // the frame above it resizes the window
  return {0, -caption_height_of(window_look()) - caption_gap, bar_width(),
          -caption_gap};
}

gfx::Rect SerenityOsWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right; a button that is missing leaves no gap
  const gfx::Rect bar = title_bar_rect();
  float x = bar.x1 - button_inset;
  for (const Region other : buttons) {
    x -= is_enabled(other) ? button_size.w : 0;
    if (other == button) {
      break;
    }
  }
  const float y = bar.y0 + std::floor((bar.height() - button_size.h) / 2);
  return {x, y, x + button_size.w, y + button_size.h};
}

gfx::Rect SerenityOsWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
SerenityOsWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame itself: strips along the edges, and corners of two arms each,
  // which reach as far as the title bar is high
  constexpr float corner_length = frame_width + caption_height + caption_gap;
  const gfx::Rect frame = frame_rect();
  const float corner = std::max(
      frame_width,
      std::min({corner_length, frame.width() / 2, frame.height() / 2}));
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

Region SerenityOsWindowDecorator::region_at(gfx::Point where) const {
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

void SerenityOsWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void SerenityOsWindowDecorator::draw(DrawContext& context) {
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
  if (!context.palette.is_dark()) {
    draw_shadow(canvas, frame);
  }
  const Shades shades = button_shades(context.palette);
  gfx::Rect edge = frame;
  draw_surface(canvas, edge, shades, Edge::window, shades.surface);
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }
  draw_caption(context);
  for (const Region button : buttons) {
    draw_button(context, button);
  }
}

void SerenityOsWindowDecorator::draw_button(DrawContext& context,
                                            Region button) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  const Shades shades = button_shades(context.palette);
  const bool pressed = is_pressed(button);
  gfx::Rect inside = area;
  draw_surface(context.canvas, inside, shades,
               pressed ? Edge::pressed : Edge::button,
               pressed || hover() == button ? shades.hover : shades.surface);
  // the sign follows a press
  const float shift = pressed ? line_width : 0;
  const gfx::Rect sign{area.x0 + shift, area.y0 + shift, area.x1 + shift,
                       area.y1 + shift};
  draw_sign(context.canvas, sign, button,
            context.palette.get(ColorRole::control_text));
}

void SerenityOsWindowDecorator::draw_caption(DrawContext& context) const {
  const gfx::Rect bar = title_bar_rect();
  if (!has_area(bar)) {
    return;
  }
  const Palette& palette = context.palette;
  const gfx::Color first = palette.get(
      is_focus() ? ColorRole::window_tab : ColorRole::window_inactive_tab);
  context.canvas.fill_rect(
      bar, {.gradient = gfx::LinearGradient{
                .p0 = {bar.x0, bar.y0},
                .p1 = {bar.x1, bar.y0},
                .stops = {{{.offset = 0, .color = first},
                           {.offset = 1, .color = caption_end(first)}}},
                .count = 2}});
  // up to the buttons
  gfx::Rect room = bar;
  room.x0 += title_margin;
  room.x1 -= stripe_inset;
  for (const Region button : buttons) {
    if (is_enabled(button)) {
      room.x1 = std::min(room.x1, button_rect(button).x0 - stripe_inset);
    }
  }
  const gfx::Color black = hex(0x000000);
  const float end = draw_title(
      context, room, palette.is_dark() ? black : toned(first, shadow_tone));
  // a floating window has no stripes
  if (window_look() == WindowLook::floating) {
    return;
  }
  constexpr std::int32_t stripes = 8;
  for (std::int32_t i = 0; i < stripes; i++) {
    const float y =
        bar.y0 + stripe_inset + (static_cast<float>(i) * stripe_period);
    fill(context.canvas, {end + stripe_gap, y, room.x1, y + line_width},
         palette.is_dark() ? black : first);
  }
}

float SerenityOsWindowDecorator::draw_title(DrawContext& context,
                                            const gfx::Rect& room,
                                            const gfx::Color& shadow) const {
  if (title().empty() || !has_area(room)) {
    return room.x0;
  }
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::bold;
  const std::string shown =
      system.string_width(title(), role) <= room.width()
          ? title()
          : system.truncate(title(), room.width(), text::TruncationMode::end,
                            role);
  const text::FontHeight height = system.height(role);
  const float baseline = std::round(((room.y0 + room.y1) / 2) +
                                    ((height.ascent - height.descent) / 2));
  const text::ShapedText line = system.shape(shown, role);
  context.canvas.save();
  context.canvas.clip_rect(room);
  line.draw(context.canvas, {room.x0 + line_width, baseline + line_width},
            {.color = shadow});
  line.draw(context.canvas, {room.x0, baseline},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  context.canvas.restore();
  return room.x0 + std::ceil(line.advance);
}

}  // namespace serenityoslook::details
