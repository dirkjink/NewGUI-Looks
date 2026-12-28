// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libclearlookslook/private/clearlooks_window_decorator.hpp>

#include <libclearlookslook/private/clearlooks_colors.hpp>
#include <libclearlookslook/private/clearlooks_control_look.hpp>
#include <libclearlookslook/private/clearlooks_drawing.hpp>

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
#include <optional>
#include <string>
#include <vector>

namespace clearlookslook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::Border;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/clearlooks-look.md, "Window frame".
// Without the line around the window, which lies outside the frame's rectangle
constexpr float title_bar_height = 25;
constexpr float window_radius = 5;
// Inside that line is another one around the content, light at the left and
// dark at the right and below.
constexpr float bevel = 1;
constexpr gfx::Color bevel_light = hex(0xFFFFFF);
constexpr gfx::Color bevel_light_inactive = hex(0xF4F4F3);
constexpr gfx::Color bevel_shade = hex(0xD2D0CE);

// the title bar, and the line around it, which is not the one beside the
// content
constexpr Tint bar_first{.own = hex(0xB2CCED),
                         .tone = {.lightness = 1.182F, .saturation = 1.19F}};
constexpr Tint bar_from{.own = hex(0x98B9E2),
                        .tone = {.lightness = 1.077F, .saturation = 1.074F}};
constexpr Tint bar_above{.own = hex(0x8BAFDC),
                         .tone = {.lightness = 1.023F, .saturation = 1.028F}};
constexpr Tint bar_below{.own = hex(0x85ABD9),
                         .tone = {.lightness = 0.997F, .saturation = 1.006F}};
constexpr Tint bar_to{.own = hex(0x79A1D1),
                      .tone = {.lightness = 0.94F, .saturation = 0.937F}};
constexpr Tint bar_last{.own = hex(0x4E76A8),
                        .tone = {.lightness = 0.701F, .saturation = 0.701F}};
constexpr Tint bar_line{.own = hex(0x455D7C),
                        .tone = {.lightness = 0.55F, .saturation = 0.546F}};
constexpr Face bar_inactive{
    .first = hex(0xF9F8F8),
    .from = hex(0xEAE9E8),
    .to = hex(0xD5D2D0),
    .last = hex(0x9D9A96),
    .step = Step{.above = hex(0xE1E0DF), .below = hex(0xDDDBD9)}};
constexpr Shadow active_shadow{
    .drop = 0, .blur = 14, .spread = 6, .opacity = 0.18F};
constexpr Shadow inactive_shadow{
    .drop = 0, .blur = 12, .spread = 5, .opacity = 0.18F};

// The buttons: squares with round corners, sunk into the bar
constexpr float button_size = 20;
constexpr float button_radius = 3;
constexpr float button_center = 14;
constexpr float button_middle = 12;
constexpr float button_distance = 24;
constexpr Tint button_line{.own = hex(0x48668A),
                           .tone = {.lightness = 0.598F, .saturation = 0.602F}};
constexpr Tint button_line_pressed{
    .own = hex(0x455D7C), .tone = {.lightness = 0.55F, .saturation = 0.546F}};
constexpr gfx::Color button_line_inactive = hex(0x918E8A);
constexpr Tint sunk_from{.own = hex(0x82A8D7),
                         .tone = {.lightness = 0.983F, .saturation = 0.987F}};
constexpr Tint sunk_to{.own = hex(0x94B6E1),
                       .tone = {.lightness = 1.063F, .saturation = 1.077F}};
constexpr Face sunk_inactive = falling_face(hex(0xD9D7D5), hex(0xE4E3E2));
constexpr Tint button_first{.own = hex(0xB2CCED),
                            .tone = {.lightness = 1.182F, .saturation = 1.19F}};
constexpr Tint button_from{.own = hex(0x9DBCE4),
                           .tone = {.lightness = 1.097F, .saturation = 1.088F}};
constexpr Tint button_above{.own = hex(0x8FB2DE),
                            .tone = {.lightness = 1.04F, .saturation = 1.044F}};
constexpr Tint button_below{
    .own = hex(0x85ABD9), .tone = {.lightness = 0.997F, .saturation = 1.006F}};
