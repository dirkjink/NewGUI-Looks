// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkeramiklook/private/keramik_window_decorator.hpp>

#include <libkeramiklook/private/keramik_colors.hpp>
#include <libkeramiklook/private/keramik_control_look.hpp>
#include <libkeramiklook/private/keramik_drawing.hpp>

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
#include <ranges>
#include <string>
#include <vector>

namespace keramiklook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/keramik-look.md, "Window frame".
// The frame: a light line, two pale ones and a darker one at the sides, a
// broader band below.
constexpr float frame_width = 4;
constexpr float frame_bottom = 8;
constexpr gfx::Color light_color = hex(0xFDFEFE);
constexpr Tone pale{.color = 0.46F, .white = 0.49F};
constexpr Tone side_line{.color = 0.77F, .white = 0};
constexpr Tone outer_line{.color = 0.6F, .white = 0};
// The title bar, and the bubble that rises above it in the active window
constexpr float caption_height = 27;
constexpr float bubble_rise = 3;
constexpr float bubble_left = 12;
constexpr float bubble_radius = 9;
constexpr float bubble_line = 2;
constexpr float caption_radius = 8;
constexpr gfx::Size button_size{16, 15};
constexpr float button_gap = 5;
constexpr float button_top = 5;
constexpr float button_right = 5;
// How much of the title bar's upper edge resizes
constexpr float resize_top = 5;
// The room beside the title
constexpr float title_room = 30;
// How far from the content outwards one can take hold of a window to resize it,
// and how far along the frame from a corner
constexpr float resize_width = 4;
constexpr float resize_corner = 16;

// from left to right
constexpr std::array buttons{Region::minimize_button, Region::zoom_button,
                             Region::close_button};

// The sign of a button in \a cell: a cross (close), a bar (minimize) or a
// triangle on a bar (maximize). It is 8 x 8 pixels.
void draw_sign(gfx::Canvas& canvas, const gfx::Rect& cell, Region button,
               const gfx::Color& color) {
  constexpr float inset = 4;
  const auto draw = [&](const gfx::Rect& part) {
    fill(canvas, part.offset_by_copy(cell.x0 + inset, cell.y0 + inset), color);
  };
  if (button == Region::minimize_button) {
    draw({0, 6, 8, 8});
    return;
  }
  if (button == Region::zoom_button) {
    for (const gfx::Rect& row : std::to_array<gfx::Rect>({{3, 0, 5, 1},
                                                          {2, 1, 6, 2},
                                                          {1, 2, 7, 3},
                                                          {0, 3, 8, 5},
                                                          {0, 6, 8, 8}})) {
      draw(row);
    }
    return;
  }
  // the upper half of the cross, which the lower one mirrors
  constexpr float size = 8;
  for (const gfx::Rect& row : std::to_array<gfx::Rect>({{0, 0, 2, 1},
                                                        {6, 0, 8, 1},
                                                        {0, 1, 3, 2},
                                                        {5, 1, 8, 2},
                                                        {1, 2, 7, 3},
                                                        {2, 3, 6, 4}})) {
    draw(row);
    draw({row.x0, size - row.y1, row.x1, size - row.y0});
  }
}

// The color of the title bar and the frame.
gfx::Color frame_color(const Palette& palette, bool focus) {
  return palette.get(focus ? ColorRole::window_tab
                           : ColorRole::window_inactive_tab);
}

// The surface of the title bar or its bubble in \a rect: light at first, then
// darker downwards.
gfx::Paint caption_paint(const gfx::Rect& rect, const gfx::Color& color,
                         const Tone& above, const Tone& below) {
  return {.gradient = gfx::LinearGradient{
              .p0 = {rect.x0, rect.y0},
              .p1 = {rect.x0, rect.y1},
              .stops = {{{.offset = 0, .color = toned(color, above)},
                         {.offset = 1, .color = toned(color, below)}}},
              .count = 2}};
}

}  // namespace

KeramikWindowDecorator::KeramikWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool KeramikWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool KeramikWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool KeramikWindowDecorator::is_shown(Region button) const {
  if (!has_title_bar()) {
    return false;
  }
  const bool small = window_look() == WindowLook::floating;
  switch (button) {
    case Region::close_button:
      return is_closable();
    case Region::minimize_button:
      return !small && is_minimizable();
    case Region::zoom_button:
      return !small && is_zoomable();
    default:
      return false;
  }
}

