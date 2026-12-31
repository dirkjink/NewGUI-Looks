// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmotiflook/private/motif_window_decorator.hpp>

#include <libmotiflook/private/motif_colors.hpp>
#include <libmotiflook/private/motif_control_look.hpp>
#include <libmotiflook/private/motif_drawing.hpp>

#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/canvas.hpp>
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
#include <string>
#include <vector>

namespace motiflook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/looks/motif-look.md, "Window frame".
// The frame around the window: two lines at its outer edge and one at its inner
constexpr float frame_width = 7;
// The part of the frame above the content with the title: a line of the font
// and four pixels
constexpr float title_height = 22;
constexpr float title_bar_height = frame_width + title_height;
constexpr float button_size = title_height;
// How far a corner of the frame, which resizes in two directions, reaches along
// the edges
constexpr float corner_length = title_bar_height;

// The symbols: raised, this far from the button's edge or this thick
constexpr float symbol_inset = 4;
constexpr float small_symbol = 4;

// The buttons at the right, from there
constexpr std::array right_buttons{Region::zoom_button,
                                   Region::minimize_button};
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

constexpr float title_margin = 4;

// The room for the symbol of \a button in \a area: a bar for the window's menu,
// which closes it, a small square and a large one.
gfx::Rect symbol_in(const gfx::Rect& area, Region button) {
  const float large = button_size - (2 * symbol_inset);
  return box_in(area, {button == Region::minimize_button ? small_symbol : large,
                       button == Region::zoom_button ? large : small_symbol});
}

// The two lines across the frame where a corner begins, in \a rect.
void draw_mark(gfx::Canvas& canvas, const gfx::Rect& rect, bool upright,
               const Shades& shades) {
  if (upright) {
    fill(canvas, {rect.x0, rect.y0, rect.x0 + line_width, rect.y1},
         shades.dark);
    fill(canvas, {rect.x0 + line_width, rect.y0, rect.x1, rect.y1},
         shades.light);
  } else {
    fill(canvas, {rect.x0, rect.y0, rect.x1, rect.y0 + line_width},
         shades.dark);
    fill(canvas, {rect.x0, rect.y0 + line_width, rect.x1, rect.y1},
         shades.light);
  }
}

}  // namespace

MotifWindowDecorator::MotifWindowDecorator(const text::TextSystem& text)
    : lookcommon::WindowFrame(text, {.order = buttons}) {}

float MotifWindowDecorator::bar_width() const {
  return std::max(content_size().w,
                  static_cast<float>(button_count()) * button_size);
}

gfx::Insets MotifWindowDecorator::edges() const {
  const float top = has_title_bar() ? title_bar_height : frame_width;
  return {.left = frame_width,
          .top = top,
          .right = frame_width,
          .bottom = frame_width};
}

gfx::Rect MotifWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // the frame above it resizes the window
  return {0, -title_height, bar_width(), 0};
}

gfx::Rect MotifWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // that of the window's menu at the left, the others from the right, without
  // gaps for the ones the window does without
  float x = 0;
  if (button != Region::close_button) {
    x = bar_width() - button_size;
    for (const Region other : right_buttons) {
      if (other == button) {
        break;
      }
      if (is_enabled(other)) {
        x -= button_size;
      }
    }
  }
  return {x, -title_height, x + button_size, 0};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
MotifWindowDecorator::resize_areas() const {
  // the frame itself: strips along the edges, and corners of two arms each
  gfx::Insets grip = edges();
  grip.top = frame_width;
  return resize_strips(grip, corner_within(corner_length, frame_width));
}

Shades MotifWindowDecorator::frame_shades(const Palette& palette) const {
  return shades_of(palette.get(is_focus() ? ColorRole::window_tab
                                          : ColorRole::window_inactive_tab));
}

void MotifWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = frame_shades(palette);
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  gfx::Rect line = frame;
  draw_surface(canvas, line, shades, Relief::raised, shades.surface);
  draw_edge(canvas, line, shades, Relief::raised);
  draw_marks(canvas, shades);
  constexpr float inner = frame_width - line_width;
  line = frame.inset_by_copy(inner, inner);
  if (has_area(line)) {
    draw_edge(canvas, line, shades, Relief::sunken);
    // a title bar wider than its content: the window goes on below it
    fill(canvas, line, palette.get(ColorRole::panel_background));
  }
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }
  for (const Region button : buttons) {
    draw_button(context, button);
  }
  draw_title(context);
}

void MotifWindowDecorator::draw_marks(gfx::Canvas& canvas,
                                      const Shades& shades) const {
  if (!is_resizable()) {
    return;
  }
  const gfx::Rect frame = frame_rect();
  const float corner = corner_within(corner_length, frame_width);
  // a dark line and a light one, the latter where the corner ends
  for (const float x : {frame.x0 + corner, frame.x1 - corner}) {
    for (const float y : {frame.y0, frame.y1 - frame_width}) {
      draw_mark(canvas, {x - line_width, y, x + line_width, y + frame_width},
                true, shades);
    }
  }
  for (const float y : {frame.y0 + corner, frame.y1 - corner}) {
    for (const float x : {frame.x0, frame.x1 - frame_width}) {
      draw_mark(canvas, {x, y - line_width, x + frame_width, y + line_width},
                false, shades);
    }
  }
}

void MotifWindowDecorator::draw_button(DrawContext& context,
                                       Region button) const {
  gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = frame_shades(context.palette);
  gfx::Rect symbol = symbol_in(area, button);
  draw_surface(canvas, area, shades,
               is_pressed(button) ? Relief::sunken : Relief::raised,
               shades.surface);
  draw_edge(canvas, symbol, shades, Relief::raised);
}

void MotifWindowDecorator::draw_title(DrawContext& context) const {
  // between the buttons, a surface of its own
  gfx::Rect area = title_bar_rect();
  area.x0 = std::max(area.x0, button_rect(Region::close_button).x1);
  for (const Region button : right_buttons) {
    if (is_enabled(button)) {
      area.x1 = std::min(area.x1, button_rect(button).x0);
    }
  }
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = frame_shades(context.palette);
  draw_surface(canvas, area, shades, Relief::raised, shades.surface);
  const float room = area.width() - (2 * title_margin);
  if (title().empty() || !(room > 0)) {
    return;
  }
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
  const std::string shown = fitted_title(system, role, room);
  const float width = system.string_width(shown, role);
  const text::FontHeight height = system.height(role);
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(canvas,
            {std::round((area.x0 + area.x1 - width) / 2), std::round(baseline)},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace motiflook::details