constexpr Tint button_to{.own = hex(0x779FD0),
                         .tone = {.lightness = 0.932F, .saturation = 0.932F}};
constexpr Tint button_last{.own = hex(0x749DCF),
                           .tone = {.lightness = 0.92F, .saturation = 0.932F}};
constexpr Tint hover_from{.own = hex(0xB1C9E9),
                          .tone = {.lightness = 1.168F, .saturation = 1.073F}};
constexpr Tint hover_above{.own = hex(0xA5C1E5),
                           .tone = {.lightness = 1.123F, .saturation = 1.057F}};
constexpr Tint hover_below{.own = hex(0x9DBBE0),
                           .tone = {.lightness = 1.085F, .saturation = 0.995F}};
constexpr Tint hover_to{.own = hex(0x92B2D9),
                        .tone = {.lightness = 1.034F, .saturation = 0.925F}};
constexpr Tint hover_last{.own = hex(0x90B1D9),
                          .tone = {.lightness = 1.028F, .saturation = 0.939F}};
constexpr Tint pressed_from{
    .own = hex(0x7BA2D2), .tone = {.lightness = 0.949F, .saturation = 0.942F}};
constexpr Tint pressed_to{.own = hex(0x7199CC),
                          .tone = {.lightness = 0.903F, .saturation = 0.903F}};
constexpr Tint pressed_edge{.own = hex(0x7099CC),
                            .tone = {.lightness = 0.9F, .saturation = 0.908F}};
constexpr Face button_inactive{
    .first = hex(0xFFFFFF),
    .from = hex(0xFFFFFF),
    .to = hex(0xE9E8E7),
    .last = hex(0xE7E5E4),
    .step = Step{.above = hex(0xFDFDFD), .below = hex(0xF7F7F6)}};
// the symbols, light with a dark line around them
constexpr Tint symbol_color{
    .own = hex(0xE1EAF6), .tone = {.lightness = 1.342F, .saturation = 1.032F}};
constexpr Tint symbol_outline{
    .own = hex(0x4E76A8), .tone = {.lightness = 0.701F, .saturation = 0.701F}};
constexpr gfx::Color symbol_inactive = hex(0x6B6A6A);
constexpr float cross_half = 3.7F;
constexpr float cross_line = 2.4F;

// The title, in the middle of the room beside the buttons, with a dark line
// around its letters
constexpr float title_margin = 7;
constexpr float title_middle = 13;
constexpr Tint title_outline{
    .own = hex(0x4E76A8), .tone = {.lightness = 0.701F, .saturation = 0.701F}};

// Where one takes the window to resize it: outside its edges, at its corners
// along both of them
constexpr float resize_outside = 5;
constexpr float resize_corner = 10;

constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// What the title bar shows of a color of the accent.
Face button_face_of(const gfx::Color& accent, bool hovered, bool pressed) {
  if (pressed) {
    return {.first = pressed_edge.of(accent),
            .from = pressed_from.of(accent),
            .to = pressed_to.of(accent)};
  }
  if (hovered) {
    return {.first = button_first.of(accent),
            .from = hover_from.of(accent),
            .to = hover_to.of(accent),
            .last = hover_last.of(accent),
            .step = Step{.above = hover_above.of(accent),
                         .below = hover_below.of(accent)}};
  }
  return {.first = button_first.of(accent),
          .from = button_from.of(accent),
          .to = button_to.of(accent),
          .last = button_last.of(accent),
          .step = Step{.above = button_above.of(accent),
                       .below = button_below.of(accent)}};
}

// The symbol of the maximize button in \a area: a window with a thick upper
// edge.
void draw_square(gfx::Canvas& canvas, const gfx::Rect& area,
                 const gfx::Color& color,
                 const std::optional<gfx::Color>& outline) {
  constexpr float inset = 5;
  gfx::Rect square = area.inset_by_copy(inset, inset);
  if (outline.has_value()) {
    gfx::Rect around = square.inset_by_copy(-line_width, -line_width);
    draw_lines(canvas, around, *outline, ngui::look::all_borders);
  }
  draw_lines(canvas, square, color, ngui::look::all_borders);
  draw_lines(canvas, square, color, Border::top);
  if (outline.has_value()) {
    draw_lines(canvas, square, *outline, ngui::look::all_borders);
  }
}

