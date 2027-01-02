// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/private/jugendstil_window_decorator.hpp>

#include <libjugendstillook/private/jugendstil_colors.hpp>
#include <libjugendstillook/private/jugendstil_drawing.hpp>
#include <libjugendstillook/private/jugendstil_fonts.hpp>

#include <liblookcommon/drawing.hpp>
#include <liblookcommon/shadow.hpp>
#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/insets.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>

namespace jugendstillook::details {
namespace text = ngui::text;
namespace {
using Region = ngui::look::WindowDecorator::Region;
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};
constexpr float edge = 5;
constexpr lookcommon::Shadow shadow{
    .drop = 3, .blur = 13, .spread = 1, .opacity = 0.28F};

void title_decoration(gfx::Canvas& canvas, gfx::Rect space, float left,
                      float right, bool active) {
  const auto y = center(space).y;
  const float room = std::min(left - space.x0, space.x1 - right);
  if (room < 26) {
    return;
  }
  if (room < 82) {
    const auto trim = active ? gold : ivory;
    diamond(canvas, {left - 14, y}, 5, 3, trim);
    diamond(canvas, {right + 14, y}, 5, 3, trim);
    return;
  }
  if (left - space.x0 >= 174 && space.width() > 350) {
    dragonfly(canvas, {space.x0 + 39, y}, active);
    space.x0 += 84;
  }
  const float height = std::min(32.0F, space.height() - 8);
  flourish(canvas,
           {.origin = {left - 25, y},
            .length = left - space.x0 - 32,
            .height = height,
            .reverse = true},
           active);
  flourish(canvas,
           {.origin = {right + 25, y},
            .length = space.x1 - right - 32,
            .height = height},
           active);
}
}  // namespace

JugendstilWindowDecorator::JugendstilWindowDecorator(
    const text::TextSystem& text)
    : lookcommon::ShadowFrame(text, {.order = buttons},
                              {.corner = 12, .outside = 4, .inside = 4}),
      bar_height_(std::max(44.0F, lookcommon::line_height(text) + 16)) {}

float JugendstilWindowDecorator::bar_width() const {
  return std::max(content_size().w, button_space() + 4);
}

gfx::Insets JugendstilWindowDecorator::edges() const {
  return {.left = edge,
          .top = has_title_bar() ? bar_height_ : edge,
          .right = edge,
          .bottom = edge};
}

gfx::Rect JugendstilWindowDecorator::bounds() const {
  const auto frame = frame_rect();
  if (!has_border()) {
    return frame;
  }
  const float reach = shadow.reach() + shadow.drop;
  return frame.inset_by_copy(-reach, -reach);
}

void JugendstilWindowDecorator::draw_title(DrawContext& context) const {
  const float w = bar_width();
  const float end = w - button_space() - 6;
  const gfx::Rect space{7, -bar_height_, end, 0};
  if (!lookcommon::has_area(space)) {
    return;
  }
  const auto& system = context.text;
  const auto font = title_font(system);
  const auto shown =
      system.truncate(title(), space.width(), text::TruncationMode::end, font);
  const float width = system.string_width(shown, font);
  const float x =
      std::max(space.x0, std::min((w - width) / 2, space.x1 - width));
  auto& canvas = context.canvas;
  canvas.save();
  canvas.clip_rect(space);
  title_decoration(canvas, space, x, x + width, is_focus());
  const auto metrics = system.height(font);
  const float baseline = (metrics.ascent - metrics.descent - bar_height_) / 2;
  const auto color = context.palette.get(
      is_focus() ? ColorRole::window_text : ColorRole::window_inactive_text);
  system.shape(shown, font).draw(canvas, {x, baseline}, {.color = color});
  canvas.restore();
}

void JugendstilWindowDecorator::draw(DrawContext& context) {
  const auto frame = frame_rect();
  if (!has_border() || !lookcommon::has_area(frame)) {
    return;
  }
  const auto& palette = context.palette;
  const auto border =
      palette.get(is_focus() ? ColorRole::window_border
                             : ColorRole::window_inactive_border);
  const auto enamel = palette.get(is_focus() ? ColorRole::window_tab
                                             : ColorRole::window_inactive_tab);
  const auto trim = is_focus() ? gold : hex(0xB7B296);
  const float radius = has_title_bar() ? 14 : 6;
  const gfx::RRect shape{
      .rect = frame, .radii = {.tl = radius, .tr = radius, .br = 6, .bl = 6}};
  auto& canvas = context.canvas;
  canvas.save();
  const auto size = content_size();
  if (size.w > 0 && size.h > 0) {
    canvas.clip_out_rect({0, 0, size.w, size.h});
  }
  auto shade = shadow;
  if (!is_focus()) {
    shade.opacity = 0.14F;
  }
  lookcommon::draw_shadow(canvas, shape, shade);
  canvas.fill_rrect(shape, {.color = enamel});
  if (has_title_bar()) {
    const auto bar = title_bar_rect();
    canvas.fill_rrect(
        {.rect = bar, .radii = {.tl = radius, .tr = radius, .br = 0, .bl = 0}},
        lookcommon::falling_paint(bar, mix(enamel, ivory, 0.07F), enamel));
    lookcommon::fill(canvas, {0, -3, bar_width(), -2}, trim);
  }
  canvas.stroke_rrect(shape, {.color = border});
  const auto line = frame.inset_by_copy(2, 2);
  if (lookcommon::has_area(line)) {
    canvas.stroke_rrect(
        {.rect = line, .radii = lookcommon::inner_radii(shape.radii, 2)},
        {.color = trim});
  }
  if (has_title_bar()) {
    if (frame.width() >= 144) {
      const auto x = center(frame).x;
      const float y = frame.y1 - 2.5F;
      jewel(canvas, {x, y}, 10, trim, enamel);
    }
    draw_title(context);
    draw_buttons(context);
  }
  canvas.restore();
}

}  // namespace jugendstillook::details
