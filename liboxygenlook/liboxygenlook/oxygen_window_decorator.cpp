// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboxygenlook/private/oxygen_window_decorator.hpp>

#include <liboxygenlook/private/oxygen_colors.hpp>
#include <liboxygenlook/private/oxygen_control_look.hpp>
#include <liboxygenlook/private/oxygen_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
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
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace oxygenlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/oxygen-look.md, "Window frame".
constexpr float title_bar_height = 32;
constexpr float window_radius = 3.5F;
// The title bar: light in its middle, with a line of light above, which goes
// down its sides and vanishes at its end
struct BarColors {
  Shade side;
  Shade middle;
  Shade light;
};
constexpr BarColors bar_active{
    .side = {.light = hex(0xE1DEDD), .dark = hex(0x32302E)},
    .middle = {.light = hex(0xF8F7F7), .dark = hex(0x484442)},
    .light = {.light = hex(0xFFFFFF), .dark = hex(0x534E4C)}};
constexpr BarColors bar_inactive{
    .side = {.light = hex(0xE3DEDB), .dark = hex(0x342F2D)},
    .middle = {.light = hex(0xF8F6F6), .dark = hex(0x49433F)},
    .light = {.light = hex(0xFFFFFF), .dark = hex(0x554E4B)}};

// The buttons: round and raised, with an open arrow or a cross and the light
// below it
constexpr float button_size = 20;  // with the room for shadow and glow
constexpr float button_center = 16;
constexpr float button_middle = 16;
constexpr float button_distance = 28;
constexpr SlabShade button_slab{
    .from = {.light = hex(0xEFEEEC), .dark = hex(0x504A46)},
    .to = {.light = hex(0xC5C1BD), .dark = hex(0x3A3633)},
    .top = {.light = hex(0xF8F8F8), .dark = hex(0x554E4A)},
    .side = {.light = hex(0xF2F0EF), .dark = hex(0x504B46)},
    .bottom = {.light = hex(0xCBC8C4), .dark = hex(0x3C3835)}};
constexpr Shade close_glow{.light = hex(0xBF0303), .dark = hex(0xBF0303)};
constexpr float symbol_half = 4;
constexpr float cross_half = 3.3F;
constexpr float cross_line = 1.7F;

constexpr float title_margin = 6;

// Where one takes the window to resize it: outside its edges, at its corners
// along both of them
constexpr float resize_outside = 5;
constexpr float resize_corner = 10;

constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// The symbol of \a button in the middle of \a area.
void draw_symbol(gfx::Canvas& canvas, Region button, const gfx::Rect& area,
                 const gfx::Color& color) {
  if (button != Region::close_button) {
    draw_arrow(canvas, area,
               button == Region::zoom_button ? ngui::look::ArrowDirection::up
                                             : ngui::look::ArrowDirection::down,
               color, symbol_half);
    return;
  }
  const float x = (area.x0 + area.x1) / 2;
  const float y = (area.y0 + area.y1) / 2;
  for (const float slope : {1.0F, -1.0F}) {
    const auto line =
        std::to_array<gfx::Point>({{x - cross_half, y - (slope * cross_half)},
                                   {x + cross_half, y + (slope * cross_half)}});
    canvas.stroke_polyline(line, false,
                           {.color = color,
                            .stroke_width = cross_line,
                            .cap = gfx::Paint::Cap::round});
  }
}

// The title bar \a shape.
void draw_bar(gfx::Canvas& canvas, const gfx::RRect& shape,
              const Palette& palette, bool active) {
  const BarColors& colors = active ? bar_active : bar_inactive;
  const gfx::Rect& bar = shape.rect;
  const gfx::Color side = colors.side.for_palette(palette);
  canvas.fill_rrect(
      shape, {.gradient = gfx::LinearGradient{
                  .p0 = {bar.x0, bar.y0},
                  .p1 = {bar.x1, bar.y0},
                  .stops = {{{.offset = 0, .color = side},
                             {.offset = 0.5F,
                              .color = colors.middle.for_palette(palette)},
                             {.offset = 1, .color = side}}},
                  .count = 3}});
  const gfx::RRect inner{.rect = {bar.x0 + line_width, bar.y0 + line_width,
                                  bar.x1 - line_width, bar.y1},
                         .radii = inner_radii(shape.radii, line_width)};
  if (!has_area(inner.rect)) {
    return;
  }
  const gfx::Color light = colors.light.for_palette(palette);
  canvas.fill_ring(
      shape, inner,
      {.gradient = gfx::LinearGradient{
           .p0 = {bar.x0, bar.y0},
           .p1 = {bar.x0, bar.y1},
           .stops = {{{.offset = 0, .color = light},
                      {.offset = 0.25F, .color = light},
                      {.offset = 1, .color = light.with_alpha(0)}}},
           .count = 3}});
}

}  // namespace

OxygenWindowDecorator::OxygenWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool OxygenWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool OxygenWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool OxygenWindowDecorator::is_enabled(Region button) const {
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

int OxygenWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float OxygenWindowDecorator::bar_width() const {
  const int count = button_count();
  const float needed =
      count == 0 ? 0
                 : (2 * button_center) +
                       (static_cast<float>(count - 1) * button_distance);
  return std::max(content_size().w, needed);
}

gfx::Rect OxygenWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : 0;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {0, -top, width, size.h};
}

gfx::Rect OxygenWindowDecorator::bounds() const {
  const gfx::Rect frame = frame_rect();
  if (!has_border()) {
    return frame;
  }
  return frame.inset_by_copy(-window_shadow_reach, -window_shadow_reach);
}

std::vector<gfx::Rect> OxygenWindowDecorator::footprint() const {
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

gfx::Rect OxygenWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect frame = frame_rect();
  return {frame.x0, frame.y0, frame.x1, 0};
}

gfx::Rect OxygenWindowDecorator::button_rect(Region button) const {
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

gfx::Rect OxygenWindowDecorator::resize_rect() const {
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
OxygenWindowDecorator::resize_areas() const {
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

Region OxygenWindowDecorator::region_at(gfx::Point where) const {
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

void OxygenWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void OxygenWindowDecorator::draw(DrawContext& context) {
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
  draw_window_shadow(canvas, {.rect = frame, .radii = radii}, is_focus());
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }

  const gfx::Rect bar = title_bar_rect();
  draw_bar(canvas, {.rect = bar, .radii = radii}, palette, is_focus());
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

void OxygenWindowDecorator::draw_button(DrawContext& context,
                                        Region button) const {
  const gfx::Rect area = button_rect(button);
  if (area.is_empty()) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  gfx::Color color = palette.get(is_focus() ? ColorRole::window_text
                                            : ColorRole::window_inactive_text);
  std::optional<gfx::Color> glow;
  if (is_pressed(button) || hover() == button) {
    glow = button == Region::close_button
               ? close_glow.for_palette(palette)
               : hover_glow.of(accent_of(palette), palette);
    color = *glow;
  }
  Slab slab = button_slab.for_palette(palette);
  if (is_pressed(button)) {
    std::swap(slab.face.from, slab.face.to);
  }
  const gfx::RRect body = capsule_of(area.inset_by_copy(slab_room, slab_room));
  draw_around(context, body, glow);
  draw_slab(canvas, body, slab);
  draw_symbol(canvas, button, area.offset_by_copy(0, line_width),
              sign_light.for_palette(palette));
  draw_symbol(canvas, button, area, color);
}

void OxygenWindowDecorator::draw_title(DrawContext& context) const {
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

}  // namespace oxygenlook::details
