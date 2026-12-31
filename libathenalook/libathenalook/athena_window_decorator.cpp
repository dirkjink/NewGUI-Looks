// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libathenalook/private/athena_window_decorator.hpp>

#include <libathenalook/private/athena_colors.hpp>
#include <libathenalook/private/athena_control_look.hpp>
#include <libathenalook/private/athena_drawing.hpp>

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

namespace athenalook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::look::Border;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/looks/athena-look.md, "Window frame".
// The frame around the window, and the line between the title and the content
constexpr float frame_width = 2;
// The title: a line of its font and four pixels
constexpr float title_height = 22;
constexpr float title_bar_height = frame_width + title_height + frame_width;

// The buttons: boxes in the title, this far from its edges and from each other
constexpr float button_size = 16;
constexpr float button_inset = 3;
constexpr float button_step = button_size + button_inset;

// The buttons at the right, from the one that resizes the window on
constexpr std::array right_buttons{Region::close_button, Region::zoom_button};
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// Between a button, the title and the pattern beside it
constexpr float title_margin = 8;
// Between the pattern and the edge of the title above and below it
constexpr float pattern_inset = 2;

// How far a corner of the frame, which resizes in two directions, reaches along
// the edges
constexpr float corner_length = 20;

// The sign of a button in \a box, the area inside its border.
void draw_symbol(gfx::Canvas& canvas, const gfx::Rect& box, Region button,
                 const gfx::Color& color) {
  constexpr float disk_size = 8;
  constexpr float square_size = 8;
  constexpr float cross_size = 7;
  // the squares of the button that resizes, from its left upper corner
  constexpr std::array corners{4.0F, 9.0F};
  if (!has_area(box)) {
    return;
  }
  switch (button) {
    case Region::minimize_button:
      canvas.fill_ellipse(box_in(box, {disk_size, disk_size}),
                          {.color = color});
      break;
    case Region::zoom_button: {
      gfx::Rect square = box_in(box, {square_size, square_size});
      draw_lines(canvas, square, color);
      break;
    }
    case Region::close_button: {
      const gfx::Rect cross = box_in(box, {cross_size, cross_size});
      constexpr float stroke = 1.5F;
      const auto draw = [&](gfx::Point from, gfx::Point to) {
        const auto line = std::to_array<gfx::Point>({from, to});
        canvas.stroke_polyline(line, false,
                               {.color = color, .stroke_width = stroke});
      };
      draw({cross.x0, cross.y0}, {cross.x1, cross.y1});
      draw({cross.x0, cross.y1}, {cross.x1, cross.y0});
      break;
    }
    default:
      for (const float at : corners) {
        gfx::Rect square{box.x0, box.y0, box.x0 + at + line_width,
                         box.y0 + at + line_width};
        draw_lines(canvas, square, color,
                   BorderFlags(Border::right) | Border::bottom);
      }
      break;
  }
}

}  // namespace

AthenaWindowDecorator::AthenaWindowDecorator(const text::TextSystem& text)
    : lookcommon::WindowFrame(text, {.order = buttons}) {}

float AthenaWindowDecorator::bar_width() const {
  const int count = button_count() + (is_resizable() ? 1 : 0);
  return std::max(content_size().w,
                  (static_cast<float>(count) * button_step) + button_inset);
}

gfx::Insets AthenaWindowDecorator::edges() const {
  const float top = has_title_bar() ? title_bar_height : frame_width;
  return {.left = frame_width,
          .top = top,
          .right = frame_width,
          .bottom = frame_width};
}

gfx::Rect AthenaWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the frame above it and the line below it
  return {0, -frame_width - title_height, bar_width(), -frame_width};
}

gfx::Rect AthenaWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // the one that minimizes at the left, the others from the right, without gaps
  // for the ones the window does without
  if (button == Region::minimize_button) {
    return button_at(0, false);
  }
  int place = is_resizable() ? 1 : 0;
  for (const Region other : right_buttons) {
    if (other == button) {
      break;
    }
    place += is_enabled(other) ? 1 : 0;
  }
  return button_at(place, true);
}

gfx::Rect AthenaWindowDecorator::button_at(int place, bool from_right) const {
  const gfx::Rect title = title_bar_rect();
  const float along = button_inset + (static_cast<float>(place) * button_step);
  const float x =
      from_right ? title.x1 - along - button_size : title.x0 + along;
  const float y = title.y0 + button_inset;
  return {x, y, x + button_size, y + button_size};
}

gfx::Rect AthenaWindowDecorator::resize_button_rect() const {
  return has_title_bar() && is_resizable() ? button_at(0, true)
                                           : gfx::Rect{0, 0, 0, 0};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
AthenaWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame itself: strips along the edges, and corners of two arms each
  gfx::Insets grip = edges();
  grip.top = frame_width;
  std::vector<ResizeArea> areas =
      resize_strips(grip, corner_within(corner_length, frame_width));
  // twm's button for it, which pulls the corner it lies in
  areas.insert(areas.begin(), {.rect = resize_button_rect(),
                               .region = Region::right_top_corner});
  return areas;
}

void AthenaWindowDecorator::draw(DrawContext& context) {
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
  fill(canvas, title_bar_rect(), title_color(palette));
  for (const Region button : buttons) {
    draw_button(context, button_rect(button), button, is_pressed(button));
  }
  draw_button(context, resize_button_rect(), Region::right_top_corner, false);
  draw_title(context);
}

gfx::Color AthenaWindowDecorator::title_color(const Palette& palette) const {
  return palette.get(is_focus() ? ColorRole::window_tab
                                : ColorRole::window_inactive_tab);
}

gfx::Color AthenaWindowDecorator::text_color(const Palette& palette) const {
  return palette.get(is_focus() ? ColorRole::window_text
                                : ColorRole::window_inactive_text);
}

void AthenaWindowDecorator::draw_button(DrawContext& context, gfx::Rect area,
                                        Region button, bool pressed) const {
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Color ink = text_color(context.palette);
  if (pressed) {
    fill(canvas, area, ink);
  }
  draw_lines(canvas, area, ink);
  draw_symbol(canvas, area, button,
              pressed ? title_color(context.palette) : ink);
}

void AthenaWindowDecorator::draw_title(DrawContext& context) const {
  gfx::Rect area = title_bar_rect();
  if (const gfx::Rect button = button_rect(Region::minimize_button);
      has_area(button)) {
    area.x0 = button.x1;
  }
  for (const gfx::Rect& button :
       {resize_button_rect(), button_rect(Region::close_button),
        button_rect(Region::zoom_button)}) {
    if (has_area(button)) {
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
  constexpr text::FontRole role = text::FontRole::bold;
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
    area.x0 += std::ceil(system.string_width(shown, role)) + title_margin;
  }
  // the pattern that tells the active window: twm draws the two colors in turns
  if (is_focus()) {
    constexpr float every_other = 0.5F;
    fill(canvas,
         {area.x0, area.y0 + pattern_inset, area.x1, area.y1 - pattern_inset},
         mixed(title_color(context.palette), ink, every_other));
  }
}

}  // namespace athenalook::details
