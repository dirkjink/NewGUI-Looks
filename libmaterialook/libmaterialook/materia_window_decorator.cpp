// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmaterialook/private/materia_window_decorator.hpp>

#include <libmaterialook/private/materia_colors.hpp>
#include <libmaterialook/private/materia_control_look.hpp>
#include <libmaterialook/private/materia_drawing.hpp>

#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/insets.hpp>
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
#include <string>

namespace materialook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using ngui::look::Palette;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/looks/materia-look.md, "Window frame".
// Without the border around the window, which has the title bar's color and
// lies outside the frame's rectangle
constexpr float title_bar_height = 32;
constexpr float border_width = 2;
constexpr float window_radius = 6;
// what the title bar's first row has over the rest, white in both variants
constexpr Shade first_row{.light = hex(0xFFFFFF, 0.4F),
                          .dark = hex(0xFFFFFF, 0.047F)};
constexpr Shadow window_shadow{
    .drop = 0, .blur = 14, .spread = 6, .opacity = 0.18F};
constexpr Shadow inactive_shadow{
    .drop = 0, .blur = 12, .spread = 5, .opacity = 0.18F};

// The buttons: signs on a disk under the mouse. Their distance from the right
// is that from the border
constexpr float button_size = 24;
constexpr float button_center = 14;
constexpr float button_middle = 16;
constexpr float button_distance = 32;
constexpr float sign_opacity = 0.7F;
constexpr float sign_half = 4;
constexpr float sign_line = 2;
constexpr float minimize_drop = 3;
constexpr float cross_half = 4.2F;

constexpr float title_margin = 6;

// Where one takes the window to resize it: outside its edges, at its corners
// along both of them
constexpr float resize_outside = 5;
constexpr float resize_corner = 10;

constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// The sign of \a button in the middle of \a area.
void draw_button_sign(gfx::Canvas& canvas, Region button, const gfx::Rect& area,
                      const gfx::Color& color) {
  const float x = (area.x0 + area.x1) / 2;
  const float y = (area.y0 + area.y1) / 2;
  const gfx::Paint paint{.color = color};
  if (button == Region::minimize_button) {
    const float line = y + minimize_drop;
    canvas.fill_rect({x - sign_half, line - (sign_line / 2), x + sign_half,
                      line + (sign_line / 2)},
                     paint);
    return;
  }
  const gfx::Rect box{x - sign_half, y - sign_half, x + sign_half,
                      y + sign_half};
  if (button == Region::zoom_button) {
    canvas.fill_ring(
        {.rect = box, .radii = {}},
        {.rect = box.inset_by_copy(sign_line, sign_line), .radii = {}}, paint);
    return;
  }
  for (const float turn : {1.0F, -1.0F}) {
    const auto line =
        std::to_array<gfx::Point>({{x - cross_half, y - (turn * cross_half)},
                                   {x + cross_half, y + (turn * cross_half)}});
    canvas.stroke_polyline(line, false,
                           {.color = color, .stroke_width = sign_line});
  }
}

}  // namespace

MateriaWindowDecorator::MateriaWindowDecorator(const text::TextSystem& text)
    : lookcommon::ShadowFrame(
          text, {.order = buttons},
          {.corner = resize_corner, .outside = resize_outside}) {}

float MateriaWindowDecorator::bar_width() const {
  const int count = button_count();
  const float needed =
      count == 0 ? 0
                 : (2 * button_center) +
                       (static_cast<float>(count - 1) * button_distance);
  return std::max(content_size().w, needed);
}

gfx::Insets MateriaWindowDecorator::edges() const {
  const float top = has_title_bar() ? title_bar_height : 0;
  return {.left = 0, .top = top, .right = 0, .bottom = 0};
}

gfx::Rect MateriaWindowDecorator::bounds() const {
  const gfx::Rect frame = frame_rect();
  if (!has_border()) {
    return frame;
  }
  const float reach = std::ceil(window_shadow.reach()) + border_width;
  return frame.inset_by_copy(-reach, -reach);
}

gfx::Rect MateriaWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right, without gaps for the buttons the window does without
  const float x = bar_width() - button_center -
                  (static_cast<float>(place_of(button)) * button_distance);
  const float y = button_middle - title_bar_height;
  const float half = button_size / 2;
  return {x - half, y - half, x + half, y + half};
}

void MateriaWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !frame.is_finite() || frame.is_empty()) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  // the title bar and the border around the window are one surface, round above
  // and square below
  const float radius = has_title_bar() ? window_radius : 0;
  gfx::RRect outline{.rect = frame.inset_by_copy(-border_width, -border_width),
                     .radii = {.tl = radius, .tr = radius, .br = 0, .bl = 0}};
  if (has_title_bar()) {
    outline.rect.y0 = frame.y0;
  }
  const gfx::Color fill = palette.get(
      is_focus() ? ColorRole::window_tab : ColorRole::window_inactive_tab);

  // not under the window's content
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  draw_shadow(canvas, outline, is_focus() ? window_shadow : inactive_shadow);
  canvas.fill_rrect(outline, {.color = fill});
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }
  const gfx::Rect& all = outline.rect;
  canvas.save();
  canvas.clip_rect({all.x0, all.y0, all.x1, all.y0 + line_width});
  canvas.fill_rrect(outline, {.color = first_row.for_palette(palette)});
  canvas.restore();
  const gfx::Rect bar = title_bar_rect();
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

void MateriaWindowDecorator::draw_button(DrawContext& context,
                                         Region button) const {
  const gfx::Rect area = button_rect(button);
  if (area.is_empty()) {
    return;
  }
  const Palette& palette = context.palette;
  const gfx::Color bar = palette.get(
      is_focus() ? ColorRole::window_tab : ColorRole::window_inactive_tab);
  float veil = 0;
  if (is_pressed(button)) {
    veil = both(hover_opacity, wave_opacity);
  } else if (hover() == button) {
    veil = hover_opacity;
  }
  const gfx::Color ground = over(ink(palette, veil), bar);
  if (veil > 0) {
    context.canvas.fill_ellipse(area, {.color = ground});
  }
  draw_button_sign(context.canvas, button, area,
                   over(ink(palette, sign_opacity), ground));
}

void MateriaWindowDecorator::draw_title(DrawContext& context) const {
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
  const std::string shown = fitted_title(system, role, right - left);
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

}  // namespace materialook::details