// The symbol of \a button in \a area, with a line of \a outline around it.
void draw_symbol(gfx::Canvas& canvas, Region button, const gfx::Rect& area,
                 const gfx::Color& color,
                 const std::optional<gfx::Color>& outline) {
  if (button == Region::zoom_button) {
    draw_square(canvas, area, color, outline);
    return;
  }
  if (button == Region::minimize_button) {
    const gfx::Rect bar{area.x0 + 5, area.y0 + 13, area.x0 + 15, area.y0 + 15};
    if (outline.has_value()) {
      canvas.fill_rect(bar.inset_by_copy(-line_width, -line_width),
                       {.color = *outline});
    }
    canvas.fill_rect(bar, {.color = color});
    return;
  }
  const float x = (area.x0 + area.x1) / 2;
  const float y = (area.y0 + area.y1) / 2;
  const auto draw_cross = [&](float half, float width, const gfx::Color& with) {
    const gfx::Paint paint{.color = with, .stroke_width = width};
    for (const float slope : {1.0F, -1.0F}) {
      const auto line = std::to_array<gfx::Point>(
          {{x - half, y - (slope * half)}, {x + half, y + (slope * half)}});
      canvas.stroke_polyline(line, false, paint);
    }
  };
  if (outline.has_value()) {
    draw_cross(cross_half + line_width, cross_line + (2 * line_width),
               *outline);
  }
  draw_cross(cross_half, cross_line, color);
}

}  // namespace

ClearlooksWindowDecorator::ClearlooksWindowDecorator(
    const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool ClearlooksWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool ClearlooksWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool ClearlooksWindowDecorator::is_enabled(Region button) const {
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

int ClearlooksWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float ClearlooksWindowDecorator::bar_width() const {
  const int count = button_count();
  const float needed =
      count == 0 ? 0
                 : (2 * button_center) +
                       (static_cast<float>(count - 1) * button_distance);
  return std::max(content_size().w, needed);
}

gfx::Rect ClearlooksWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : bevel;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-bevel, -top, width + bevel, size.h + bevel};
}

gfx::Rect ClearlooksWindowDecorator::bounds() const {
  const gfx::Rect frame = frame_rect();
  if (!has_border()) {
    return frame;
  }
  // the same with and without the focus, whose shadow is the larger one
  const float reach = std::ceil(active_shadow.reach()) + line_width;
  return frame.inset_by_copy(-reach, -reach);
}

std::vector<gfx::Rect> ClearlooksWindowDecorator::footprint() const {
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

gfx::Rect ClearlooksWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect frame = frame_rect();
  return {frame.x0, frame.y0, frame.x1, 0};
}

