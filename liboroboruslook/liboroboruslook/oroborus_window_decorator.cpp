// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboroboruslook/private/oroborus_window_decorator.hpp>

#include <liboroboruslook/private/oroborus_colors.hpp>
#include <liboroboruslook/private/oroborus_control_look.hpp>
#include <liboroboruslook/private/oroborus_drawing.hpp>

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

namespace oroboruslook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/oroborus-look.md, "Window frame".
// The frame at the left, at the right and below: a dark line, three rows of
// silver and a line around the content. Above it is the title bar, with these
// two lines
constexpr float frame_width = 5;
constexpr float title_height = 19;

// The buttons at the left end, a disk in the middle of each
constexpr float button_width = 11;
constexpr float button_height = 15;
constexpr float button_gap = 3;

// The field behind the title: how far it is from the last button and from the
// right end of the content, and from the upper edge of the title bar
constexpr float field_left = 0.2F;
constexpr float field_right = 3.2F;
constexpr float field_top = 3;
constexpr float field_height = 13;
// the room for the title in it begins and ends here
constexpr float title_inset = 8;
constexpr float least_field = 26;

// The corner at the lower right, which resizes the window; it reaches this far
constexpr float corner_length = 11;

// The buttons from the left end of the title bar on
constexpr std::array buttons{Region::close_button, Region::minimize_button,
                             Region::zoom_button};

// The signs of the buttons, as measured; '+' is half as dark
constexpr auto close_rows = std::to_array<std::string_view>(
    {"++.++", ".#+#.", "..#..", ".#+#.", "++.++"});
constexpr auto minimize_rows = std::to_array<std::string_view>(
    {".###.", ".+#+.", "..#..", "..+..", "....."});
constexpr auto zoom_rows = std::to_array<std::string_view>(
    {"+###+", "#####", "#...#", "#...#", "+###+"});
constexpr float sign_size = 5;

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

gfx::Rect circle(float x, float y, float radius) {
  return {x - radius, y - radius, x + radius, y + radius};
}

// What lies around something set into the silver: a shadow above it and a
// light below, each strongest at its end.
gfx::Paint hollow(const gfx::Rect& rect, float shadow, float light) {
  constexpr float shadow_end = 0.45F;
  constexpr float light_start = 0.6F;
  return {.gradient = gfx::LinearGradient{
              .p0 = {rect.x0, rect.y0},
              .p1 = {rect.x0, rect.y1},
              .stops = {{{.offset = 0, .color = hex(0x000000, shadow)},
                         {.offset = shadow_end, .color = hex(0x000000, 0)},
                         {.offset = light_start, .color = hex(0xFFFFFF, 0)},
                         {.offset = 1, .color = hex(0xFFFFFF, light)}}},
              .count = 4}};
}

}  // namespace

OroborusWindowDecorator::OroborusWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool OroborusWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool OroborusWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool OroborusWindowDecorator::is_enabled(Region button) const {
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

int OroborusWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float OroborusWindowDecorator::bar_width() const {
  const auto count = static_cast<float>(button_count());
  return std::max(content_size().w, (count * (button_width + button_gap)) +
                                        field_left + least_field + field_right);
}

gfx::Rect OroborusWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_height : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect OroborusWindowDecorator::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> OroborusWindowDecorator::footprint() const {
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

gfx::Rect OroborusWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  return {0, line_width - title_height, bar_width(), -line_width};
}

gfx::Rect OroborusWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  float left = 0;
  for (const Region each : buttons) {
    if (each == button) {
      break;
    }
    left += is_enabled(each) ? button_width + button_gap : 0;
  }
  constexpr float top = line_width + 1 - title_height;
  return {left, top, left + button_width, top + button_height};
}

