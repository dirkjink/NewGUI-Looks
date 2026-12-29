// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbluecurvelook/private/bluecurve_window_decorator.hpp>

#include <libbluecurvelook/private/bluecurve_colors.hpp>
#include <libbluecurvelook/private/bluecurve_control_look.hpp>
#include <libbluecurvelook/private/bluecurve_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/path.hpp>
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
#include <vector>

namespace bluecurvelook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// A color whose channels are multiplied.
gfx::Color times(const gfx::Color& color, float factor) {
  return {std::min(color.r * factor, 1.0F), std::min(color.g * factor, 1.0F),
          std::min(color.b * factor, 1.0F), color.a};
}

// All sizes and colors: docs/bluecurve-look.md, "Window frame".
// The frame around the window: a black line, and the window's color inside it
constexpr float frame_width = 5;
constexpr float frame_radius = 5;
// The title bar between the black line above it and the dark one below it
constexpr float title_height = 18;
constexpr float title_bar_height = title_height + (2 * line_width);

// The buttons, this far from the upper edge of the title bar, from the window's
// line and from each other
constexpr gfx::Size button_size{16, 14};
constexpr float button_top = 2;
constexpr float button_inset = 3;
constexpr float button_gap = 2;
constexpr float button_step = button_size.w + button_gap;
constexpr float button_radius = 2.5F;

// The slanting stripes, a dark pixel and a light one in each row: how strong
// they are at the ends of the bar
constexpr float stripe_period = 5;
constexpr float dark_stripe = 0.38F;
constexpr float light_stripe = 0.29F;

// The buttons, from the right end on
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// How far a corner of the frame, which resizes in two directions, reaches along
// the edges
constexpr float corner_length = 20;

float corner_length_of(const gfx::Rect& frame) {
  return std::max(frame_width, std::min({corner_length, frame.width() / 2,
                                         frame.height() / 2}));
}

// The sign of a button in \a box: a line, a window or a cross, 7 x 7.
void draw_symbol(gfx::Canvas& canvas, const gfx::Rect& box, Region button,
                 const gfx::Color& color) {
  constexpr gfx::Point at{4, 3};
  const auto draw = [&](const gfx::Rect& part) {
    fill(canvas, part.offset_by_copy(box.x0 + at.x, box.y0 + at.y), color);
  };
  switch (button) {
    case Region::minimize_button:
      draw({0, 4, 7, 7});
      break;
    case Region::zoom_button:
      draw({0, 0, 7, 3});
      draw({0, 3, 1, 6});
      draw({6, 3, 7, 6});
      draw({0, 6, 7, 7});
      break;
    default:
      for (const gfx::Rect& part : std::to_array<gfx::Rect>({{1, 0, 2, 1},
                                                             {5, 0, 6, 1},
                                                             {0, 1, 3, 2},
                                                             {4, 1, 7, 2},
                                                             {1, 2, 6, 3},
                                                             {2, 3, 5, 4},
                                                             {1, 4, 6, 5},
                                                             {0, 5, 3, 6},
                                                             {4, 5, 7, 6},
                                                             {1, 6, 2, 7},
                                                             {5, 6, 6, 7}})) {
        draw(part);
      }
      break;
  }
}

// The stripes of the title bar in \a rect. An area larger than any screen
// lacks the rest.
void draw_stripes(gfx::Canvas& canvas, const gfx::Rect& rect) {
  constexpr float longest = 8192;
  const float height = rect.height();
  const float width = std::min(rect.width(), longest);
  gfx::Path dark;
  gfx::Path light;
  // half a pixel to the side, so that the middle of a pixel is in one stripe
  constexpr float half = 0.5F;
  const int count =
      static_cast<int>(std::ceil((width + height) / stripe_period)) + 1;
  const auto add = [&](gfx::Path& path, float x) {
    path.move_to({x, rect.y0});
    path.line_to({x + line_width, rect.y0});
    path.line_to({x + line_width - height, rect.y1});
    path.line_to({x - height, rect.y1});
    path.close();
  };
  for (int i = 0; i < count; i++) {
    const float x = rect.x0 + (static_cast<float>(i) * stripe_period) + half;
    add(dark, x);
    add(light, x + line_width);
  }
  // strongest at the ends, and nothing in the middle
  const auto fading = [&](const gfx::Color& color, float alpha) {
    const gfx::Color ends = color.with_alpha(alpha);
    return gfx::Paint{
        .gradient =
            gfx::LinearGradient{
                .p0 = {rect.x0, rect.y0},
                .p1 = {rect.x1, rect.y0},
                .stops = {{{.offset = 0, .color = ends},
                           {.offset = 0.5F, .color = color.with_alpha(0)},
                           {.offset = 1, .color = ends}}},
                .count = 3},
        .antialias = false};
  };
  canvas.fill_path(dark, fading(hex(0x000000), dark_stripe));
  canvas.fill_path(light, fading(hex(0xFFFFFF), light_stripe));
}

}  // namespace

