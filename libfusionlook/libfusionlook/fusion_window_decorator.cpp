// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfusionlook/private/fusion_window_decorator.hpp>

#include <libfusionlook/private/fusion_colors.hpp>
#include <libfusionlook/private/fusion_control_look.hpp>
#include <libfusionlook/private/fusion_drawing.hpp>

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
#include <cmath>
#include <ranges>
#include <string>

namespace fusionlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/looks/fusion-look.md, "Window frame".
// The frame: a line, a lighter or darker one, and two in the window's color.
constexpr float frame_width = 4;
constexpr float frame_line = 0.478F;
constexpr float light_line = 1.5F;
constexpr float dark_line = 0.83F;
// The title bar with its lines, and its buttons
constexpr float caption_height = 24;
constexpr float caption_radius = 8;
constexpr float caption_light = 1.2F;
constexpr float caption_start = 1.11F;
constexpr float button_size = 18;
constexpr float button_gap = 2;
constexpr float button_top = 3;
constexpr float button_right = 2;
// The room beside the title
constexpr float title_room = 5;
// How far from the content outwards one can take hold of a window to resize it,
// and how far along the frame from a corner
constexpr float resize_width = 4;
constexpr float resize_corner = 16;

// from left to right
constexpr std::array buttons{Region::minimize_button, Region::zoom_button,
                             Region::close_button};

// The sign of a button in \a cell, 18 x 18: a cross (close), a line (minimize)
// or a window (maximize).
void draw_sign(gfx::Canvas& canvas, const gfx::Rect& cell, Region button,
               const gfx::Color& color) {
  const auto draw = [&](const gfx::Rect& part) {
    fill(canvas, part.offset_by_copy(cell.x0, cell.y0), color);
  };
  if (button == Region::minimize_button) {
    draw({5, 11, 12, 13});
    return;
  }
  if (button == Region::zoom_button) {
    draw({5, 5, 13, 7});
    draw({5, 7, 6, 12});
    draw({12, 7, 13, 12});
    draw({5, 12, 13, 13});
    return;
  }
  // the left half of the cross, row by row; the lower one mirrors it
  constexpr auto rows = std::to_array<gfx::Rect>(
      {{4, 4, 6, 5}, {4, 5, 7, 6}, {5, 6, 8, 7}, {6, 7, 9, 8}, {7, 8, 9, 9}});
  for (const gfx::Rect& row : rows) {
    draw(row);
    draw({button_size - row.x1, row.y0, button_size - row.x0, row.y1});
    draw({row.x0, button_size - row.y1, row.x1, button_size - row.y0});
    draw({button_size - row.x1, button_size - row.y1, button_size - row.x0,
          button_size - row.y0});
  }
}

}  // namespace

FusionWindowDecorator::FusionWindowDecorator(const text::TextSystem& text)
    : lookcommon::ThinFrame(text, {.order = buttons, .small_only_closes = true},
                            {.edge = frame_width,
                             .line = line_width,
                             .width = resize_width,
                             .corner = resize_corner}) {}

float FusionWindowDecorator::bar_width() const {
  const int shown = button_count();
  return std::max(
      content_size().w,
      (static_cast<float>(shown) * (button_size + button_gap)) + button_right);
}

gfx::Insets FusionWindowDecorator::edges() const {
  const float side = edge();
  const float top = has_title_bar() ? caption_height : side;
  return {.left = side, .top = top, .right = side, .bottom = side};
}

float FusionWindowDecorator::top_grip() const {
  return has_title_bar() ? button_top : edge();
}

gfx::Rect FusionWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // its upper rows and its ends resize the window like the frame
  return {0, button_top - caption_height, bar_width(), 0};
}

gfx::Rect FusionWindowDecorator::bar_rect() const {
  const gfx::Rect frame = frame_rect();
  return {frame.x0, frame.y0, frame.x1, 0};
}

gfx::Rect FusionWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect bar = bar_rect();
  float right = bar.x1 - edge() - button_right;
  // those further to the right come first
  for (const Region other : std::views::reverse(buttons)) {
    if (other == button) {
      break;
    }
    if (is_enabled(other)) {
      right -= button_size + button_gap;
    }
  }
  const float top = bar.y0 + button_top;
  return {right - button_size, top, right, top + button_size};
}

