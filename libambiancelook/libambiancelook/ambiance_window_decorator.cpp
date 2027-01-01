// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libambiancelook/private/ambiance_window_decorator.hpp>

#include <libambiancelook/private/ambiance_colors.hpp>
#include <libambiancelook/private/ambiance_control_look.hpp>
#include <libambiancelook/private/ambiance_drawing.hpp>

#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/insets.hpp>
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

namespace ambiancelook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/looks/ambiance-look.md, "Window frame".
// Without the line around the window, which lies outside the frame's rectangle
constexpr float title_bar_height = 29;
constexpr float window_radius = 5;
// the title bar: its first row and the gradient below it, and the line around
// it, which is darker than the one beside the content
constexpr Face bar_face{
    .first = hex(0x69675F), .from = hex(0x4D4C47), .to = hex(0x3C3B37)};
constexpr Face bar_face_inactive{
    .first = hex(0x464541), .from = hex(0x41403D), .to = hex(0x3C3B37)};
constexpr gfx::Color bar_line = hex(0x3C3B37);
constexpr Shadow active_shadow{
    .drop = 0, .blur = 14, .spread = 6.5F, .opacity = 0.178F};
constexpr Shadow inactive_shadow{
    .drop = 0, .blur = 12, .spread = 5.5F, .opacity = 0.177F};

// The buttons: disks in a dark ring, close in the accent
constexpr float button_size = 15;
constexpr float button_center = 17.5F;
constexpr float button_middle = 14.5F;
constexpr float button_distance = 18;
constexpr gfx::Color button_ring = hex(0x3A3935);
constexpr gfx::Color button_edge = hex(0x4E4E4A);
constexpr Face button_rest = falling_face(hex(0x92918B), hex(0x5F5E59));
constexpr Face button_hover = falling_face(hex(0xCDCDCD), hex(0x9B9B9B));
constexpr Face button_pressed = plain_face(hex(0x75746D));
constexpr Face button_inactive = plain_face(hex(0x5C5B55));
constexpr Tint close_from{.own = hex(0xF78D6C),
                          .tone = {.lightness = 1.145F, .saturation = 1.055F}};
constexpr Tint close_to{.own = hex(0xE04E1B),
                        .tone = {.lightness = 0.81F, .saturation = 0.923F}};
constexpr Tint close_hover_from{
    .own = hex(0xFC9D82), .tone = {.lightness = 1.232F, .saturation = 1.121F}};
constexpr Tint close_hover_to{
    .own = hex(0xE65422), .tone = {.lightness = 0.852F, .saturation = 0.937F}};
constexpr Tint close_pressed{
    .own = hex(0xEE6D42), .tone = {.lightness = 0.981F, .saturation = 0.982F}};
constexpr Tint close_symbol{
    .own = hex(0x4C2518), .tone = {.lightness = 0.323F, .saturation = 0.612F}};
constexpr gfx::Color symbol_color = hex(0x3C3B37);
constexpr gfx::Color close_symbol_inactive = hex(0x2A2A27);
constexpr float cross_half = 2.5F;
constexpr float square_half = 3.5F;
constexpr float symbol_line = 1.4F;

// The title, at the left: from the window's edge, and from the buttons
constexpr float title_left = 20;
constexpr float title_margin = 6;
// its middle, a pixel above the buttons'
constexpr float title_middle = 14;

// Where one takes the window to resize it: outside its edges, at its corners
// along both of them
constexpr float resize_outside = 5;
constexpr float resize_corner = 10;

constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// The symbol of \a button in the middle of \a area.
void draw_symbol(gfx::Canvas& canvas, Region button, const gfx::Rect& area,
                 const gfx::Color& color) {
  const float x = (area.x0 + area.x1) / 2;
  const float y = (area.y0 + area.y1) / 2;
  if (button == Region::close_button) {
    const gfx::Paint paint{.color = color, .stroke_width = symbol_line};
    const auto stroke = [&](float slope) {
      const auto line = std::to_array<gfx::Point>(
          {{x - cross_half, y - (slope * cross_half)},
           {x + cross_half, y + (slope * cross_half)}});
      canvas.stroke_polyline(line, false, paint);
    };
    stroke(1);
    stroke(-1);
    return;
  }
  if (button == Region::minimize_button) {
    canvas.fill_rect({x - square_half, y - (line_width / 2), x + square_half,
                      y + (line_width / 2)},
                     {.color = color});
    return;
  }
  gfx::Rect square{x - square_half, y - square_half, x + square_half,
                   y + square_half};
  draw_lines(canvas, square, color, ngui::look::all_borders);
}

}  // namespace

