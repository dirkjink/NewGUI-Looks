// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libriscoslook/private/risc_os_window_decorator.hpp>

#include <libriscoslook/private/risc_os_colors.hpp>
#include <libriscoslook/private/risc_os_control_look.hpp>
#include <libriscoslook/private/risc_os_drawing.hpp>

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
#include <cstdint>
#include <string>
#include <vector>

namespace riscoslook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::Border;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/looks/risc-os-look.md, "Window frame".
// The black line around the window and between the parts of its frame
constexpr float frame_line = line_width;
// The title bar and its buttons, with one of the lines
constexpr float caption_height = 20;
constexpr float cell_width = 20;
constexpr float title_margin = 4;
// The button at the corner of a document window, as wide as a scroll bar
constexpr float corner_size = 21;
// The signs on the buttons
constexpr std::int32_t sign_lines = 11;
constexpr auto sign_size = static_cast<float>(sign_lines);
constexpr float sign_strength = 0.73F;
// How far outside the frame, and how far along it from a corner, one can take
// hold of the window to resize it
constexpr float resize_outside = 4;
constexpr float resize_corner = 20;

// from the left end of the title bar on, the last two at its right end
constexpr std::array buttons{Region::close_button, Region::minimize_button,
                             Region::zoom_button};

// The color of the lines of a sign.
gfx::Color sign_color(const Slab& slab) {
  return over(text_on(slab.face).with_alpha(sign_strength), slab.face);
}

// The cross of the button that closes, in the square \a box.
void draw_cross(gfx::Canvas& canvas, const gfx::Rect& box, const Slab& slab) {
  const auto draw = [&](const gfx::Color& color, float shift) {
    for (std::int32_t line = 0; line < sign_lines; line++) {
      const auto i = static_cast<float>(line);
      const float y = box.y0 + i + shift;
      fill(canvas, {box.x0 + i, y, box.x0 + i + 2, y + 1}, color);
      fill(canvas, {box.x1 - i - 2, y, box.x1 - i, y + 1}, color);
    }
  };
  draw(slab.light, 1);
  draw(sign_color(slab), 0);
}

// The triangle in the corner of the button that maximizes.
void draw_corner_sign(gfx::Canvas& canvas, const gfx::Rect& box,
                      const Slab& slab) {
  for (std::int32_t line = 1; line < sign_lines; line++) {
    const auto i = static_cast<float>(line);
    const float y = box.y0 + i;
    fill(canvas, {box.x0 + i, y, box.x0 + i + 1, y + 1}, slab.light);
    fill(canvas, {box.x1 - 1, y, box.x1, y + 1}, slab.light);
  }
  fill(canvas, {box.x0, box.y0, box.x1, box.y0 + 1}, sign_color(slab));
}

// A window and the smaller one it could be, on the button that resizes.
void draw_size_sign(gfx::Canvas& canvas, const gfx::Rect& box,
                    const Slab& slab) {
  constexpr float small = 7;
  const gfx::Color dark = sign_color(slab);
  const Shades shades{.light = slab.light, .dark = dark};
  gfx::Rect outside = box;
  draw_edge(canvas, outside, shades, Edge::sunken, ngui::look::all_borders, 1);
  gfx::Rect inside{box.x0, box.y0, box.x0 + small, box.y0 + small};
  draw_lines(canvas, inside, dark, Border::right | Border::bottom);
  draw_lines(canvas, inside, slab.light, Border::right | Border::bottom);
}

}  // namespace

RiscOsWindowDecorator::RiscOsWindowDecorator(const text::TextSystem& text)
    : lookcommon::WindowFrame(text,
                              {.order = buttons, .small_only_closes = true}) {}

float RiscOsWindowDecorator::bar_width() const {
  const int shown = button_count();
  return std::max(content_size().w, static_cast<float>(shown) * cell_width);
}

gfx::Insets RiscOsWindowDecorator::edges() const {
  const float top = has_title_bar() ? frame_line + caption_height : frame_line;
  return {.left = frame_line,
          .top = top,
          .right = frame_line,
          .bottom = frame_line};
}

gfx::Rect RiscOsWindowDecorator::bounds() const {
  // with the strips around it that resize, in which nothing is drawn
  const gfx::Rect frame = frame_rect();
  return has_border() && is_resizable()
             ? frame.inset_by_copy(-resize_outside, -resize_outside)
             : frame;
}

std::vector<gfx::Rect> RiscOsWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  std::vector<gfx::Rect> footprint = sides(content_size().w);
  if (const gfx::Rect corner = resize_rect(); !corner.is_empty()) {
    footprint.push_back(corner);
  }
  for (const ResizeArea& area : resize_areas()) {
    footprint.push_back(area.rect);
  }
  return footprint;
}

gfx::Rect RiscOsWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // with the line below it
  return {0, -caption_height, bar_width(), 0};
}

