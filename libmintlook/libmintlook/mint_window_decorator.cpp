// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmintlook/private/mint_window_decorator.hpp>

#include <libmintlook/private/mint_colors.hpp>
#include <libmintlook/private/mint_control_look.hpp>
#include <libmintlook/private/mint_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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

namespace mintlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/mint-look.md, "Window frame".
constexpr float title_bar_height = 32;
constexpr float window_radius = 7;
// the line around the window, outside it, over the shadow
constexpr Shade edge_line{.light = hex(0x000000, 0.23F),
                          .dark = hex(0x000000, 0.75F)};
// the first row of the title bar
constexpr Shade top_light{.light = hex(0xEEEEEE), .dark = hex(0x373737)};
constexpr Shadow active_shadow{
    .drop = 3, .blur = 18, .spread = 2, .opacity = 0.42F};
constexpr Shadow inactive_shadow{
    .drop = 2, .blur = 15, .spread = 0, .opacity = 0.26F};

// The buttons: a symbol, on a disk under the mouse; the one that closes always
// has its disk, in the accent
constexpr float button_size = 18;
constexpr float button_center = 17;
constexpr float button_middle = 16;
constexpr float button_distance = 28;
constexpr Shade hover_disk{.light = hex(0xFDFDFD), .dark = hex(0x4C4C4C)};
constexpr Shade pressed_disk{.light = hex(0x909090), .dark = hex(0x949494)};
constexpr Shade pressed_symbol{.light = hex(0x131313), .dark = hex(0xF1F1F1)};
constexpr Shade inactive_symbol{.light = hex(0xA9A9A9), .dark = hex(0x626262)};
constexpr gfx::Color close_cross = hex(0xFFFFFF);
constexpr gfx::Color close_hover = hex(0xFFFFFF, 0.1F);
constexpr gfx::Color close_pressed = hex(0x000000, 0.1F);
// Their symbols: 8 wide, in lines of 2
constexpr float symbol_half = 4;
constexpr float symbol_line = 2;
constexpr float cross_half = 3.5F;
constexpr float cross_line = 1.8F;

constexpr float title_margin = 6;

// Where one takes the window to resize it: outside its edges, at its corners
// along both of them
constexpr float resize_outside = 5;
constexpr float resize_corner = 10;

constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

}  // namespace

MintWindowDecorator::MintWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool MintWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool MintWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool MintWindowDecorator::is_enabled(Region button) const {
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

int MintWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float MintWindowDecorator::bar_width() const {
  const int count = button_count();
  const float needed =
      count == 0 ? 0
                 : (2 * button_center) +
                       (static_cast<float>(count - 1) * button_distance);
  return std::max(content_size().w, needed);
}

gfx::Rect MintWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : 0;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {0, -top, width, size.h};
}

gfx::Rect MintWindowDecorator::bounds() const {
  const gfx::Rect frame = frame_rect();
  if (!has_border()) {
    return frame;
  }
  // room for the larger shadow, so that the bounds stay when the focus moves
  const float reach = active_shadow.reach();
  return {frame.x0 - reach, frame.y0 - reach + active_shadow.drop,
          frame.x1 + reach, frame.y1 + reach + active_shadow.drop};
}

std::vector<gfx::Rect> MintWindowDecorator::footprint() const {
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

gfx::Rect MintWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect frame = frame_rect();
  return {frame.x0, frame.y0, frame.x1, 0};
}

gfx::Rect MintWindowDecorator::button_rect(Region button) const {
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

gfx::Rect MintWindowDecorator::resize_rect() const {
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
MintWindowDecorator::resize_areas() const {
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

Region MintWindowDecorator::region_at(gfx::Point where) const {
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

void MintWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void MintWindowDecorator::draw(DrawContext& context) {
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
  draw_shadow(canvas, {.rect = frame, .radii = radii},
              is_focus() ? active_shadow : inactive_shadow);
  canvas.restore();
  const float outer = radius > 0 ? radius + line_width : 0;
  canvas.fill_ring({.rect = frame.inset_by_copy(-line_width, -line_width),
                    .radii = {.tl = outer, .tr = outer, .br = 0, .bl = 0}},
                   {.rect = frame, .radii = radii},
                   {.color = edge_line.for_palette(palette)});
  if (!has_title_bar()) {
    return;
  }

  const gfx::Rect bar = title_bar_rect();
  canvas.fill_rrect(
      {.rect = bar, .radii = radii},
      {.color = palette.get(is_focus() ? ColorRole::window_tab
                                       : ColorRole::window_inactive_tab)});
  canvas.save();
  canvas.clip_rect({bar.x0, bar.y0, bar.x1, bar.y0 + line_width});
  canvas.fill_rrect({.rect = bar, .radii = radii},
                    {.color = top_light.for_palette(palette)});
  canvas.restore();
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

void MintWindowDecorator::draw_button(DrawContext& context,
                                      Region button) const {
  const gfx::Rect disk = button_rect(button);
  if (disk.is_empty()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  const bool pressed = is_pressed(button);
  const bool hovered = hover() == button;
  const float x = (disk.x0 + disk.x1) / 2;
  const float y = (disk.y0 + disk.y1) / 2;

  if (button == Region::close_button) {
    gfx::Color fill =
        is_focus() ? accent_of(palette) : inactive_symbol.for_palette(palette);
    if (pressed || hovered) {
      fill = over(pressed ? close_pressed : close_hover, fill);
    }
    canvas.fill_ellipse(disk, {.color = fill});
    draw_cross(canvas,
               {x - cross_half, y - cross_half, x + cross_half, y + cross_half},
               cross_line, close_cross);
    return;
  }

  gfx::Color color = is_focus() ? palette.get(ColorRole::window_text)
                                : inactive_symbol.for_palette(palette);
  if (pressed || hovered) {
    canvas.fill_ellipse(
        disk,
        {.color = (pressed ? pressed_disk : hover_disk).for_palette(palette)});
  }
  if (pressed) {
    color = pressed_symbol.for_palette(palette);
  }
  const gfx::Rect symbol{x - symbol_half, y - symbol_half, x + symbol_half,
                         y + symbol_half};
  if (button == Region::zoom_button) {
    canvas.fill_ring(
        {.rect = symbol, .radii = {}},
        {.rect = symbol.inset_by_copy(symbol_line, symbol_line), .radii = {}},
        {.color = color});
  } else {
    // a line below the middle
    canvas.fill_rect(
        {symbol.x0, y + symbol_line, symbol.x1, y + (2 * symbol_line)},
        {.color = color});
  }
}

void MintWindowDecorator::draw_title(DrawContext& context) const {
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
      button_middle - title_bar_height + ((height.ascent - height.descent) / 2);
  system.shape(shown, role)
      .draw(context.canvas, {x, baseline},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
}

}  // namespace mintlook::details
