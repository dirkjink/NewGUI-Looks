// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboceandreamlook/private/ocean_dream_window_decorator.hpp>

#include <liboceandreamlook/private/ocean_dream_colors.hpp>
#include <liboceandreamlook/private/ocean_dream_control_look.hpp>
#include <liboceandreamlook/private/ocean_dream_drawing.hpp>

#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/insets.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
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
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace oceandreamlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::look::Border;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/looks/ocean-dream-look.md, "Window frame".
// The border at the sides and below, and above a window without a title bar: a
// line, a light one, the color of the frame, a dark line and another one next
// to the content
constexpr float frame_width = 5;
constexpr float title_height = 21;
// how much of the border resizes above
constexpr float resize_top = 3;

// The buttons: a square of 13 pixels with a shadow, a pixel apart
constexpr gfx::Size button_size{15, 15};
constexpr float box_place = 1;
constexpr float box_size = 13;
constexpr float sign_place = 3;
constexpr float sign_size = 7;
constexpr float least_title = 30;

// The title: its distance from the end of the bar and from the buttons
constexpr float title_left = 4;
constexpr float title_right = 4;

// The colors of the frame: a line and the three of the sea, then those of sand
constexpr gfx::Color outline = hex(0x2D2D2D);
struct Shades {
  gfx::Color light{};
  gfx::Color middle{};
  gfx::Color dark{};
};
constexpr Shades sea{
    .light = hex(0x7AADC9), .middle = hex(0x257EB2), .dark = hex(0x0A567F)};
constexpr Shades sand{
    .light = hex(0xEFECE1), .middle = hex(0xFAF0C9), .dark = hex(0xE0D0A1)};
constexpr Shades surf{
    .light = hex(0xB5DDDD), .middle = hex(0x1CAEC5), .dark = hex(0x2692A5)};
constexpr gfx::Color foam = hex(0xDFEBE6);

// How far a corner of the frame, which resizes in two directions, reaches along
// the edges
constexpr float corner_length = 20;

// The buttons from the right end of the title bar on
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// The signs of the buttons, as measured: '#' is white, a digit so many tenths
// of it, as their edges are soft
constexpr auto close_rows =
    std::to_array<std::string_view>({"#71.17#", "7#737#7", ".7###7.", ".3###3.",
                                     "17###71", "7#737#7", "#7...7#"});
constexpr auto zoom_rows =
    std::to_array<std::string_view>({"#######", "#66666#", "8.....7", "8.....7",
                                     "8.....7", "8.....7", "#77777#"});
constexpr auto minimize_rows =
    std::to_array<std::string_view>({".......", ".......", ".......", ".......",
                                     ".......", ".......", "7777777"});

std::span<const std::string_view> sign_of(Region button) {
  switch (button) {
    case Region::minimize_button:
      return minimize_rows;
    case Region::zoom_button:
      return zoom_rows;
    default:
      return close_rows;
  }
}

// The colors between \a from and \a to, along the way from the first to the
// second one.
template <std::size_t Count>
gfx::Paint fading(const gfx::Point& from, const gfx::Point& to,
                  const std::array<gfx::GradientStop, Count>& stops) {
  gfx::LinearGradient made{.p0 = from, .p1 = to, .stops = {}, .count = Count};
  std::ranges::copy(stops, made.stops.begin());
  return {.gradient = made};
}

// Two points of a gradient whose colors run along slanted lines: on the first
// row of \a area it goes from \a from to \a to, and each row further down
// \a slant pixels to the right.
struct Way {
  gfx::Point start{};
  gfx::Point end{};
};
Way slanted(const gfx::Rect& area, float from, float to, float slant) {
  const float part = (to - from) / (1 + (slant * slant));
  return {.start = {from, area.y0},
          .end = {from + part, area.y0 - (slant * part)}};
}

// Fills the part of \a area up to \a end with \a paint.
void wash(gfx::Canvas& canvas, const gfx::Rect& area, float end,
          const gfx::Paint& paint) {
  const gfx::Rect part{area.x0, area.y0, std::min(area.x1, end), area.y1};
  if (has_area(part)) {
    canvas.fill_rect(part, paint);
  }
}

// Where the parts of the beach are, counted from where it begins: as measured
// at the upper end of a title bar.
constexpr float shore = 68;
constexpr float beach_length = 250;