gfx::Rect RiscOsWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect bar = title_bar_rect();
  if (button == Region::close_button) {
    return {bar.x0, bar.y0, bar.x0 + cell_width, bar.y1};
  }
  const float right =
      button == Region::minimize_button && is_enabled(Region::zoom_button)
          ? bar.x1 - cell_width
          : bar.x1;
  return {right - cell_width, bar.y0, right, bar.y1};
}

gfx::Rect RiscOsWindowDecorator::caption_rect() const {
  gfx::Rect area = title_bar_rect();
  for (const Region button : buttons) {
    if (!is_enabled(button)) {
      continue;
    }
    const gfx::Rect cell = button_rect(button);
    if (button == Region::close_button) {
      area.x0 = cell.x1;
    } else {
      area.x1 = std::min(area.x1, cell.x0);
    }
  }
  return area;
}

gfx::Rect RiscOsWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect frame = frame_rect();
  const gfx::Size size = content_size();
  // in a very small window it would cover what is in the middle
  constexpr float least = 2 * corner_size;
  if (window_look() == WindowLook::document && size.w > least &&
      size.h > least) {
    // the button where the scroll bars meet; it covers the content
    return {size.w - corner_size, size.h - corner_size, size.w, size.h};
  }
  return {frame.x1 - frame_line, frame.y1 - frame_line,
          frame.x1 + resize_outside, frame.y1 + resize_outside};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
RiscOsWindowDecorator::resize_areas() const {
  // strips along the line around the window and outside it, whose ends resize
  // by the corner
  return resize_strips({.left = frame_line,
                        .top = frame_line,
                        .right = frame_line,
                        .bottom = frame_line},
                       corner_within(resize_corner, 0, 3), resize_outside);
}

void RiscOsWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  const gfx::Color line =
      palette.get(is_focus() ? ColorRole::window_border
                             : ColorRole::window_inactive_border);
  const Slab slab = slab_of(palette.get(
      is_focus() ? ColorRole::window_tab : ColorRole::window_inactive_tab));
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  // the lines show between the parts
  fill(canvas, frame, line);
  if (size.w < frame.width() - (2 * frame_line)) {
    // the buttons of a very small window need more room than its content
    fill(canvas, {std::max(0.0F, size.w), 0, frame.x1 - frame_line, size.h},
         palette.get(ColorRole::panel_background));
  }
  canvas.restore();
  const gfx::Rect corner = resize_rect();
  if (has_area(corner) && corner.x1 <= size.w) {
    fill(canvas, corner, line);
    const gfx::Rect piece = corner.inset_by_copy(frame_line, frame_line);
    draw_slab(canvas, piece, slab, false);
    draw_size_sign(canvas, box_in(piece, {sign_size, sign_size}), slab);
  }
  if (!has_title_bar()) {
    return;
  }
  draw_caption(context, slab);
  for (const Region button : buttons) {
    draw_button(context, slab, button);
  }
}

void RiscOsWindowDecorator::draw_button(DrawContext& context, const Slab& slab,
                                        Region button) const {
  const gfx::Rect cell = button_rect(button);
  if (!has_area(cell)) {
    return;
  }
  // the line at the side of the title
  const bool first = button == Region::close_button;
  const gfx::Rect piece{first ? cell.x0 : cell.x0 + frame_line, cell.y0,
                        first ? cell.x1 - frame_line : cell.x1,
                        cell.y1 - frame_line};
  gfx::Canvas& canvas = context.canvas;
  draw_slab(canvas, piece, slab, is_pressed(button));
  const gfx::Rect sign = box_in(piece, {sign_size, sign_size});
  if (button == Region::close_button) {
    draw_cross(canvas, sign, slab);
  } else if (button == Region::minimize_button) {
    // a circle, carved
    draw_round(canvas, sign, {.light = slab.light, .dark = sign_color(slab)},
               Edge::sunken, is_pressed(button) ? slab.pressed : slab.face,
               line_width);
  } else {
    draw_corner_sign(canvas, sign, slab);
  }
}

void RiscOsWindowDecorator::draw_caption(DrawContext& context,
                                         const Slab& slab) const {
  gfx::Rect area = caption_rect();
  area.y1 -= frame_line;
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  draw_slab(canvas, area, slab, false);
  const float room = area.width() - (2 * title_margin);
  if (title().empty() || !(room > 0)) {
    return;
  }
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
  const std::string shown = fitted_title(system, role, room);
  const text::FontHeight height = system.height(role);
  const float width = system.string_width(shown, role);
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(
          canvas,
          {area.x0 +
               std::max(title_margin, std::floor((area.width() - width) / 2)),
           std::round(baseline)},
          {.color = palette.get(is_focus() ? ColorRole::window_text
                                           : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace riscoslook::details
