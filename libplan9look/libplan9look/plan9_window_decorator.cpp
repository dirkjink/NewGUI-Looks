// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplan9look/private/plan9_window_decorator.hpp>

#include <libplan9look/private/plan9_colors.hpp>
#include <libplan9look/private/plan9_control_look.hpp>
#include <libplan9look/private/plan9_drawing.hpp>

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
#include <string>
#include <vector>

namespace plan9look::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/looks/plan9-look.md, "Window frame".
// The frame around the window, as wide as rio's
constexpr float frame_width = 4;
// The title, a tag of Acme, with the line below it
constexpr float title_height = 20;
constexpr float title_line = 1;
constexpr float title_bar_height = frame_width + title_height + title_line;

// The buttons: Acme's boxes, this far from the edges of the title and from each
// other
constexpr float button_size = 14;
constexpr float button_line = 2;
constexpr float button_inset = 3;
constexpr float button_step = button_size + button_inset;

// The buttons, from the right end on
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// Before the title, and between it and a button
constexpr float title_margin = 6;

// How far a corner of the frame, which resizes in two directions, reaches along
// the edges
constexpr float corner_length = 20;

// The sign of a button in \a box, the area inside its border.
void draw_symbol(gfx::Canvas& canvas, const gfx::Rect& box, Region button,
                 const gfx::Color& color) {
  constexpr float sign_size = 6;
  constexpr float stroke = 1.5F;
  if (!has_area(box)) {
    return;
  }
  switch (button) {
    case Region::minimize_button: {
      // the lowest rows of the others
      gfx::Rect line = box_in(box, {sign_size, sign_size});
      line.y0 = line.y1 - (2 * line_width);
      fill(canvas, line, color);
      break;
    }
    case Region::zoom_button: {
      gfx::Rect square = box_in(box, {sign_size, sign_size});
      draw_lines(canvas, square, color);
      break;
    }
    default: {
      const gfx::Rect cross = box_in(box, {sign_size, sign_size});
      const auto draw = [&](gfx::Point from, gfx::Point to) {
        const auto line = std::to_array<gfx::Point>({from, to});
        canvas.stroke_polyline(line, false,
                               {.color = color, .stroke_width = stroke});
      };
      draw({cross.x0, cross.y0}, {cross.x1, cross.y1});
      draw({cross.x0, cross.y1}, {cross.x1, cross.y0});
      break;
    }
  }
}

}  // namespace

Plan9WindowDecorator::Plan9WindowDecorator(const text::TextSystem& text)
    : lookcommon::WindowFrame(text, {.order = buttons}) {}

float Plan9WindowDecorator::bar_width() const {
  return std::max(
      content_size().w,
      (static_cast<float>(button_count()) * button_step) + button_inset);
}

gfx::Insets Plan9WindowDecorator::edges() const {
  const float top = has_title_bar() ? title_bar_height : frame_width;
  return {.left = frame_width,
          .top = top,
          .right = frame_width,
          .bottom = frame_width};
}

gfx::Rect Plan9WindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the frame above it and the line below it
  return {0, -title_line - title_height, bar_width(), -title_line};
}

gfx::Rect Plan9WindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right, without gaps for the ones the window does without
  const int place = place_of(button);
  const gfx::Rect title = title_bar_rect();
  const float along = button_inset + (static_cast<float>(place) * button_step);
  const float x = title.x1 - along - button_size;
  const float y = title.y0 + button_inset;
  return {x, y, x + button_size, y + button_size};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
Plan9WindowDecorator::resize_areas() const {
  // the frame itself: strips along the edges, and corners of two arms each
  gfx::Insets grip = edges();
  grip.top = frame_width;
  return resize_strips(grip, corner_within(corner_length, frame_width));
}

void Plan9WindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  const gfx::Color border =
      palette.get(is_focus() ? ColorRole::window_border
                             : ColorRole::window_inactive_border);
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  fill(canvas, frame, border);
  // a title bar wider than its content: the window goes on below it
  fill(canvas, {0, 0, frame.x1 - frame_width, frame.y1 - frame_width},
       palette.get(ColorRole::panel_background));
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }
  const Theme& theme = theme_of(palette);
  const gfx::Rect title = title_bar_rect();
  fill(canvas, title, palette.get(ColorRole::window_tab));
  fill(canvas, {title.x0, title.y1, title.x1, title.y1 + title_line},
       theme.tag_line);
  for (const Region button : buttons) {
    draw_button(context, button_rect(button), button, is_pressed(button));
  }
  draw_title(context);
}

gfx::Color Plan9WindowDecorator::text_color(const Palette& palette) const {
  return palette.get(is_focus() ? ColorRole::window_text
                                : ColorRole::window_inactive_text);
}

void Plan9WindowDecorator::draw_button(DrawContext& context, gfx::Rect area,
                                       Region button, bool pressed) const {
  if (!has_area(area)) {
    return;
  }
  const gfx::Color box = theme_of(context.palette).tag_line;
  if (pressed) {
    fill(context.canvas, area, box);
  }
  draw_lines(context.canvas, area, box, ngui::look::all_borders, button_line);
  draw_symbol(context.canvas, area, button, text_color(context.palette));
}

void Plan9WindowDecorator::draw_title(DrawContext& context) const {
  gfx::Rect area = title_bar_rect();
  for (const Region region : buttons) {
    if (const gfx::Rect button = button_rect(region); has_area(button)) {
      area.x1 = std::min(area.x1, button.x0);
    }
  }
  area.x0 += title_margin;
  area.x1 -= title_margin;
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color ink = text_color(context.palette);
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
  const std::string shown = fitted_title(system, role, area.width());
  if (!shown.empty()) {
    const text::FontHeight height = system.height(role);
    const float baseline =
        ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
    canvas.save();
    canvas.clip_rect(area);
    system.shape(shown, role)
        .draw(canvas, {std::round(area.x0), std::round(baseline)},
              {.color = ink});
    canvas.restore();
  }
}

}  // namespace plan9look::details
