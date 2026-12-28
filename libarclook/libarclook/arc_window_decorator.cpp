// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libarclook/private/arc_window_decorator.hpp>

#include <libarclook/private/arc_colors.hpp>
#include <libarclook/private/arc_control_look.hpp>
#include <libarclook/private/arc_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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
#include <string>
#include <vector>

namespace arclook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/arc-look.md, "Window frame".
// Without the line around the window, which lies outside the frame's rectangle
constexpr float title_bar_height = 28;
constexpr float window_radius = 3;
// the title bar's first row, also without the focus; the rest has the color
// window_tab
constexpr Shade bar_first{.light = hex(0xEFF0F2), .dark = hex(0x363B48)};
// only the dark variant has a line around the window
constexpr Shade window_line{.light = hex(0x000000, 0), .dark = hex(0x21242B)};
constexpr Shadow window_shadow{
    .drop = 0, .blur = 14, .spread = 6, .opacity = 0.169F};
constexpr Shadow inactive_shadow{
    .drop = 0, .blur = 13, .spread = 4, .opacity = 0.187F};

// The buttons: signs 6 wide, on a disk under the mouse and to close
constexpr float button_size = 22;
constexpr float button_center = 17;
constexpr float button_middle = 14;
constexpr float button_distance = 30;
constexpr float disk_size = 14;
constexpr Shade sign_rest{.light = hex(0x90949E), .dark = hex(0x90939B)};
constexpr Shade sign_hover{.light = hex(0x7A7F8B), .dark = hex(0xC4C7CC)};
constexpr Shade sign_inactive{.light = hex(0xB6B8C0), .dark = hex(0x666A74)};
constexpr Shade disk_hover{.light = hex(0xFDFDFD), .dark = hex(0x454C5C)};
constexpr Shade disk_line{.light = hex(0xD3D5DC), .dark = hex(0x272B34)};
constexpr Shade close_rest{.light = hex(0xF46067), .dark = hex(0xCC575D)};
constexpr Shade close_hover{.light = hex(0xF68086), .dark = hex(0xD7787D)};
constexpr Shade close_pressed{.light = hex(0xF13039), .dark = hex(0xBE3841)};
constexpr Shade close_sign{.light = hex(0xF8F8F9), .dark = hex(0x2F343F)};
constexpr float sign_half = 3;
constexpr float sign_line = 2;
constexpr float cross_half = 2.4F;
constexpr float cross_line = 1.8F;
// where the cut between the two triangles of maximize ends on their sides
constexpr float triangle_cut = 1.15F;

constexpr float title_margin = 6;

// Where one takes the window to resize it: outside its edges, at its corners
// along both of them
constexpr float resize_outside = 5;
constexpr float resize_corner = 10;

constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// The sign of \a button in the middle of \a area.
void draw_button_sign(gfx::Canvas& canvas, Region button, const gfx::Rect& area,
                      const gfx::Color& color) {
  const float x = (area.x0 + area.x1) / 2;
  const float y = (area.y0 + area.y1) / 2;
  const gfx::Paint paint{.color = color};
  if (button == Region::minimize_button) {
    canvas.fill_rect({x - sign_half, y - (sign_line / 2), x + sign_half,
                      y + (sign_line / 2)},
                     paint);
    return;
  }
  // both others are the same upside down
  for (const float turn : {1.0F, -1.0F}) {
    if (button == Region::close_button) {
      const auto line = std::to_array<gfx::Point>(
          {{x - cross_half, y - (turn * cross_half)},
           {x + cross_half, y + (turn * cross_half)}});
      canvas.stroke_polyline(line, false,
                             {.color = color, .stroke_width = cross_line});
    } else {
      const auto triangle = std::to_array<gfx::Point>(
          {{x - (turn * triangle_cut), y - (turn * sign_half)},
           {x + (turn * sign_half), y - (turn * sign_half)},
           {x + (turn * sign_half), y + (turn * triangle_cut)}});
      canvas.fill_convex_polygon(triangle, paint);
    }
  }
}

}  // namespace