// The beach in \a area, which begins at \a origin, on a ground that is blue:
// the sea gets lighter towards the shore, where a wave breaks, and another one
// follows.
void draw_beach(gfx::Canvas& canvas, const gfx::Rect& area, float origin) {
  constexpr float shallow = 115;
  constexpr float swell = 205;
  const gfx::Color deep = sea.middle;
  wash(canvas, area, origin + beach_length,
       fading<4>({origin + shallow, area.y0}, {origin + beach_length, area.y0},
                 {{{.offset = 0, .color = hex(0x2BB2C5)},
                   {.offset = 0.25F, .color = hex(0x18ADC5)},
                   {.offset = (swell - shallow) / (beach_length - shallow),
                    .color = hex(0x1BA6C2)},
                   {.offset = 1, .color = deep}}}));
  // the wave behind
  constexpr float crest = 134;
  constexpr float width = 32;
  constexpr float crest_slant = 2.6F;
  const gfx::Color spray = hex(0xBFE2EC);
  const Way back =
      slanted(area, origin + crest, origin + crest + width, crest_slant);
  wash(canvas, area, origin + beach_length,
       fading<4>(back.start, back.end,
                 {{{.offset = 0, .color = spray.with_alpha(0)},
                   {.offset = 0.35F, .color = spray.with_alpha(0.58F)},
                   {.offset = 0.6F, .color = spray.with_alpha(0.58F)},
                   {.offset = 1, .color = spray.with_alpha(0)}}}));
  // the one that breaks
  constexpr float foam_end = 96;
  constexpr float foam_slant = 3.2F;
  const Way front =
      slanted(area, origin + shore, origin + foam_end, foam_slant);
  wash(canvas, area, origin + beach_length,
       fading<3>(front.start, front.end,
                 {{{.offset = 0, .color = foam},
                   {.offset = 0.4F, .color = foam.with_alpha(0.8F)},
                   {.offset = 1, .color = foam.with_alpha(0)}}}));
  // wet sand is darker
  constexpr float dry = 32;
  constexpr float wet = 50;
  constexpr float end = 74;
  constexpr float sand_slant = 2;
  const gfx::Color damp = hex(0xEFE1B4);
  const Way ground = slanted(area, origin, origin + end, sand_slant);
  wash(canvas, area, origin + beach_length,
       fading<4>(ground.start, ground.end,
                 {{{.offset = 0, .color = sand.middle},
                   {.offset = dry / end, .color = sand.middle},
                   {.offset = wet / end, .color = damp},
                   {.offset = 1, .color = damp.with_alpha(0)}}}));
}

}  // namespace

OceanDreamWindowDecorator::OceanDreamWindowDecorator(
    const text::TextSystem& text)
    : lookcommon::WindowFrame(
          text, {.order = buttons, .zoom_needs_resizing = true}) {}

float OceanDreamWindowDecorator::buttons_width() const {
  return button_size.w *
         static_cast<float>(std::ranges::count_if(
             buttons, [this](Region button) { return is_enabled(button); }));
}

float OceanDreamWindowDecorator::bar_width() const {
  return std::max(content_size().w, buttons_width() + least_title);
}

gfx::Insets OceanDreamWindowDecorator::edges() const {
  const float top = has_title_bar() ? title_height : frame_width;
  return {.left = frame_width,
          .top = top,
          .right = frame_width,
          .bottom = frame_width};
}

std::vector<gfx::Rect> OceanDreamWindowDecorator::footprint() const {
  return sides(content_size().w);
}

gfx::Rect OceanDreamWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the frame, which resizes, and the content
  return {0, resize_top - title_height, bar_width(), 0};
}

gfx::Rect OceanDreamWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right end on, without gaps for the ones the window does without
  const int place = place_of(button);
  const float right = bar_width() - (static_cast<float>(place) * button_size.w);
  const float top = resize_top - title_height;
  return {right - button_size.w, top, right, top + button_size.h};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
OceanDreamWindowDecorator::resize_areas() const {
  // the frame itself: strips along the edges, and corners of two arms each
  gfx::Insets grip = edges();
  grip.top = has_title_bar() ? resize_top : frame_width;
  return resize_strips(grip, corner_within(corner_length, frame_width));
}

void OceanDreamWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  const gfx::Rect title{title_left, frame.y0 + line_width,
                        bar_width() - buttons_width() - title_right, -1};
  const std::string shown = shown_title(context.text, title);
  draw_edge(canvas, context.text.string_width(shown, text::FontRole::plain));
  if (has_title_bar()) {
    for (const Region button : buttons) {
      draw_button(canvas, button);
    }
    draw_title(context, title, shown);
  }
  canvas.restore();
}

void OceanDreamWindowDecorator::draw_edge(gfx::Canvas& canvas,
                                          float title) const {
  const gfx::Rect frame = frame_rect();
  const float above = has_title_bar() ? title_height : frame_width;
  gfx::Rect inside = frame;
  draw_lines(canvas, inside, outline);
  fill(canvas, inside, sea.middle);
  // the title bar and the edge below between their lines
  const gfx::Rect bar{inside.x0, inside.y0, inside.x1, frame.y0 + above - 2};
  const gfx::Rect below{inside.x0, frame.y1 - frame_width, inside.x1,
                        inside.y1};
  fill(canvas, {below.x0, below.y0 + 1, below.x1, below.y0 + 2}, sea.light);
  fill(canvas, {below.x0, below.y1 - 1, below.x1, below.y1}, sea.dark);
  if (is_focus()) {
    canvas.save();
    canvas.clip_rect(inside);
    // the title stands on the sand: a longer one moves the shore
    constexpr float before = 24;
    draw_beach(canvas, bar, frame.x0 - before + title);
    draw_shore_below(canvas, below, title);
    canvas.restore();
  }
  // the light and the dark lines
  const gfx::Rect ring{frame.x0 + frame_width - 1, frame.y0 + above - 1,
                       frame.x1 - frame_width + 1, frame.y1 - frame_width + 1};
  fill(canvas, {inside.x1 - 1, inside.y0 + 1, inside.x1, inside.y1}, sea.dark);
  fill(canvas, {ring.x1, ring.y0 + 1, ring.x1 + 1, ring.y1 + 1}, sea.light);
  const Shades& left = is_focus() ? sand : sea;
  fill(canvas, {inside.x0, bar.y1, ring.x0, below.y0 + 1}, left.middle);
  fill(canvas, {ring.x0 - 1, ring.y0 + 1, ring.x0, below.y0}, left.dark);
  const float wide = is_focus() ? title : 0;
  draw_line_above(canvas, {inside.x0, inside.y0, inside.x1, inside.y0 + 1},
                  wide, true);
  draw_line_above(canvas, {ring.x0, ring.y0 - 1, ring.x1, ring.y0}, wide,
                  false);
  fill(canvas, {inside.x0, inside.y0, inside.x0 + 1, inside.y1}, left.light);
  inside = ring;
  draw_lines(canvas, inside, outline);
}

void OceanDreamWindowDecorator::draw_line_above(gfx::Canvas& canvas,
                                                const gfx::Rect& line,
                                                float title, bool light) const {
  fill(canvas, line, light ? sea.light : sea.dark);
  if (!is_focus()) {
    return;
  }
  // as measured: sand up to the shore, and a dark line below the waves
  constexpr float light_end = 54;
  constexpr float dark_end = 60;
  constexpr float foam_end = 112;
  constexpr float wave_end = 180;
  constexpr float sea_begin = 222;
  const float origin = frame_rect().x0 + title;
  const auto part = [&](float from, float to) {
    return gfx::Rect{std::clamp(origin + from, line.x0, line.x1), line.y0,
                     std::clamp(origin + to, line.x0, line.x1), line.y1};
  };
  if (!light) {
    if (const gfx::Rect waves = part(dark_end, sea_begin); has_area(waves)) {
      canvas.fill_rect(
          waves,
          fading<3>({origin + foam_end, line.y0}, {origin + sea_begin, line.y0},
                    {{{.offset = 0, .color = surf.dark},
                      {.offset = (wave_end - foam_end) / (sea_begin - foam_end),
                       .color = surf.dark},
                      {.offset = 1, .color = sea.dark}}}));
    }
    fill(canvas, part(dark_end, foam_end), foam);
  }
  fill(canvas,
       {line.x0, line.y0, part(0, light ? light_end : dark_end).x1, line.y1},
       light ? sand.light : sand.dark);
}