BluecurveWindowDecorator::BluecurveWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool BluecurveWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool BluecurveWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool BluecurveWindowDecorator::is_enabled(Region button) const {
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

int BluecurveWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float BluecurveWindowDecorator::bar_width() const {
  const auto count = static_cast<float>(button_count());
  return std::max(content_size().w, count * button_step);
}

gfx::Rect BluecurveWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_bar_height : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect BluecurveWindowDecorator::bounds() const {
  // the window managers of the time drew no shadow
  return frame_rect();
}

std::vector<gfx::Rect> BluecurveWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = frame_rect();
  const float bottom = std::max(0.0F, content_size().h);
  return {{frame.x0, frame.y0, frame.x1, 0},
          {frame.x0, 0, 0, bottom},
          {frame.x1 - frame_width, 0, frame.x1, bottom},
          {frame.x0, bottom, frame.x1, frame.y1}};
}

gfx::Rect BluecurveWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // between the frame, which resizes, and the line below it
  constexpr float resize_top = 3;
  return {0, resize_top - title_bar_height, bar_width(), 0};
}

gfx::Rect BluecurveWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  // from the right, without gaps for the ones the window does without
  int place = 0;
  for (const Region other : buttons) {
    if (other == button) {
      break;
    }
    place += is_enabled(other) ? 1 : 0;
  }
  const gfx::Rect frame = frame_rect();
  const float right = frame.x1 - line_width - button_inset -
                      (static_cast<float>(place) * button_step);
  const float top = frame.y0 + line_width + button_top;
  return {right - button_size.w, top, right, top + button_size.h};
}

gfx::Rect BluecurveWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // where the two arms of the corner meet; they are in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
BluecurveWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame itself: strips along the edges, and corners of two arms each
  const gfx::Rect frame = frame_rect();
  const float corner = corner_length_of(frame);
  const float left = frame.x0 + frame_width;
  const float right = frame.x1 - frame_width;
  // the last button of a title bar reaches into the frame
  const float beside = std::max(right, frame.x1 - line_width - button_inset);
  // a title bar is lower than the frame is wide elsewhere
  const float top =
      has_title_bar() ? title_bar_rect().y0 : frame.y0 + frame_width;
  const float bottom = frame.y1 - frame_width;
  const float from_x = frame.x0 + corner;
  const float to_x = frame.x1 - corner;
  const float from_y = frame.y0 + corner;
  const float to_y = frame.y1 - corner;
  return {
      {.rect = {frame.x0, from_y, left, to_y}, .region = Region::left_border},
      {.rect = {beside, from_y, frame.x1, to_y},
       .region = Region::right_border},
      {.rect = {from_x, frame.y0, to_x, top}, .region = Region::top_border},
      {.rect = {from_x, bottom, to_x, frame.y1},
       .region = Region::bottom_border},
      {.rect = {frame.x0, frame.y0, from_x, top},
       .region = Region::left_top_corner},
      {.rect = {frame.x0, top, left, from_y},
       .region = Region::left_top_corner},
      {.rect = {to_x, frame.y0, frame.x1, top},
       .region = Region::right_top_corner},
      {.rect = {beside, top, frame.x1, from_y},
       .region = Region::right_top_corner},
      {.rect = {frame.x0, bottom, from_x, frame.y1},
       .region = Region::left_bottom_corner},
      {.rect = {frame.x0, to_y, left, bottom},
       .region = Region::left_bottom_corner},
      {.rect = {to_x, bottom, right, frame.y1},
       .region = Region::right_bottom_corner},
      {.rect = {beside, to_y, frame.x1, bottom},
       .region = Region::right_bottom_corner}};
}

Region BluecurveWindowDecorator::region_at(gfx::Point where) const {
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
  // the window's other edges are in resize_areas()
  return title_bar_rect().contains(where) ? Region::title_bar : Region::none;
}

void BluecurveWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void BluecurveWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = frame_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  const Theme theme = theme_of(context.palette);
  const gfx::Color line =
      context.palette.get(is_focus() ? ColorRole::window_border
                                     : ColorRole::window_inactive_border);
  const auto round = [](const gfx::Rect& rect, float radius) {
    return gfx::RRect{.rect = rect, .radii = gfx::Radii::uniform(radius)};
  };
  const gfx::Rect inside = frame.inset_by_copy(line_width, line_width);
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  canvas.fill_rrect(round(frame, frame_radius), {.color = line});
  if (has_area(inside)) {
    canvas.fill_rrect(round(inside, frame_radius - line_width),
                      {.color = theme.paper});
    if (has_title_bar()) {
      canvas.clip_rrect(round(inside, frame_radius - line_width));
      draw_bar(context, {inside.x0, inside.y0, inside.x1, 0});
    }
  }
  canvas.restore();
}