gfx::Rect ClearlooksWindowDecorator::button_rect(Region button) const {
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

gfx::Rect ClearlooksWindowDecorator::resize_rect() const {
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
ClearlooksWindowDecorator::resize_areas() const {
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

Region ClearlooksWindowDecorator::region_at(gfx::Point where) const {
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

void ClearlooksWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void ClearlooksWindowDecorator::draw(DrawContext& context) {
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
  draw_bevel(canvas);
  if (!has_title_bar()) {
    return;
  }

  const gfx::Rect bar = title_bar_rect();
  const gfx::Color accent = palette.get(ColorRole::window_tab);
  // beside the title bar the line has its color
  canvas.save();
  canvas.clip_rect({border.rect.x0, border.rect.y0, border.rect.x1, bar.y1});
  canvas.fill_ring(
      border, inside,
      {.color = is_focus() ? bar_line.of(accent)
                           : palette.get(ColorRole::window_inactive_border)});
  canvas.restore();
  draw_face(canvas, {.rect = bar, .radii = radii},
            is_focus() ? Face{.first = bar_first.of(accent),
                              .from = bar_from.of(accent),
                              .to = bar_to.of(accent),
                              .last = bar_last.of(accent),
                              .step = Step{.above = bar_above.of(accent),
                                           .below = bar_below.of(accent)}}
                       : bar_inactive);
  // a title bar wider than its content: the window goes on below it
  if (const float right = bar.x1 - bevel; right > size.w && size.h > 0) {
    canvas.fill_rect({std::max(0.0F, size.w), 0, right, size.h},
                     {.color = palette.get(ColorRole::panel_background)});
  }
  for (const Region button : buttons) {
    draw_button(context, button);
  }
  draw_title(context);
}

void ClearlooksWindowDecorator::draw_bevel(gfx::Canvas& canvas) const {
  const gfx::Rect frame = frame_rect();
  const gfx::Color light = is_focus() ? bevel_light : bevel_light_inactive;
  const float top = has_title_bar() ? 0 : frame.y0;
  const auto fill = [&canvas](const gfx::Rect& rect, const gfx::Color& color) {
    if (has_area(rect)) {
      canvas.fill_rect(rect, {.color = color});
    }
  };
  fill({frame.x0, frame.y1 - bevel, frame.x1, frame.y1}, bevel_shade);
  fill({frame.x1 - bevel, top, frame.x1, frame.y1 - bevel}, bevel_shade);
  fill({frame.x0, top, frame.x0 + bevel, frame.y1}, light);
  if (!has_title_bar()) {
    fill({frame.x0, top, frame.x1, top + bevel}, light);
  }
}

void ClearlooksWindowDecorator::draw_button(DrawContext& context,
                                            Region button) const {
  const gfx::Rect area = button_rect(button);
  if (area.is_empty()) {
    return;
  }
  const gfx::Color accent = context.palette.get(ColorRole::window_tab);
  const bool pressed = is_pressed(button);
  const bool hovered = hover() == button;
  Face face = button_face_of(accent, hovered, pressed);
  Face sunk = falling_face(sunk_from.of(accent), sunk_to.of(accent));
  gfx::Color line = (pressed ? button_line_pressed : button_line).of(accent);
  gfx::Color symbol = symbol_color.of(accent);
  std::optional<gfx::Color> outline = symbol_outline.of(accent);
  if (!is_focus()) {
    sunk = sunk_inactive;
    if (!pressed && !hovered) {
      face = button_inactive;
      line = button_line_inactive;
      symbol = symbol_inactive;
      outline.reset();
    }
  }
  gfx::Canvas& canvas = context.canvas;
  const auto grown = [&area](float by) {
    return gfx::RRect{.rect = area.inset_by_copy(-by, -by),
                      .radii = gfx::Radii::uniform(button_radius + by)};
  };
  draw_face(canvas, grown(line_width), sunk);
  canvas.fill_rrect(grown(0), {.color = line});
  draw_face(canvas, grown(-line_width), face);
  draw_symbol(canvas, button, area, symbol, outline);
}

void ClearlooksWindowDecorator::draw_title(DrawContext& context) const {
  if (title().empty()) {
    return;
  }
  const float left = title_bar_rect().x0 + title_margin;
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
  const text::FontHeight height = system.height(role);
  const float baseline =
      title_middle - title_bar_height + ((height.ascent - height.descent) / 2);
  const float width = system.string_width(shown, role);
  const gfx::Point where{std::round(std::max(left, (left + right - width) / 2)),
                         std::round(baseline)};
  const auto line = system.shape(shown, role);
  const Palette& palette = context.palette;
  const gfx::Color color = palette.get(
      is_focus() ? ColorRole::window_text : ColorRole::window_inactive_text);
  // dark letters on a pale accent need no line around them
  if (constexpr gfx::Color white = hex(0xFFFFFF);
      is_focus() && color == white) {
    const gfx::Color outline =
        title_outline.of(palette.get(ColorRole::window_tab));
    for (const gfx::Point& offset :
         std::to_array<gfx::Point>({{-1, 0}, {1, 0}, {0, -1}, {0, 1}})) {
      line.draw(context.canvas, {where.x + offset.x, where.y + offset.y},
                {.color = outline});
    }
  }
  line.draw(context.canvas, where, {.color = color});
}

}  // namespace clearlookslook::details
