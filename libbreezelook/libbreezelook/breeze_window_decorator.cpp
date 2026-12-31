// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbreezelook/private/breeze_window_decorator.hpp>

#include <libbreezelook/private/breeze_colors.hpp>
#include <libbreezelook/private/breeze_control_look.hpp>
#include <libbreezelook/private/breeze_drawing.hpp>

#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/insets.hpp>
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
#include <string>

namespace breezelook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/looks/breeze-look.md, "Window frame".
// The theme draws no line around a window: its shadow sets it off.
constexpr float title_bar_height = 28;
constexpr Shadow active_shadow{
    .drop = 10, .blur = 42, .spread = 1, .opacity = 0.82F};
constexpr Shadow inactive_shadow{
    .drop = 10, .blur = 49, .spread = -6, .opacity = 0.54F};

// The buttons: a symbol, on a disk under the mouse
constexpr float button_size = 18;
constexpr float button_center = 14;
constexpr float button_distance = 24;
constexpr Shade pressed_disk{.light = hex(0xA6A8AB), .dark = hex(0x686A6D)};
constexpr gfx::Color close_disk = hex(0xFF98A2);
constexpr gfx::Color close_pressed_disk = hex(0x6D2229);
// Their symbols: an angle 10 wide and 5 high, a cross 8 wide
constexpr float angle_half = 5;
constexpr float cross_half = 4;

constexpr float title_margin = 6;

// Where one takes the window to resize it: outside its edges, at its corners
// along both of them
constexpr float resize_outside = 5;
constexpr float resize_corner = 10;

constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

}  // namespace

BreezeWindowDecorator::BreezeWindowDecorator(const text::TextSystem& text)
    : lookcommon::ShadowFrame(
          text, {.order = buttons},
          {.corner = resize_corner, .outside = resize_outside}) {}

float BreezeWindowDecorator::bar_width() const {
  const int count = button_count();
  const float needed =
      count == 0 ? 0
                 : (2 * button_center) +
                       (static_cast<float>(count - 1) * button_distance);
  return std::max(content_size().w, needed);
}

gfx::Insets BreezeWindowDecorator::edges() const {
  const float top = has_title_bar() ? title_bar_height : 0;
  return {.left = 0, .top = top, .right = 0, .bottom = 0};
}

gfx::Rect BreezeWindowDecorator::bounds() const {
  const gfx::Rect frame = frame_rect();
  if (!has_border()) {
    return frame;
  }
  // room for the larger shadow, so that the bounds stay when the focus moves
  const float reach = active_shadow.reach();
  return {frame.x0 - reach, frame.y0 - reach + active_shadow.drop,
          frame.x1 + reach, frame.y1 + reach + active_shadow.drop};
}

gfx::Rect BreezeWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right, without gaps for the buttons the window does without
  const float x = bar_width() - button_center -
                  (static_cast<float>(place_of(button)) * button_distance);
  const float y = button_center - title_bar_height;
  const float half = button_size / 2;
  return {x - half, y - half, x + half, y + half};
}

void BreezeWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !frame.is_finite() || frame.is_empty()) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  // the window's shape: round above, square below
  const float radius = has_title_bar() ? corner_radius : 0;
  const gfx::Radii radii{.tl = radius, .tr = radius, .br = 0, .bl = 0};

  // the shadow of the window, not under its content
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  draw_shadow(canvas, {.rect = frame, .radii = radii},
              is_focus() ? active_shadow : inactive_shadow);
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }

  const gfx::Rect bar = title_bar_rect();
  canvas.fill_rrect(
      {.rect = bar, .radii = radii},
      {.color = palette.get(is_focus() ? ColorRole::window_tab
                                       : ColorRole::window_inactive_tab)});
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

void BreezeWindowDecorator::draw_button(DrawContext& context,
                                        Region button) const {
  const gfx::Rect disk = button_rect(button);
  if (disk.is_empty()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  gfx::Color color = palette.get(is_focus() ? ColorRole::window_text
                                            : ColorRole::window_inactive_text);
  const bool pressed = is_pressed(button);
  if (pressed || hover() == button) {
    const bool close = button == Region::close_button;
    gfx::Color fill = close ? close_disk : color;
    if (pressed) {
      fill = close ? close_pressed_disk : pressed_disk.for_palette(palette);
    }
    canvas.fill_ellipse(disk, {.color = fill});
    // the symbol is cut out of the disk
    color = palette.get(is_focus() ? ColorRole::window_tab
                                   : ColorRole::window_inactive_tab);
  }

  const float x = (disk.x0 + disk.x1) / 2;
  const float y = (disk.y0 + disk.y1) / 2;
  if (button != Region::close_button) {
    // half a pixel towards its point
    const bool down = button == Region::minimize_button;
    const float shift = down ? 0.5F : -0.5F;
    draw_arrow(canvas,
               {x - angle_half, y + shift - angle_half, x + angle_half,
                y + shift + angle_half},
               down ? ArrowDirection::down : ArrowDirection::up, color,
               angle_half);
    return;
  }
  const auto falling = std::to_array<gfx::Point>(
      {{x - cross_half, y - cross_half}, {x + cross_half, y + cross_half}});
  const auto rising = std::to_array<gfx::Point>(
      {{x - cross_half, y + cross_half}, {x + cross_half, y - cross_half}});
  draw_stroke(canvas, falling, line_width, color);
  draw_stroke(canvas, rising, line_width, color);
}

void BreezeWindowDecorator::draw_title(DrawContext& context) const {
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
  constexpr text::FontRole role = text::FontRole::plain;
  const std::string shown = fitted_title(system, role, right - left);
  const float width = system.string_width(shown, role);
  const float centered = (bar_width() - width) / 2;
  const float x = std::max(left, std::min(centered, right - width));
  const text::FontHeight height = system.height(role);
  const float baseline =
      button_center - title_bar_height + ((height.ascent - height.descent) / 2);
  system.shape(shown, role)
      .draw(context.canvas, {x, baseline},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
}

}  // namespace breezelook::details