void BluecurveWindowDecorator::draw_bar(DrawContext& context,
                                        const gfx::Rect& bar) const {
  const Theme theme = theme_of(context.palette);
  const Caption caption = caption_of(theme, is_focus());
  gfx::Canvas& canvas = context.canvas;
  // what the buttons stand on, up to a line, gets lighter below
  gfx::Rect area = bar;
  area.x0 = std::max(bar.x0, buttons_left() - button_inset);
  fill(canvas, bar, caption.bar);
  fill(canvas, area, caption.area);
  // one color a row, from the row \a first of \a rect on
  const auto draw_rows = [&canvas](const gfx::Rect& rect, float first,
                                   const auto& tones, const auto& color_of) {
    float y = rect.y0 + first;
    for (const float tone : tones) {
      fill(canvas, gfx::Rect{rect.x0, y, rect.x1, y + line_width},
           color_of(tone));
      y += line_width;
    }
  };
  if (is_focus()) {
    gfx::Rect title = bar;
    title.x1 = area.x0;
    // a light veil over the rows, from above, and over it the stripes, which
    // leave out two rows above and one below
    constexpr std::array<float, 18> veil{
        0.53F,  0.16F,  0.123F, 0.086F, 0.048F, 0.037F, 0.021F, 0.011F, 0,
        0.011F, 0.021F, 0.053F, 0.08F,  0.123F, 0.176F, 0.214F, 0.25F,  0.25F};
    if (has_area(title)) {
      draw_rows(title, 0, veil,
                [](float alpha) { return hex(0xFFFFFF, alpha); });
      const gfx::Rect stripes{title.x0, title.y0 + 2, title.x1,
                              title.y0 + title_height - 1};
      canvas.save();
      canvas.clip_rect(stripes);
      draw_stripes(canvas, stripes);
      canvas.restore();
    }
    constexpr std::array<float, 5> lighter{1.034F, 1.07F, 1.105F, 1.14F, 1.14F};
    constexpr float first = 13;
    draw_rows(area, first, lighter,
              [&caption](float factor) { return times(caption.area, factor); });
    fill(canvas, gfx::Rect{area.x0 - line_width, area.y0, area.x0, area.y1},
         times(caption.bar, 0.6F));
  } else {
    // light above and dark below
    constexpr std::array<float, 3> upper{1.07F, 1.045F, 1.02F};
    draw_rows(bar, 0, upper,
              [&caption](float factor) { return times(caption.bar, factor); });
  }
  constexpr float black_part = 0.84F;
  fill(canvas, gfx::Rect{bar.x0, bar.y1 - line_width, bar.x1, bar.y1},
       is_focus() ? mix(caption.bar, hex(0x000000), black_part) : theme.trough);
  if (is_focus()) {
    constexpr float under_buttons = 0.69F;
    fill(canvas, gfx::Rect{area.x0, area.y1 - line_width, area.x1, area.y1},
         shade(caption.area, under_buttons));
  }
  for (const Region button : buttons) {
    draw_button(context, button_rect(button), button, is_pressed(button));
  }
  draw_title(context, {bar.x0, bar.y0, area.x0, bar.y1 - line_width});
}

float BluecurveWindowDecorator::buttons_left() const {
  float left = frame_rect().x1 - line_width;
  for (const Region region : buttons) {
    if (const gfx::Rect button = button_rect(region); has_area(button)) {
      left = std::min(left, button.x0);
    }
  }
  return left;
}

void BluecurveWindowDecorator::draw_button(DrawContext& context, gfx::Rect area,
                                           Region button, bool pressed) const {
  if (!has_area(area)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Caption caption = caption_of(theme_of(context.palette), is_focus());
  // as much darker as the measured one
  const float light = pressed ? 0.89F : 1;
  canvas.fill_rrect({.rect = area, .radii = gfx::Radii::uniform(button_radius)},
                    {.color = caption.outline});
  gfx::Rect face = area.inset_by_copy(line_width, line_width);
  canvas.fill_rrect(
      {.rect = face, .radii = gfx::Radii::uniform(button_radius - line_width)},
      gradient(face, times(caption.top, light), times(caption.bottom, light)));
  canvas.save();
  canvas.clip_rrect(
      {.rect = face, .radii = gfx::Radii::uniform(button_radius - line_width)});
  draw_edges(canvas, face, times(caption.light, light),
             times(caption.edge, light));
  canvas.restore();
  draw_symbol(canvas, area, button, caption.sign);
}

void BluecurveWindowDecorator::draw_title(DrawContext& context,
                                          const gfx::Rect& bar) const {
  // a title near the line before the buttons could not be told from it
  constexpr float room = 6;
  const gfx::Rect area = bar.inset_by_copy(room, 0);
  if (!has_area(area) || title().empty()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::plain;
  const std::string shown =
      system.string_width(title(), role) <= area.width()
          ? title()
          : system.truncate(title(), area.width(), text::TruncationMode::end,
                            role);
  const text::FontHeight height = system.height(role);
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  // in the middle
  const float left = std::max(
      area.x0, (area.x0 + area.x1 - system.string_width(shown, role)) / 2);
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(canvas, {std::round(left), std::round(baseline)},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace bluecurvelook::details