void OceanDreamWindowDecorator::draw_shore_below(gfx::Canvas& canvas,
                                                 const gfx::Rect& area,
                                                 float title) const {
  // as measured, it moves half as far as the title gets longer
  constexpr float sand_end = 30;
  constexpr float foam_end = 44;
  constexpr float sea_begin = 142;
  constexpr float sea_end = 150;
  const float origin = frame_rect().x0 + (title / 2);
  const auto x = [&](float from) {
    return std::clamp(origin + from, area.x0, area.x1);
  };
  // the row of the outer line belongs to it, the row beside the content too
  const float top = area.y0 + 1;
  const float bottom = area.y1 - 1;
  if (area.x1 - area.x0 <= 0) {
    return;
  }
  const auto rows = [&](float from, float to, const Shades& colors) {
    fill(canvas, {x(from), top, x(to), top + 1}, colors.light);
    fill(canvas, {x(from), top + 1, x(to), bottom}, colors.middle);
    fill(canvas, {x(from), bottom, x(to), area.y1}, colors.dark);
  };
  rows(sand_end, sea_begin, surf);
  fill(canvas, {x(sand_end), top + 1, x(foam_end), area.y1}, foam);
  fill(canvas, {x(sea_begin), top, x(sea_end), top + 1},
       mix(surf.light, sea.light, 0.5F));
  rows(area.x0 - origin, sand_end, sand);
}

void OceanDreamWindowDecorator::draw_button(gfx::Canvas& canvas,
                                            Region button) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  struct Look {
    gfx::Color face{};
    gfx::Color inner{};
    gfx::Color rim{};
  };
  Look look{
      .face = hex(0x257EB2), .inner = hex(0x0E5D88), .rim = hex(0xDFEAF0)};
  if (is_pressed(button)) {
    look = {
        .face = hex(0x0A567F), .inner = hex(0x0A567F), .rim = hex(0xD8E4EB)};
  } else if (hover() == button) {
    look = {
        .face = hex(0x6EAED1), .inner = hex(0x1B658D), .rim = hex(0xE4EEF3)};
  }
  const gfx::Rect box{area.x0 + box_place, area.y0 + box_place,
                      area.x0 + box_place + box_size,
                      area.y0 + box_place + box_size};
  // a light seam and a shadow, which show on the sand and the waves too
  constexpr float seam = 0.06F;
  constexpr gfx::Color shadow = hex(0x26698E);
  gfx::Rect around = box.inset_by_copy(-line_width, -line_width);
  draw_outline(canvas, around, white.with_alpha(seam),
               BorderFlags(Border::left) | Border::top);
  fill(canvas, {box.x1, box.y0 + 1, box.x1 + 1, box.y1 + 1}, shadow);
  fill(canvas, {box.x0 + 1, box.y1, box.x1, box.y1 + 1}, shadow);
  gfx::Rect inside = box;
  draw_lines(canvas, inside, look.rim);
  fill(canvas, inside, look.face);
  gfx::Rect inner = inside;
  draw_lines(canvas, inner, look.inner,
             BorderFlags(Border::left) | Border::top);
  const gfx::Rect sign{box.x0 + sign_place, box.y0 + sign_place,
                       box.x0 + sign_place + sign_size,
                       box.y0 + sign_place + sign_size};
  const std::span<const std::string_view> rows = sign_of(button);
  constexpr float dark = 0.35F;
  draw_sign(canvas, sign.offset_by_copy(1, 1), rows, black.with_alpha(dark), 1);
  draw_sign(canvas, sign, rows, white, 1);
}

std::string OceanDreamWindowDecorator::shown_title(
    const text::TextSystem& system, const gfx::Rect& area) const {
  constexpr text::FontRole role = text::FontRole::plain;
  if (!has_title_bar() || !has_area(area) || title().empty()) {
    return {};
  }
  return system.string_width(title(), role) <= area.width()
             ? title()
             : system.truncate(title(), area.width(), text::TruncationMode::end,
                               role);
}

void OceanDreamWindowDecorator::draw_title(DrawContext& context,
                                           const gfx::Rect& area,
                                           const std::string& shown) const {
  if (shown.empty()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
  const text::FontHeight height = system.height(role);
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(canvas, {area.x0, std::round(baseline)},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace oceandreamlook::details
