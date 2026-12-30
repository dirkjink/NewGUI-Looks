// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcosmiclook/private/cosmic_drawing.hpp>

#include <libcosmiclook/private/cosmic_colors.hpp>
#include <libcosmiclook/private/cosmic_control_look.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace cosmiclook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// The theme's font, Open Sans
constexpr float theme_font_size = 14;

// The check mark in a box of 16
constexpr float check_box_size = 16;
constexpr auto check_points =
    std::to_array<gfx::Point>({{3.9F, 8}, {6.8F, 10.8F}, {12.2F, 5.2F}});
constexpr float check_stroke = 2;

// On the accent
constexpr gfx::Color pale_text = hex(0xE1E1E1);
constexpr gfx::Color deep_text = hex(0x030303);
constexpr Shade accent_mark{.light = hex(0xFFFFFF), .dark = hex(0x000000)};
// a mark that is fainter than this takes the other variant's color
constexpr float least_contrast = 1.6F;

}  // namespace

gfx::Color on_panel(const Shade& shade, const Palette& palette) {
  return over(shade.for_palette(palette),
              palette.get(ColorRole::panel_background));
}

float scaled(float length, const text::TextSystem& text) {
  return std::round(length * text.font_size(text::FontRole::plain) /
                    theme_font_size);
}

gfx::Color accent_of(const Palette& palette) {
  return palette.get(ColorRole::status_bar);
}

gfx::Color accent_text(const Palette& palette) {
  return readable_accent(accent_of(palette), palette.is_dark());
}

gfx::Color accent_surface(const Palette& palette, ControlStateFlags flags) {
  const gfx::Color accent = accent_of(palette);
  if (flags.has(ControlState::disabled)) {
    return over(accent.with_alpha(disabled_opacity),
                palette.get(ColorRole::panel_background));
  }
  if (flags.has(ControlState::clicked)) {
    return over(pressed_veil.for_palette(palette), accent);
  }
  return flags.has(ControlState::hover)
             ? over(hover_veil.for_palette(palette), accent)
             : accent;
}

gfx::Color text_on_accent(const Palette& palette) {
  const gfx::Color accent = accent_of(palette);
  return contrast(accent, pale_text) >= contrast(accent, deep_text) ? pale_text
                                                                    : deep_text;
}

gfx::Color mark_on_accent(const Palette& palette) {
  const gfx::Color mark = accent_mark.for_palette(palette);
  if (contrast(accent_of(palette), mark) >= least_contrast) {
    return mark;
  }
  return palette.is_dark() ? accent_mark.light : accent_mark.dark;
}

gfx::RRect capsule_of(const gfx::Rect& rect) {
  const float radius =
      std::max(0.0F, std::min(rect.width(), rect.height()) / 2);
  return {.rect = rect, .radii = gfx::Radii::uniform(radius)};
}

void draw_box(gfx::Canvas& canvas, const gfx::RRect& shape,
              const gfx::Color& fill, const gfx::Color& line, float width,
              BorderFlags borders) {
  if (!has_area(shape.rect)) {
    return;
  }
  // the border's color below all of it: a ring beside the surface would leave a
  // seam
  canvas.fill_rrect(shape, {.color = line});
  const gfx::RRect inner{.rect = inset_sides(shape.rect, width, borders),
                         .radii = inner_radii(shape.radii, width)};
  if (has_area(inner.rect)) {
    canvas.fill_rrect(inner, {.color = fill});
  }
}

void draw_focus_line(gfx::Canvas& canvas, const Palette& palette,
                     const gfx::RRect& control) {
  if (!has_area(control.rect)) {
    return;
  }
  // inner_radii() with a negative inset gives the outer ones
  const auto grown = [&control](float by) {
    return gfx::RRect{.rect = control.rect.inset_by_copy(-by, -by),
                      .radii = inner_radii(control.radii, -by)};
  };
  canvas.fill_ring(grown(focus_room), grown(focus_distance),
                   {.color = accent_of(palette)});
}

void draw_arrow(gfx::Canvas& canvas, const gfx::Rect& rect,
                ArrowDirection direction, const gfx::Color& color, float half) {
  const gfx::Rect box = square_in(rect, 2 * half);
  if (!has_area(box)) {
    return;
  }
  const float x = (box.x0 + box.x1) / 2;
  const float y = (box.y0 + box.y1) / 2;
  const float wide = box.width() / 2;
  const float high = wide / 2;
  std::array<gfx::Point, 3> points{};
  switch (direction) {
    case ArrowDirection::left:
      points = {{{x + high, y - wide}, {x - high, y}, {x + high, y + wide}}};
      break;
    case ArrowDirection::right:
      points = {{{x - high, y - wide}, {x + high, y}, {x - high, y + wide}}};
      break;
    case ArrowDirection::up:
      points = {{{x - wide, y + high}, {x, y - high}, {x + wide, y + high}}};
      break;
    case ArrowDirection::down:
      points = {{{x - wide, y - high}, {x, y + high}, {x + wide, y - high}}};
      break;
    case ArrowDirection::left_up:
      points = {
          {{x - high, y + high}, {x - high, y - high}, {x + high, y - high}}};
      break;
    case ArrowDirection::right_up:
      points = {
          {{x - high, y - high}, {x + high, y - high}, {x + high, y + high}}};
      break;
    case ArrowDirection::right_down:
      points = {
          {{x + high, y - high}, {x + high, y + high}, {x - high, y + high}}};
      break;
    case ArrowDirection::left_down:
      points = {
          {{x + high, y + high}, {x - high, y + high}, {x - high, y - high}}};
      break;
  }
  canvas.fill_convex_polygon(points, {.color = color});
}

void draw_check_mark(gfx::Canvas& canvas, const gfx::Rect& box,
                     const gfx::Color& color) {
  if (!has_area(box)) {
    return;
  }
  const float unit = box.width() / check_box_size;
  std::array<gfx::Point, check_points.size()> points{};
  std::ranges::transform(
      check_points, points.begin(), [&](const gfx::Point& point) {
        return gfx::Point{box.x0 + (point.x * unit), box.y0 + (point.y * unit)};
      });
  canvas.stroke_polyline(points, false,
                         {.color = color,
                          .stroke_width = check_stroke * unit,
                          .cap = gfx::Paint::Cap::round});
}

}  // namespace cosmiclook::details