float KeramikWindowDecorator::bar_width() const {
  const auto shown = std::ranges::count_if(
      buttons, [this](Region button) { return is_shown(button); });
  return std::max(content_size().w,
                  (static_cast<float>(shown) * (button_size.w + button_gap)) +
                      button_right);
}

float KeramikWindowDecorator::edge() const {
  return window_look() == WindowLook::bordered ? line_width : frame_width;
}

gfx::Rect KeramikWindowDecorator::box_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float side = edge();
  const float top = has_title_bar() ? caption_height + bubble_rise : side;
  const float width = has_title_bar() ? bar_width() : size.w;
  const float bottom = side > line_width ? frame_bottom : side;
  return {-side, -top, width + side, size.h + bottom};
}

gfx::Rect KeramikWindowDecorator::bounds() const {
  gfx::Rect bounds = box_rect();
  if (!has_border()) {
    return bounds;
  }
  if (is_resizable()) {
    // where one takes hold of a thin line, there is room outside it
    const float outside = resize_width - edge();
    bounds = bounds.inset_by_copy(-outside, -outside);
  }
  return bounds;
}

std::vector<gfx::Rect> KeramikWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = box_rect();
  const float bottom = std::max(0.0F, content_size().h);
  std::vector<gfx::Rect> footprint{
      {frame.x0, frame.y0, frame.x1, 0},
      {frame.x0, 0, 0, bottom},
      {std::max(0.0F, content_size().w), 0, frame.x1, bottom},
      {frame.x0, bottom, frame.x1, frame.y1}};
  for (const ResizeArea& area : resize_areas()) {
    footprint.push_back(area.rect);
  }
  return footprint;
}

gfx::Rect KeramikWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // its upper rows and its ends resize the window like the frame
  return {0, resize_top - caption_height - bubble_rise, bar_width(), 0};
}

gfx::Rect KeramikWindowDecorator::bar_rect() const {
  const gfx::Rect frame = box_rect();
  return {frame.x0, frame.y0 + bubble_rise, frame.x1, 0};
}

gfx::Rect KeramikWindowDecorator::button_rect(Region button) const {
  if (!is_shown(button)) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect bar = bar_rect();
  float right = bar.x1 - edge() - button_right;
  // those further to the right come first
  for (const Region other : std::views::reverse(buttons)) {
    if (other == button) {
      break;
    }
    if (is_shown(other)) {
      right -= button_size.w + button_gap;
    }
  }
  const float top = bar.y0 + button_top;
  return {right - button_size.w, top, right, top + button_size.h};
}

gfx::Rect KeramikWindowDecorator::caption_rect() const {
  gfx::Rect area = bar_rect();
  for (const Region button : buttons) {
    if (is_shown(button)) {
      area.x1 = std::min(area.x1, button_rect(button).x0);
    }
  }
  return area;
}

gfx::Rect KeramikWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // the corner of the frame; resize_areas() has what is beside it
  const gfx::Rect outside = bounds();
  const gfx::Rect frame = box_rect();
  return {frame.x1 - edge(), content_size().h, outside.x1, outside.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
KeramikWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame, whose ends resize by the corner
  const gfx::Rect frame = box_rect();
  const gfx::Rect outside = bounds();
  const float corner = std::max(
      0.0F, std::min({resize_corner, frame.width() / 3, frame.height() / 3}));
  const float left = frame.x0 + edge();
  const float right = frame.x1 - edge();
  const float top = frame.y0 + (has_title_bar() ? resize_top : edge());
  const float bottom = content_size().h;
  const float from_x = frame.x0 + corner;
  const float to_x = frame.x1 - corner;
  const float from_y = frame.y0 + corner;
  const float to_y = frame.y1 - corner;
  return {
      {.rect = {outside.x0, from_y, left, to_y}, .region = Region::left_border},
      {.rect = {right, from_y, outside.x1, to_y},
       .region = Region::right_border},
      {.rect = {from_x, outside.y0, to_x, top}, .region = Region::top_border},
      {.rect = {from_x, bottom, to_x, outside.y1},
       .region = Region::bottom_border},
      {.rect = {outside.x0, outside.y0, from_x, top},
       .region = Region::left_top_corner},
      {.rect = {outside.x0, top, left, from_y},
       .region = Region::left_top_corner},
      {.rect = {to_x, outside.y0, outside.x1, top},
       .region = Region::right_top_corner},
      {.rect = {right, top, outside.x1, from_y},
       .region = Region::right_top_corner},
      {.rect = {outside.x0, bottom, from_x, outside.y1},
       .region = Region::left_bottom_corner},
      {.rect = {outside.x0, to_y, left, bottom},
       .region = Region::left_bottom_corner},
      {.rect = {to_x, bottom, outside.x1, outside.y1},
       .region = Region::right_bottom_corner},
      {.rect = {right, to_y, outside.x1, bottom},
       .region = Region::right_bottom_corner}};
}