ArcWindowDecorator::ArcWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool ArcWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool ArcWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool ArcWindowDecorator::is_enabled(Region button) const {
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

int ArcWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float ArcWindowDecorator::bar_width() const {
  const int count = button_count();
  const float needed =
      count == 0 ? 0
                 : (2 * button_center) +
                       (static_cast<float>(count - 1) * button_distance);
  return std::max(content_size().w, needed);
}

gfx::Rect ArcWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : 0;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {0, -top, width, size.h};
}

gfx::Rect ArcWindowDecorator::bounds() const {
  const gfx::Rect frame = frame_rect();
  if (!has_border()) {
    return frame;
  }
  const float reach = std::ceil(window_shadow.reach()) + line_width;
  return frame.inset_by_copy(-reach, -reach);
}

std::vector<gfx::Rect> ArcWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  std::vector<gfx::Rect> footprint;
  if (const gfx::Rect bar = title_bar_rect(); !bar.is_empty()) {
    footprint.push_back(bar);
  }
  if (const gfx::Rect corner = resize_rect(); !corner.is_empty()) {
    footprint.push_back(corner);
  }
  for (const ResizeArea& area : resize_areas()) {
    footprint.push_back(area.rect);
  }
  return footprint;
}

gfx::Rect ArcWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect frame = frame_rect();
  return {frame.x0, frame.y0, frame.x1, 0};
}

gfx::Rect ArcWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right, without gaps for the buttons the window does without
  float x = bar_width() - button_center;
  for (const Region other : buttons) {
    if (other == button) {
      break;
    }
    if (is_enabled(other)) {
      x -= button_distance;
    }
  }
  const float y = button_middle - title_bar_height;
  const float half = button_size / 2;
  return {x - half, y - half, x + half, y + half};
}

gfx::Rect ArcWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  const gfx::Size size = content_size();
  const gfx::Rect frame = frame_rect();
  // at most a third of a small content, which keeps its middle
  return {size.w - std::max(0.0F, std::min(resize_corner, size.w / 3)),
          size.h - std::max(0.0F, std::min(resize_corner, size.h / 3)),
          frame.x1 + resize_outside, frame.y1 + resize_outside};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
ArcWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // strips along the edges, out in the shadow, squares at the corners; the
  // right bottom corner is resize_rect()
  const gfx::Rect frame = frame_rect();
  const float width = std::max(0.0F, frame.width());
  const float height = std::max(0.0F, frame.height());
  const float corner = std::min({resize_corner, width / 3, height / 3});
  const float out = resize_outside;
  return {
      {.rect = {frame.x0 - out, frame.y0 + corner, frame.x0, frame.y1 - corner},
       .region = Region::left_border},
      {.rect = {frame.x1, frame.y0 + corner, frame.x1 + out, frame.y1 - corner},
       .region = Region::right_border},
      {.rect = {frame.x0 + corner, frame.y0 - out, frame.x1 - corner, frame.y0},
       .region = Region::top_border},
      {.rect = {frame.x0 + corner, frame.y1, frame.x1 - corner, frame.y1 + out},
       .region = Region::bottom_border},
      {.rect = {frame.x0 - out, frame.y0 - out, frame.x0 + corner, frame.y0},
       .region = Region::left_top_corner},
      {.rect = {frame.x1 - corner, frame.y0 - out, frame.x1 + out, frame.y0},
       .region = Region::right_top_corner},
      {.rect = {frame.x0 - out, frame.y1 - corner, frame.x0, frame.y1 + out},
       .region = Region::left_bottom_corner}};
}

Region ArcWindowDecorator::region_at(gfx::Point where) const {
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
  if (title_bar_rect().contains(where)) {
    return Region::title_bar;
  }
  if (!frame_rect().contains(where)) {
    return Region::none;
  }
  // the window's edges are in resize_areas(), outside it
  return Region::none;
}

void ArcWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void ArcWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !frame.is_finite() || frame.is_empty()) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  // the window's shape: round above, square below
  const float radius = has_title_bar() ? window_radius : 0;
  const gfx::Radii radii{.tl = radius, .tr = radius, .br = 0, .bl = 0};

  // the shadow of the window, not under its content
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  const gfx::Color line = window_line.for_palette(palette);
  const bool lined = line.a > 0;
  const float outer = radius > 0 ? radius + line_width : 0;
  const gfx::RRect outline{
      .rect = frame.inset_by_copy(-line_width, -line_width),
      .radii = {.tl = outer, .tr = outer, .br = 0, .bl = 0}};
  const gfx::RRect window{.rect = frame, .radii = radii};
  draw_shadow(canvas, lined ? outline : window,
              is_focus() ? window_shadow : inactive_shadow);
  canvas.restore();
  if (lined) {
    canvas.fill_ring(outline, window, {.color = line});
  }
  if (!has_title_bar()) {
    return;
  }

  const gfx::Rect bar = title_bar_rect();
  const gfx::RRect shape{.rect = bar, .radii = radii};
  canvas.fill_rrect(
      shape,
      {.color = palette.get(is_focus() ? ColorRole::window_tab
                                       : ColorRole::window_inactive_tab)});
  canvas.save();
  canvas.clip_rect({bar.x0, bar.y0, bar.x1, bar.y0 + line_width});
  canvas.fill_rrect(shape, {.color = bar_first.for_palette(palette)});
  canvas.restore();
  // a title bar wider than its content: the window goes on below it
  if (bar.x1 > size.w && size.h > 0) {
    canvas.fill_rect({std::max(0.0F, size.w), 0, bar.x1, size.h},
                     {.color = palette.get(ColorRole::panel_background)});
  }
  for (const Region button : buttons) {
    draw_button(context, button);
  }
  draw_title(context);
}

void ArcWindowDecorator::draw_button(DrawContext& context,
                                     Region button) const {
  const gfx::Rect area = button_rect(button);
  if (area.is_empty()) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const bool pressed = is_pressed(button);
  const bool hovered = hover() == button;
  const gfx::RRect disk = capsule_of(square_in(area, disk_size));
  if (button == Region::close_button) {
    Shade shade = is_focus() ? close_rest : sign_inactive;
    if (pressed) {
      shade = close_pressed;
    } else if (hovered) {
      shade = close_hover;
    }
    canvas.fill_rrect(disk, {.color = shade.for_palette(palette)});
    draw_button_sign(canvas, button, area, close_sign.for_palette(palette));
    return;
  }
  gfx::Color sign =
      (is_focus() ? sign_rest : sign_inactive).for_palette(palette);
  if (pressed) {
    const gfx::Color accent = accent_of(palette);
    canvas.fill_rrect(disk, {.color = accent});
    sign = text_on(accent);
  } else if (hovered) {
    draw_box(canvas, disk, disk_hover.for_palette(palette),
             disk_line.for_palette(palette));
    sign = sign_hover.for_palette(palette);
  }
  draw_button_sign(canvas, button, area, sign);
}

void ArcWindowDecorator::draw_title(DrawContext& context) const {
  if (title().empty()) {
    return;
  }
  // in the middle of the window, but clear of the buttons
  const float left = title_margin;
  const int count = button_count();
  const float used =
      count == 0 ? 0
                 : button_center + (button_size / 2) +
                       (static_cast<float>(count - 1) * button_distance);
  const float right = bar_width() - used - title_margin;
  if (!(right > left)) {
    return;
  }
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::bold;
  const std::string shown =
      system.string_width(title(), role) <= right - left
          ? title()
          : system.truncate(title(), right - left, text::TruncationMode::end,
                            role);
  const float width = system.string_width(shown, role);
  const float centered = (bar_width() - width) / 2;
  const float x = std::max(left, std::min(centered, right - width));
  const text::FontHeight height = system.height(role);
  const float baseline =
      button_middle - title_bar_height + ((height.ascent - height.descent) / 2);
  system.shape(shown, role)
      .draw(context.canvas, {x, baseline},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
}

}  // namespace arclook::details
