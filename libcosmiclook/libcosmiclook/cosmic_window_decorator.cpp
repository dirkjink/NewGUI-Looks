// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcosmiclook/private/cosmic_window_decorator.hpp>

#include <libcosmiclook/private/cosmic_colors.hpp>
#include <libcosmiclook/private/cosmic_control_look.hpp>
#include <libcosmiclook/private/cosmic_drawing.hpp>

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
#include <string>
#include <vector>

namespace cosmiclook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/cosmic-look.md, "Window frame".
constexpr float title_bar_height = 48;
// inside the line around the window
constexpr float window_radius = 7;
// The line around the window, outside its content, and around that one the
// hint, a wider line in the accent, while the window has the focus.
constexpr float edge_width = 1;
constexpr float hint_width = 3;
// from the outermost of these lines
constexpr ShadowShade active_shadow{
    .light = {.drop = 5, .blur = 21, .spread = 4, .opacity = 0.254F},
    .dark = {.drop = 5, .blur = 22, .spread = 3, .opacity = 0.351F}};
constexpr ShadowShade inactive_shadow{
    .light = {.drop = 5, .blur = 23, .spread = 5, .opacity = 0.219F},
    .dark = {.drop = 5, .blur = 23, .spread = 5, .opacity = 0.283F}};
// what the shadows, all with one drop, reach beyond the frame
constexpr float shadow_drop = 5;
constexpr float shadow_reach = 29;

// The buttons: circles from the right, closing first, with a symbol in the
// accent.
constexpr float button_size = 32;
constexpr float button_pitch = 40;
constexpr float button_margin = 8;
constexpr float cross_half = 3.2F;
constexpr float symbol_line = 2;
// The arrow of the button that maximizes, from the middle to the upper right
// corner of its symbol; the other one is its mirror image
constexpr float arrow_tip = 4;
constexpr float arrow_head = 3.8F;
constexpr float arrow_tail = 0.6F;
constexpr float minimize_half = 4;
constexpr float minimize_drop = 3;  // below the middle

constexpr float title_margin = 8;

// Where one takes the window to resize it: outside its edges, at its corners
// along both of them
constexpr float resize_outside = 8;
constexpr float resize_corner = 16;

constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// An arrow from the middle \a at towards the upper right, or with \a sign -1
// towards the lower left.
void draw_diagonal_arrow(gfx::Canvas& canvas, const gfx::Point& at, float sign,
                         const gfx::Color& color) {
  const auto point = [&](float along, float up) {
    return gfx::Point{at.x + (sign * along), at.y - (sign * up)};
  };
  const auto head = std::to_array<gfx::Point>(
      {point(arrow_tip, arrow_tip), point(arrow_tip - arrow_head, arrow_tip),
       point(arrow_tip, arrow_tip - arrow_head)});
  canvas.fill_convex_polygon(head, {.color = color});
  // the shaft ends inside the head
  const float inside = arrow_tip - (arrow_head / 2);
  const auto shaft = std::to_array<gfx::Point>(
      {point(arrow_tail, arrow_tail), point(inside, inside)});
  canvas.stroke_polyline(shaft, false,
                         {.color = color, .stroke_width = symbol_line});
}

}  // namespace

CosmicWindowDecorator::CosmicWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool CosmicWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool CosmicWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool CosmicWindowDecorator::is_enabled(Region button) const {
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

int CosmicWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float CosmicWindowDecorator::buttons_width() const {
  const int count = button_count();
  return count > 0 ? (static_cast<float>(count) * button_pitch) + button_margin
                   : 0;
}

float CosmicWindowDecorator::bar_width() const {
  return std::max(content_size().w, buttons_width());
}

float CosmicWindowDecorator::bottom_radius() const {
  return has_title_bar()
             ? std::max(0.0F, std::min({window_radius, content_size().h,
                                        bar_width() / 2}))
             : 0;
}

gfx::RRect CosmicWindowDecorator::content_shape() const {
  if (!has_title_bar()) {
    return WindowDecorator::content_shape();
  }
  // as wide as the title bar: the corners are the window's, also where the
  // content is narrower
  const float radius = bottom_radius();
  return {.rect = {0, 0, bar_width(), content_size().h},
          .radii = {.tl = 0, .tr = 0, .br = radius, .bl = radius}};
}

gfx::Rect CosmicWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : 0;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {0, -top, width, size.h};
}

gfx::Rect CosmicWindowDecorator::bounds() const {
  const gfx::Rect frame = frame_rect();
  if (!has_border()) {
    return frame;
  }
  // room for the larger shadow, so that the bounds stay when the focus moves
  return {frame.x0 - shadow_reach, frame.y0 - shadow_reach + shadow_drop,
          frame.x1 + shadow_reach, frame.y1 + shadow_reach + shadow_drop};
}

std::vector<gfx::Rect> CosmicWindowDecorator::footprint() const {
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

gfx::Rect CosmicWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect frame = frame_rect();
  return {frame.x0, frame.y0, frame.x1, 0};
}