Region KeramikWindowDecorator::region_at(gfx::Point where) const {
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

void KeramikWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void KeramikWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = box_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  draw_frame(context);
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }
  draw_bar(context);
  draw_caption(context);
  for (const Region button : buttons) {
    draw_button(context, button);
  }
}

gfx::Color KeramikWindowDecorator::bar_text(const Palette& palette) const {
  return palette.get(is_focus() ? ColorRole::window_text
                                : ColorRole::window_inactive_text);
}

void KeramikWindowDecorator::draw_frame(DrawContext& context) const {
  // the window's color where the content is narrower than the buttons, too
  gfx::Rect inside = box_rect();
  if (has_title_bar()) {
    inside.y0 = 0;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  fill(canvas, inside, theme_of(palette).panel);
  if (edge() != frame_width) {
    draw_lines(canvas, inside,
               palette.get(is_focus() ? ColorRole::window_border
                                      : ColorRole::window_inactive_border));
    return;
  }
  const gfx::Color color = frame_color(palette, is_focus());
  // from the outside to the inside
  const auto side = [&](Border at, const std::array<gfx::Color, 4>& lines) {
    float from = 0;
    for (const gfx::Color& line : lines) {
      fill(canvas, strip_of(inside, at, from, from + line_width), line);
      from += line_width;
    }
  };
  const gfx::Color band = toned(color, pale);
  const gfx::Color line = toned(color, side_line);
  if (!has_title_bar()) {
    side(Border::top, {light_color, band, band, line});
  }
  side(Border::left, {light_color, band, band, line});
  side(Border::right, {toned(color, outer_line), band, band, line});
  // the band below, from the content downwards
  constexpr std::array<Tone, 8> rows{{{.color = 0.72F, .white = 0.2F},
                                      {.color = 0.69F, .white = 0.24F},
                                      {.color = 0.68F, .white = 0.25F},
                                      {.color = 0.72F, .white = 0.2F},
                                      {.color = 0.77F, .white = 0.14F},
                                      {.color = 0.84F, .white = 0.07F},
                                      pale,
                                      outer_line}};
  gfx::Rect row{inside.x0 + line_width, inside.y1 - frame_bottom,
                inside.x1 - line_width, inside.y1 - frame_bottom + line_width};
  for (const Tone& tone : rows) {
    fill(canvas, row, toned(color, tone));
    row = row.offset_by_copy(0, line_width);
  }
}

void KeramikWindowDecorator::draw_bar(DrawContext& context) const {
  constexpr Tone above{.color = 0.56F, .white = 0.38F};
  constexpr Tone below{.color = 0.9F, .white = 0};
  const gfx::Color color = frame_color(context.palette, is_focus());
  gfx::Canvas& canvas = context.canvas;
  gfx::Rect bar = bar_rect();
  // the two upper corners are round
  const auto radii = [](float radius) {
    return gfx::Radii{.tl = radius, .tr = radius, .br = 0, .bl = 0};
  };
  fill_round(canvas, bar, radii(caption_radius), {.color = light_color});
  // the frame goes on at the sides
  fill(canvas, {bar.x1 - line_width, bar.y0 + caption_radius, bar.x1, bar.y1},
       toned(color, outer_line));
  bar = {bar.x0 + line_width, bar.y0 + bubble_line, bar.x1 - line_width,
         bar.y1};
  fill_round(canvas, bar, radii(caption_radius - bubble_line),
             {.color = toned(color, pale)});
  bar = {bar.x0 + bubble_line, bar.y0, bar.x1 - bubble_line, bar.y1};
  // two darker rows below the gradient
  const gfx::Rect surface = inset_sides(bar, 2 * line_width, Border::bottom);
  fill_round(canvas, surface, radii(caption_radius - bubble_line),
             caption_paint(surface, color, above, below));
  fill(canvas, strip_of(bar, Border::bottom, 1, 2), times(color, 0.87F));
  fill(canvas, strip_of(bar, Border::bottom, 0, 1), toned(color, side_line));
}

void KeramikWindowDecorator::draw_button(DrawContext& context,
                                         Region button) const {
  const gfx::Rect cell = button_rect(button);
  if (!has_area(cell)) {
    return;
  }
  // nearly white in every color, with a line that gets dark downwards
  constexpr float dark = 0.53F;
  constexpr float radius = 2;
  constexpr float darker = 0.12F;
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color color = frame_color(context.palette, is_focus());
  const auto shades = [](const gfx::Rect& rect, const gfx::Color& above,
                         const gfx::Color& below) {
    return gfx::Paint{.gradient = gfx::LinearGradient{
                          .p0 = {rect.x0, rect.y0},
                          .p1 = {rect.x0, rect.y1},
                          .stops = {{{.offset = 0, .color = above},
                                     {.offset = 1, .color = below}}},
                          .count = 2}};
  };
  fill_round(canvas, cell, gfx::Radii::uniform(radius),
             shades(cell, hex(0xF3F5F8), times(color, dark)));
  const gfx::Rect inside{cell.x0 + line_width, cell.y0, cell.x1 - line_width,
                         cell.y1 - line_width};
  fill_round(canvas, inside, gfx::Radii::uniform(line_width),
             is_pressed(button) ? shades(inside, hex(0xCAD5E1), hex(0xE2E8F0))
                                : shades(inside, hex(0xE7ECF2), hex(0xF1F4F8)));
  for (const Border side : {Border::left, Border::right}) {
    fill(canvas, strip_of(inside, side, line_width, 3 * line_width),
         hex(0x000000, darker));
  }
  draw_sign(canvas, cell, button, hex(0x000000));
}

void KeramikWindowDecorator::draw_caption(DrawContext& context) const {
  const gfx::Rect area = caption_rect();
  if (title().empty() || !has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::bold;
  const float room = area.width() - bubble_left - (2 * title_room);
  if (room < 2 * bubble_radius) {
    return;
  }
  const bool whole = system.string_width(title(), role) <= room;
  const std::string shown =
      whole ? title()
            : system.truncate(title(), room, text::TruncationMode::end, role);
  const float width = std::ceil(system.string_width(shown, role));
  // the bubble, which rises above the bar in the active window
  gfx::Rect bubble{area.x0 + bubble_left,
                   is_focus() ? area.y0 - bubble_rise : area.y0 + bubble_line,
                   area.x0 + bubble_left + width + (2 * title_room),
                   area.y1 - bubble_rise};
  constexpr float shadow = 0.25F;
  const gfx::Color color = frame_color(context.palette, is_focus());
  fill_round(canvas, bubble.offset_by_copy(line_width, line_width),
             gfx::Radii::uniform(bubble_radius),
             {.color = hex(0x000000, shadow)});
  fill_round(canvas, bubble, gfx::Radii::uniform(bubble_radius),
             {.color = light_color});
  bubble = bubble.inset_by_copy(line_width, line_width);
  bubble.y0 += line_width;
  constexpr Tone above{.color = 0.62F, .white = 0.38F};
  constexpr Tone below{.color = 0.99F, .white = 0};
  fill_round(canvas, bubble, gfx::Radii::uniform(bubble_radius - line_width),
             caption_paint(bubble, color, above, below));

  const text::FontHeight height = system.height(role);
  const float baseline = std::round(((bubble.y0 + bubble.y1) / 2) +
                                    ((height.ascent - height.descent) / 2));
  const gfx::Point where{area.x0 + bubble_left + title_room, baseline};
  const gfx::Color ink = bar_text(context.palette);
  // a shadow of the color that the title does not have
  constexpr float strength = 0.6F;
  const text::ShapedText line = system.shape(shown, role);
  canvas.save();
  canvas.clip_rect(bubble);
  line.draw(canvas, {where.x + line_width, where.y + line_width},
            {.color = text_on(ink).with_alpha(strength)});
  line.draw(canvas, where, {.color = ink});
  canvas.restore();
}

}  // namespace keramiklook::details