gfx::Rect FusionWindowDecorator::caption_rect() const {
  gfx::Rect area = bar_rect();
  for (const Region button : buttons) {
    if (is_enabled(button)) {
      area.x1 = std::min(area.x1, button_rect(button).x0);
    }
  }
  return area;
}

void FusionWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  // the window's color where the content is narrower than the buttons, too
  gfx::Rect inside = frame;
  if (has_title_bar()) {
    inside.y0 = 0;
  }
  fill(canvas, inside, theme.panel);
  draw_lines(canvas, inside, times(theme.panel, frame_line),
             has_title_bar()
                 ? BorderFlags(Border::left) | Border::right | Border::bottom
                 : ngui::look::all_borders);
  if (edge() == frame_width && has_area(inside)) {
    draw_lines(canvas, inside, times(theme.panel, dark_line),
               BorderFlags(Border::right) | Border::bottom);
    draw_lines(canvas, inside, times(theme.panel, light_line), Border::left);
  }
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

gfx::Color FusionWindowDecorator::bar_line(const Palette& palette) const {
  return palette.get(is_focus() ? ColorRole::window_border
                                : ColorRole::window_inactive_border);
}

gfx::Color FusionWindowDecorator::bar_text(const Palette& palette) const {
  return palette.get(is_focus() ? ColorRole::window_text
                                : ColorRole::window_inactive_text);
}

void FusionWindowDecorator::draw_bar(DrawContext& context) const {
  const gfx::Color color = context.palette.get(
      is_focus() ? ColorRole::window_tab : ColorRole::window_inactive_tab);
  gfx::Canvas& canvas = context.canvas;
  gfx::Rect bar = bar_rect();
  // the two upper corners are round
  const auto radii = [](float radius) {
    return gfx::Radii{.tl = radius, .tr = radius, .br = 0, .bl = 0};
  };
  fill_round(canvas, bar, radii(caption_radius),
             {.color = bar_line(context.palette)});
  bar = bar.inset_by_copy(line_width, line_width);
  fill_round(canvas, bar, radii(caption_radius - line_width),
             {.color = times(color, caption_light)});
  // below the light line the surface begins
  bar.y0 += line_width;
  fill_round(
      canvas, bar, radii(caption_radius - (2 * line_width)),
      face_paint(bar, {.start = times(color, caption_start), .end = color}));
}

void FusionWindowDecorator::draw_button(DrawContext& context,
                                        Region button) const {
  const gfx::Rect cell = button_rect(button);
  if (!has_area(cell)) {
    return;
  }
  constexpr float light = 0.24F;
  constexpr float pressed = 0.836F;
  gfx::Canvas& canvas = context.canvas;
  // a light line lies a pixel further to the right and below
  draw_ring(canvas, cell.offset_by_copy(line_width, line_width),
            hex(0xFFFFFF, light), ngui::look::all_borders, corner_radius);
  if (is_pressed(button)) {
    const gfx::Color color = context.palette.get(
        is_focus() ? ColorRole::window_tab : ColorRole::window_inactive_tab);
    fill_round(canvas, cell, radii_of(corner_radius, ngui::look::all_borders),
               {.color = times(color, pressed)});
  }
  draw_ring(canvas, cell, bar_line(context.palette), ngui::look::all_borders,
            corner_radius);
  draw_sign(canvas, cell, button, bar_text(context.palette));
}

void FusionWindowDecorator::draw_caption(DrawContext& context) const {
  const gfx::Rect area =
      caption_rect().inset_by_copy(edge() + title_room, line_width);
  if (!has_area(area) || title().empty()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
  const std::string shown = fitted_title(system, role, area.width());
  const text::FontHeight height = system.height(role);
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  // in the middle of what the buttons leave
  const float free = area.width() - system.string_width(shown, role);
  const float x = area.x0 + std::max(0.0F, std::round(free / 2));
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(canvas, {x, std::round(baseline)},
            {.color = bar_text(context.palette)});
  canvas.restore();
}

}  // namespace fusionlook::details