gfx::Rect CosmicWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right, without a gap for a button the window does without
  float right = bar_width() - button_margin;
  for (const Region other : buttons) {
    if (other == button) {
      break;
    }
    right -= is_enabled(other) ? button_pitch : 0;
  }
  const float top = button_margin - title_bar_height;
  return {right - button_size, top, right, top + button_size};
}

gfx::Rect CosmicWindowDecorator::resize_rect() const {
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
CosmicWindowDecorator::resize_areas() const {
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

Region CosmicWindowDecorator::region_at(gfx::Point where) const {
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

void CosmicWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void CosmicWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !frame.is_finite() || frame.is_empty()) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const float above = has_title_bar() ? window_radius : 0;
  const float below = bottom_radius();
  // the window's shape, grown by the lines where that is asked for
  const auto shape = [&](float by) {
    const auto grown = [by](float radius) {
      return radius > 0 ? radius + by : 0;
    };
    return gfx::RRect{.rect = frame.inset_by_copy(-by, -by),
                      .radii = {.tl = grown(above),
                                .tr = grown(above),
                                .br = grown(below),
                                .bl = grown(below)}};
  };

  // the shadow of the window, not under its content
  const gfx::Size size = content_size();
  canvas.save();
  // but in the squares of its round corners, where the shadow shows
  for (const gfx::Rect& content :
       {gfx::Rect{0, 0, size.w, size.h - below},
        gfx::Rect{below, size.h - below, size.w - below, size.h}}) {
    if (!content.is_empty()) {
      canvas.clip_out_rect(content);
    }
  }
  const float outer = is_focus() ? edge_width + hint_width : edge_width;
  draw_shadow(
      canvas, shape(outer),
      (is_focus() ? active_shadow : inactive_shadow).for_palette(palette));
  canvas.restore();
  if (is_focus()) {
    canvas.fill_ring(shape(outer), shape(edge_width),
                     {.color = accent_of(palette)});
  }
  canvas.fill_ring(
      shape(edge_width), shape(0),
      {.color = palette.get(is_focus() ? ColorRole::window_border
                                       : ColorRole::window_inactive_border)});
  if (!has_title_bar()) {
    return;
  }

  const gfx::Rect bar = title_bar_rect();
  canvas.fill_rrect(
      {.rect = bar, .radii = {.tl = above, .tr = above, .br = 0, .bl = 0}},
      {.color = palette.get(is_focus() ? ColorRole::window_tab
                                       : ColorRole::window_inactive_tab)});
  // a title bar wider than its content: the window goes on below it
  if (bar.x1 > size.w && size.h > 0) {
    canvas.save();
    canvas.clip_rect({std::max(0.0F, size.w), 0, bar.x1, size.h});
    canvas.fill_rrect(content_shape(),
                      {.color = palette.get(ColorRole::panel_background)});
    canvas.restore();
  }
  for (const Region button : buttons) {
    draw_button(context, button);
  }
  draw_title(context);
}

void CosmicWindowDecorator::draw_button(DrawContext& context,
                                        Region button) const {
  const gfx::Rect square = button_rect(button);
  if (square.is_empty()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  if (is_pressed(button) || hover() == button) {
    const Shade& veil = is_pressed(button) ? pressed_veil : hover_veil;
    canvas.fill_rrect(capsule_of(square), {.color = veil.for_palette(palette)});
  }
  const gfx::Color color = is_focus()
                               ? accent_text(palette)
                               : palette.get(ColorRole::window_inactive_text);
  const gfx::Point middle{(square.x0 + square.x1) / 2,
                          (square.y0 + square.y1) / 2};
  switch (button) {
    case Region::close_button: {
      const gfx::Paint paint{.color = color,
                             .stroke_width = symbol_line,
                             .cap = gfx::Paint::Cap::round};
      const float half = cross_half;
      const auto falling =
          std::to_array<gfx::Point>({{middle.x - half, middle.y - half},
                                     {middle.x + half, middle.y + half}});
      const auto rising =
          std::to_array<gfx::Point>({{middle.x - half, middle.y + half},
                                     {middle.x + half, middle.y - half}});
      canvas.stroke_polyline(falling, false, paint);
      canvas.stroke_polyline(rising, false, paint);
      break;
    }
    case Region::zoom_button:
      draw_diagonal_arrow(canvas, middle, 1, color);
      draw_diagonal_arrow(canvas, middle, -1, color);
      break;
    default:
      canvas.fill_rect({middle.x - minimize_half,
                        middle.y + minimize_drop - (symbol_line / 2),
                        middle.x + minimize_half,
                        middle.y + minimize_drop + (symbol_line / 2)},
                       {.color = color});
      break;
  }
}

void CosmicWindowDecorator::draw_title(DrawContext& context) const {
  if (title().empty()) {
    return;
  }
  // in the middle of the window, but clear of the buttons
  const float left = title_margin;
  const float right = bar_width() - buttons_width() - title_margin;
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
      (-title_bar_height / 2) + ((height.ascent - height.descent) / 2);
  system.shape(shown, role)
      .draw(context.canvas, {x, baseline},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
}

}  // namespace cosmiclook::details