AmbianceWindowDecorator::AmbianceWindowDecorator(const text::TextSystem& text)
    : lookcommon::ShadowFrame(
          text, {.order = buttons},
          {.corner = resize_corner, .outside = resize_outside}) {}

float AmbianceWindowDecorator::bar_width() const {
  const int count = button_count();
  const float needed =
      count == 0 ? 0
                 : (2 * button_center) +
                       (static_cast<float>(count - 1) * button_distance);
  return std::max(content_size().w, needed);
}

gfx::Insets AmbianceWindowDecorator::edges() const {
  const float top = has_title_bar() ? title_bar_height : 0;
  return {.left = 0, .top = top, .right = 0, .bottom = 0};
}

gfx::Rect AmbianceWindowDecorator::bounds() const {
  const gfx::Rect frame = frame_rect();
  if (!has_border()) {
    return frame;
  }
  // the same with and without the focus, whose shadow is the larger one
  const float reach = std::ceil(active_shadow.reach()) + line_width;
  return frame.inset_by_copy(-reach, -reach);
}

gfx::Rect AmbianceWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right, without gaps for the buttons the window does without
  const float x = bar_width() - button_center -
                  (static_cast<float>(place_of(button)) * button_distance);
  const float y = button_middle - title_bar_height;
  const float half = button_size / 2;
  return {x - half, y - half, x + half, y + half};
}

void AmbianceWindowDecorator::draw(DrawContext& context) {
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
  const float outer = radius > 0 ? radius + line_width : 0;
  const gfx::RRect border{
      .rect = frame.inset_by_copy(-line_width, -line_width),
      .radii = {.tl = outer, .tr = outer, .br = 0, .bl = 0}};
  draw_shadow(canvas, border, is_focus() ? active_shadow : inactive_shadow);
  canvas.restore();
  const gfx::RRect inside{.rect = frame, .radii = radii};
  canvas.fill_ring(
      border, inside,
      {.color = palette.get(is_focus() ? ColorRole::window_border
                                       : ColorRole::window_inactive_border)});
  if (!has_title_bar()) {
    return;
  }

  const gfx::Rect bar = title_bar_rect();
  // beside the title bar the line has its color
  canvas.save();
  canvas.clip_rect({border.rect.x0, border.rect.y0, border.rect.x1, bar.y1});
  canvas.fill_ring(border, inside, {.color = bar_line});
  canvas.restore();
  draw_face(canvas, {.rect = bar, .radii = radii},
            is_focus() ? bar_face : bar_face_inactive);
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

void AmbianceWindowDecorator::draw_button(DrawContext& context,
                                          Region button) const {
  const gfx::Rect area = button_rect(button);
  if (area.is_empty()) {
    return;
  }
  const gfx::Color accent = context.palette.get(ColorRole::status_bar);
  const bool close = button == Region::close_button;
  Face face = close ? falling_face(close_from.of(accent), close_to.of(accent))
                    : button_rest;
  gfx::Color symbol = close ? close_symbol.of(accent) : symbol_color;
  if (is_pressed(button)) {
    face = close ? plain_face(close_pressed.of(accent)) : button_pressed;
  } else if (hover() == button) {
    face = close ? falling_face(close_hover_from.of(accent),
                                close_hover_to.of(accent))
                 : button_hover;
  } else if (!is_focus()) {
    face = button_inactive;
    symbol = close ? close_symbol_inactive : symbol_color;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Rect ring = area.inset_by_copy(-line_width, -line_width);
  if (is_focus()) {
    // a light edge below the ring, which sinks it
    canvas.fill_ellipse(ring.offset_by_copy(0, line_width),
                        {.color = button_edge});
  }
  canvas.fill_ellipse(ring, {.color = button_ring});
  draw_face(canvas, capsule_of(area), face);
  draw_symbol(canvas, button, area, symbol);
}

void AmbianceWindowDecorator::draw_title(DrawContext& context) const {
  if (title().empty()) {
    return;
  }
  // at the left
  const float left = title_left;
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
  const std::string shown = fitted_title(system, role, right - left);
  const text::FontHeight height = system.height(role);
  const float baseline =
      title_middle - title_bar_height + ((height.ascent - height.descent) / 2);
  system.shape(shown, role)
      .draw(context.canvas, {left, baseline},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
}

}  // namespace ambiancelook::details