gfx::Rect OroborusWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // the right lower corner; the rest is in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
OroborusWindowDecorator::resize_areas() const {
  const gfx::Rect corner = resize_rect();
  if (!has_area(corner)) {
    return {};
  }
  // the four corners; that at the lower right is longer, as far as it is not
  // over the content
  const gfx::Rect frame = frame_rect();
  const float top = has_title_bar() ? title_height : frame_width;
  const float down = std::min(corner_length, frame.height() - top);
  const float along = std::min(corner_length, frame.width() - frame_width);
  return {{.rect = {corner.x0, frame.y1 - down, frame.x1, frame.y1},
           .region = Region::right_bottom_corner},
          {.rect = {frame.x1 - along, corner.y0, corner.x0, frame.y1},
           .region = Region::right_bottom_corner},
          {.rect = {frame.x0, corner.y0, frame.x0 + frame_width, frame.y1},
           .region = Region::left_bottom_corner},
          {.rect = {frame.x0, frame.y0, frame.x0 + frame_width, frame.y0 + top},
           .region = Region::left_top_corner},
          {.rect = {corner.x0, frame.y0, frame.x1, frame.y0 + top},
           .region = Region::right_top_corner}};
}

Region OroborusWindowDecorator::region_at(gfx::Point where) const {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !frame.contains(where)) {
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
  // the other edges move the window, but for what is in resize_areas()
  if (where.y < 0) {
    return has_title_bar() ? Region::title_bar : Region::top_border;
  }
  if (where.x < 0) {
    return Region::left_border;
  }
  if (where.x >= frame.x1 - frame_width) {
    return Region::right_border;
  }
  return where.y >= content_size().h ? Region::bottom_border : Region::none;
}

void OroborusWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void OroborusWindowDecorator::draw(DrawContext& context) {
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

void OroborusWindowDecorator::draw_edge(DrawContext& context) const {
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const Face edge = edge_face(theme);
  const gfx::Rect frame = frame_rect();
  fill(canvas, frame, theme.line);
  // three rows of silver, which get darker to the right and downwards
  const auto [x0, y0, x1, y1] = frame.inset_by_copy(line_width, line_width);
  if (has_title_bar()) {
    draw_face(canvas, {x0, y0, x1, -line_width}, silver_face(theme));
  }
  const float top = has_title_bar() ? -line_width : y0;
  fill(canvas, {x0, y1 - 3, x1, y1 - 2}, edge.from);
  fill(canvas, {x0, y1 - 2, x1, y1 - 1}, edge.high);
  fill(canvas, {x0 + 1, y1 - 1, x1, y1}, edge.to);
  // beside the dark part of the title bar those at the left are light already
  const float beside = has_title_bar() ? line_width - (title_height / 2) : y0;
  fill(canvas, {x0, beside, x0 + 1, y1 - 1}, edge.from);
  fill(canvas, {x0 + 1, has_title_bar() ? beside + 2 : y0, x0 + 2, y1 - 1},
       edge.high);
  fill(canvas, {x0, y1 - 1, x0 + 1, y1}, edge.high);
  fill(canvas, {x0 + 2, top, x0 + 3, y1 - 3}, edge.to);
  fill(canvas, {x1 - 3, top, x1 - 2, y1 - 2}, edge.from);
  fill(canvas, {x1 - 2, top, x1 - 1, y1 - 1}, edge.high);
  fill(canvas, {x1 - 1, top, x1, y1}, edge.to);
  if (has_title_bar()) {
    // the corner at the right gets darker, but for its lower end
    constexpr float light_rows = 2;
    constexpr float darkness = 0.17F;
    constexpr float from = 7 - title_height;
    fill(canvas, {x1 - 4, top - light_rows, x1 - 1, top}, edge.high);
    canvas.fill_rect(
        {x1 - 1, from, x1, top - light_rows},
        {.gradient = gfx::LinearGradient{
             .p0 = {x1, from},
             .p1 = {x1, top - light_rows},
             .stops = {{{.offset = 0, .color = hex(0x000000, 0)},
                        {.offset = 1, .color = hex(0x000000, darkness)}}},
             .count = 2}});
  } else {
    fill(canvas, {x0 + 1, y0, x1, y0 + 1}, edge.from);
    fill(canvas, {x0 + 2, y0 + 1, x1 - 1, y0 + 2}, edge.high);
    fill(canvas, {x0 + 2, y0 + 2, x1 - 2, y0 + 3}, edge.to);
  }
  // the line around the content
  fill(canvas, {x0 + 3, -line_width, x1 - 3, y1 - 3}, theme.line);
}

void OroborusWindowDecorator::draw_title_bar(DrawContext& context) const {
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const gfx::Rect bar = title_bar_rect();
  // the field behind the title, with round ends, set into the silver
  const float left =
      (static_cast<float>(button_count()) * (button_width + button_gap)) +
      field_left;
  const float top = field_top - title_height;
  const gfx::Rect field{left, top, bar.x1 - field_right, top + field_height};
  const float radius = field_height / 2;
  constexpr float shadow = 0.32F;
  constexpr float light = 0.4F;
  const gfx::Rect around = field.inset_by_copy(-line_width, -line_width);
  canvas.fill_rrect({.rect = around, .radii = gfx::Radii::uniform(radius + 1)},
                    hollow(around, theme.dark ? shadow : shadow / 1.6F,
                           theme.dark ? light / 4 : light));
  const Face face =
      is_focus() ? accent_face(context.palette.get(ColorRole::window_tab))
                 : gray_face(theme);
  draw_disk(canvas, field, face, theme.line);
  draw_ends(canvas, field.inset_by_copy(line_width, line_width));

  for (const Region button : buttons) {
    draw_button(context, button);
  }
  draw_title(context, {field.x0 + title_inset, field.y0, field.x1 - title_inset,
                       field.y1});
}

void OroborusWindowDecorator::draw_ends(gfx::Canvas& canvas,
                                        const gfx::Rect& field) {
  // the field gets darker toward its ends too
  constexpr float darkness = 0.5F;
  constexpr float length = 6;
  const float width = std::min(length, field.width() / 2);
  const auto end = [&](float from, float to) {
    const gfx::Rect part{std::min(from, to), field.y0, std::max(from, to),
                         field.y1};
    canvas.save();
    canvas.clip_rect(part);
    canvas.fill_rrect(
        {.rect = field, .radii = gfx::Radii::uniform(field.height() / 2)},
        {.gradient = gfx::LinearGradient{
             .p0 = {from, field.y0},
             .p1 = {to, field.y0},
             .stops = {{{.offset = 0, .color = hex(0x000000, darkness)},
                        {.offset = 1, .color = hex(0x000000, 0)}}},
             .count = 2}});
    canvas.restore();
  };
  end(field.x0, field.x0 + width);
  end(field.x1, field.x1 - width);
}

void OroborusWindowDecorator::draw_button(DrawContext& context,
                                          Region button) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const float x = (area.x0 + area.x1) / 2;
  const float y = (area.y0 + area.y1) / 2;
  constexpr float radius = 5.5F;
  constexpr float shadow = 0.2F;
  constexpr float light = 0.9F;
  // set into the silver like the field behind the title
  const gfx::Rect around = circle(x, y, radius + 1.4F);
  canvas.save();
  canvas.clip_rect(area);
  canvas.fill_ellipse(around,
                      hollow(around, shadow, theme.dark ? light / 4 : light));
  canvas.restore();
  const gfx::Rect disk = circle(x, y, radius);
  draw_disk(canvas, disk,
            is_pressed(button)
                ? pressed_face(context.palette.get(ColorRole::window_tab))
                : disk_face(theme),
            theme.line);
  constexpr float half = 0.6F;
  const gfx::Color ink = is_pressed(button) ? hex(0x000000) : theme.ink;
  const gfx::Rect place = circle(x, y, sign_size / 2);
  draw_pattern(canvas, place, sign_of(button), '#', ink);
  draw_pattern(canvas, place, sign_of(button), '+', ink.with_alpha(half));
}

void OroborusWindowDecorator::draw_title(DrawContext& context,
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
  // in the middle of the field
  const float left =
      area.x0 +
      std::max(0.0F, std::floor((most - system.string_width(shown, role)) / 2));
  const text::FontHeight height = system.height(role);
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(canvas, {left, std::round(baseline)},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace oroboruslook::details
