// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowsclassiclook/private/windows_classic_window_decorator.hpp>

#include <libwindowsclassiclook/private/windows_classic_colors.hpp>
#include <libwindowsclassiclook/private/windows_classic_control_look.hpp>
#include <libwindowsclassiclook/private/windows_classic_drawing.hpp>

#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/insets.hpp>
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
#include <string>
#include <vector>

namespace windowsclassiclook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/looks/windows-classic-look.md, "Window frame".
// The frame around the window, whose edge is two lines, and the same around a
// window that cannot be resized
constexpr float frame_width = 4;
constexpr float fixed_frame_width = 3;
// The title bar, that of a floating window, and the line below it
constexpr float caption_height = 18;
constexpr float small_caption_height = 15;
constexpr float caption_gap = 1;
// The buttons, how far they lie from the title bar's edges, and the gap before
// the one that closes
constexpr gfx::Size button_size{16, 14};
constexpr gfx::Size small_button_size{11, 11};
constexpr float button_inset = 2;
constexpr float title_margin = 2;

constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// Whether a window of this look has a small title bar.
bool is_small(WindowLook look) { return look == WindowLook::floating; }

float caption_height_of(WindowLook look) {
  return is_small(look) ? small_caption_height : caption_height;
}

// The sign of \a button, whose upper left corner is \a origin.
void draw_sign(gfx::Canvas& canvas, gfx::Point origin, Region button,
               bool small, const gfx::Color& color) {
  const auto bar = [&](float x, float y, float width, float height) {
    fill(canvas,
         {origin.x + x, origin.y + y, origin.x + x + width,
          origin.y + y + height},
         color);
  };
  const auto cross = [&](float x, float y, float side, float thick) {
    const float left = origin.x + x;
    const float top = origin.y + y;
    const auto down =
        std::to_array<gfx::Point>({{left, top}, {left + side, top + side}});
    const auto up =
        std::to_array<gfx::Point>({{left, top + side}, {left + side, top}});
    canvas.stroke_polyline(down, false,
                           {.color = color, .stroke_width = thick});
    canvas.stroke_polyline(up, false, {.color = color, .stroke_width = thick});
  };
  switch (button) {
    case Region::minimize_button:
      bar(3, 10, 6, 2);
      break;
    case Region::zoom_button:
      // a window, with a thicker line for its title bar
      bar(3, 3, 9, 2);
      bar(3, 11, 9, 1);
      bar(3, 5, 1, 6);
      bar(11, 5, 1, 6);
      break;
    default:
      small ? cross(2.5F, 2.5F, 5, 1.5F) : cross(4.5F, 3.5F, 7, 2);
      break;
  }
}

}  // namespace

WindowsClassicWindowDecorator::WindowsClassicWindowDecorator(
    const text::TextSystem& text)
    : lookcommon::WindowFrame(text, {.order = buttons}) {}

bool WindowsClassicWindowDecorator::is_enabled(Region button) const {
  if (!is_shown(button)) {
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

bool WindowsClassicWindowDecorator::is_shown(Region button) const {
  if (!has_title_bar()) {
    return false;
  }
  // the one that closes always, the other two together when one of them works
  return button == Region::close_button ||
         (!is_small(window_look()) && (is_minimizable() || is_zoomable()));
}

float WindowsClassicWindowDecorator::border_width() const {
  return is_resizable() ? frame_width : fixed_frame_width;
}

float WindowsClassicWindowDecorator::bar_width() const {
  // all buttons, their distance from the edges and the gap between them
  const float buttons_width = is_shown(Region::zoom_button)
                                  ? (3 * button_size.w) + (3 * button_inset)
                                  : button_size.w + (2 * button_inset);
  return std::max(content_size().w, buttons_width);
}

gfx::Insets WindowsClassicWindowDecorator::edges() const {
  const float border = border_width();
  const float top =
      has_title_bar() ? border + caption_height_of(window_look()) + caption_gap
                      : border;
  return {.left = border, .top = top, .right = border, .bottom = border};
}

std::vector<gfx::Rect> WindowsClassicWindowDecorator::footprint() const {
  return sides(content_size().w);
}

gfx::Rect WindowsClassicWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // the frame above it resizes the window
  return {0, -caption_height_of(window_look()) - caption_gap, bar_width(),
          -caption_gap};
}

gfx::Rect WindowsClassicWindowDecorator::button_area(Region button) const {
  if (!is_shown(button)) {
    return {0, 0, 0, 0};
  }
  const gfx::Size size =
      is_small(window_look()) ? small_button_size : button_size;
  const gfx::Rect bar = title_bar_rect();
  float x = bar.x1 - button_inset - size.w;
  if (button != Region::close_button) {
    x -= button_inset + size.w;
  }
  if (button == Region::minimize_button) {
    x -= size.w;
  }
  const float y = bar.y0 + button_inset;
  return {x, y, x + size.w, y + size.h};
}

gfx::Rect WindowsClassicWindowDecorator::button_rect(Region button) const {
  return is_enabled(button) ? button_area(button) : gfx::Rect{0, 0, 0, 0};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
WindowsClassicWindowDecorator::resize_areas() const {
  // the frame itself: strips along the edges, and corners of two arms each
  // the corners reach as far as the title bar is high
  constexpr float corner_length = frame_width + caption_height + caption_gap;
  gfx::Insets grip = edges();
  grip.top = frame_width;
  return resize_strips(grip, corner_within(corner_length, frame_width));
}

void WindowsClassicWindowDecorator::draw(DrawContext& context) {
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
  const Shades shades = panel_shades(context.palette);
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

void WindowsClassicWindowDecorator::draw_button(DrawContext& context,
                                                Region button) const {
  const gfx::Rect area = button_area(button);
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  const Shades shades = panel_shades(palette);
  gfx::Rect inside = area;
  draw_surface(canvas, inside, shades,
               is_pressed(button) ? Edge::field : Edge::window, shades.surface);
  const bool small = is_small(window_look());
  if (is_enabled(button)) {
    draw_sign(canvas, area.left_top(), button, small,
              palette.get(ColorRole::control_text));
    return;
  }
  draw_sign(canvas, {area.x0 + line_width, area.y0 + line_width}, button, small,
            shades.emboss);
  draw_sign(canvas, area.left_top(), button, small, shades.disabled);
}

void WindowsClassicWindowDecorator::draw_caption(DrawContext& context) const {
  const gfx::Rect bar = title_bar_rect();
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  const gfx::Color first = palette.get(
      is_focus() ? ColorRole::window_tab : ColorRole::window_inactive_tab);
  const gfx::Color last = caption_end(first);
  // from one color to the other up to the buttons, which stand on the latter
  gfx::Rect area = bar;
  for (const Region button : buttons) {
    if (is_shown(button)) {
      area.x1 = std::min(area.x1, button_area(button).x0 - button_inset);
    }
  }
  fill(canvas, bar, last);
  if (!has_area(area)) {
    return;
  }
  canvas.fill_rect(area, {.gradient = gfx::LinearGradient{
                              .p0 = {area.x0, area.y0},
                              .p1 = {area.x1, area.y0},
                              .stops = {{{.offset = 0, .color = first},
                                         {.offset = 1, .color = last}}},
                              .count = 2}});
  const float room = area.width() - (2 * title_margin);
  if (title().empty() || !(room > 0)) {
    return;
  }
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::bold;
  const std::string shown = fitted_title(system, role, room);
  const text::FontHeight height = system.height(role);
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(
          canvas, {area.x0 + title_margin, std::round(baseline)},
          {.color = palette.get(is_focus() ? ColorRole::window_text
                                           : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace windowsclassiclook::details
