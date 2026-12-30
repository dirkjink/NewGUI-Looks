// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsawfishlook/private/sawfish_window_decorator.hpp>

#include <libsawfishlook/private/sawfish_colors.hpp>
#include <libsawfishlook/private/sawfish_control_look.hpp>
#include <libsawfishlook/private/sawfish_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace sawfishlook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::BorderFlags;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/sawfish-look.md, "Window frame".
// The frame at the left, at the right and below: two dark lines, three rows of
// silver and a line around the content. Above it is the title bar, with the
// two lines and that around the content
constexpr float frame_width = 6;
constexpr float outer_lines = 2;
constexpr float title_height = 19;
// how far the color of the title reaches down the left side
constexpr float tail_end = 8;

// The buttons lie side by side
constexpr float button_width = 17;
constexpr float button_height = 16;
constexpr float button_right = 1;

// The parts of the title bar from the left to the right: the room before the
// title, that after it, and the arcs in which its color ends
constexpr float title_left = 5;
constexpr float title_right = 9;
constexpr float arcs_width = 12;

// The corners, which resize the window
constexpr float corner_length = 19;

// The buttons from the right end of the title bar on
constexpr std::array buttons{Region::close_button, Region::zoom_button,
                             Region::minimize_button};

// The signs of the buttons, as measured, in the disk they are on
constexpr auto close_rows = std::to_array<std::string_view>(
    {".........", ".........", "..##.##..", "..#####..", "...###...",
     "..#####..", "..##.##..", ".........", "........."});
constexpr auto minimize_rows = std::to_array<std::string_view>(
    {".........", "...###...", "...###...", "...###...", ".#######.",
     "..#####..", "...###...", "....#....", "........."});
constexpr auto zoom_rows = std::to_array<std::string_view>(
    {".........", "....#....", "...###...", "..#####..", ".#######.",
     "...###...", "...###...", "...###...", "........."});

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

gfx::Rect circle(float x, float y, float radius) {
  return {x - radius, y - radius, x + radius, y + radius};
}

// The colors of the frame around the content.
struct Edge {
  gfx::Color outer{};
  gfx::Color high{};
  gfx::Color middle{};
  gfx::Color low{};
};

Edge edge_of(const Theme& theme) {
  if (theme.dark) {
    return {.outer = hex(0x000000),
            .high = hex(0x787878),
            .middle = hex(0x515151),
            .low = hex(0x3C3C3C)};
  }
  return {.outer = hex(0x4D4D4D),
          .high = hex(0xF4F4F4),
          .middle = hex(0xDADADA),
          .low = hex(0xAEAEAE)};
}

}  // namespace

SawfishWindowDecorator::SawfishWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool SawfishWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool SawfishWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool SawfishWindowDecorator::is_enabled(Region button) const {
  if (!has_title_bar()) {
    return false;
  }
  switch (button) {
    case Region::close_button:
      return is_closable();
    case Region::minimize_button:
      return is_minimizable();
    case Region::zoom_button:
      return is_zoomable() && is_resizable();
    default:
      return false;
  }
}

int SawfishWindowDecorator::button_count() const {
  return static_cast<int>(std::ranges::count_if(
      buttons, [this](Region button) { return is_enabled(button); }));
}

float SawfishWindowDecorator::bar_width() const {
  const auto count = static_cast<float>(button_count());
  return std::max(content_size().w, (count * button_width) + button_right +
                                        title_left + title_right + arcs_width);
}

gfx::Rect SawfishWindowDecorator::frame_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float top = has_title_bar() ? title_height : frame_width;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-frame_width, -top, width + frame_width, size.h + frame_width};
}

gfx::Rect SawfishWindowDecorator::bounds() const { return frame_rect(); }

std::vector<gfx::Rect> SawfishWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = frame_rect();
  const float bottom = std::max(0.0F, content_size().h);
  return {{frame.x0, frame.y0, frame.x1, 0},
          {frame.x0, 0, 0, bottom},
          {content_size().w, 0, frame.x1, bottom},
          {frame.x0, bottom, frame.x1, frame.y1}};
}

gfx::Rect SawfishWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  return {0, outer_lines - title_height, bar_width(), 0};
}

gfx::Rect SawfishWindowDecorator::button_rect(Region button) const {
  if (!is_enabled(button)) {
    return {0, 0, 0, 0};
  }
  float right = bar_width() - button_right;
  for (const Region each : buttons) {
    if (each == button) {
      break;
    }
    right -= is_enabled(each) ? button_width : 0;
  }
  constexpr float top = outer_lines - title_height;
  return {right - button_width, top, right, top + button_height};
}

gfx::Rect SawfishWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // the right lower corner; the rest is in resize_areas()
  const gfx::Rect frame = frame_rect();
  return {frame.x1 - frame_width, frame.y1 - frame_width, frame.x1, frame.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
SawfishWindowDecorator::resize_areas() const {
  const gfx::Rect corner = resize_rect();
  if (!has_area(corner)) {
    return {};
  }
  // the sides and the bar below the content; the ends of that count for the
  // corners
  const gfx::Rect frame = frame_rect();
  const float end = std::min(corner_length, frame.width() / 2);
  return {{.rect = {frame.x0, 0, 0, corner.y0}, .region = Region::left_border},
          {.rect = {corner.x0, 0, frame.x1, corner.y0},
           .region = Region::right_border},
          {.rect = {frame.x0 + end, corner.y0, frame.x1 - end, frame.y1},
           .region = Region::bottom_border},
          {.rect = {frame.x0, corner.y0, frame.x0 + end, frame.y1},
           .region = Region::left_bottom_corner},
          {.rect = {frame.x1 - end, corner.y0, frame.x1, frame.y1},
           .region = Region::right_bottom_corner}};
}

Region SawfishWindowDecorator::region_at(gfx::Point where) const {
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
  // the rest of what resizes is in resize_areas()
  return title_bar_rect().contains(where) ? Region::title_bar : Region::none;
}

void SawfishWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void SawfishWindowDecorator::draw(DrawContext& context) {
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
  draw_edge(context);
  if (has_title_bar()) {
    draw_title_bar(context);
  }
  canvas.restore();
}

void SawfishWindowDecorator::draw_edge(DrawContext& context) const {
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const Edge edge = edge_of(theme);
  const gfx::Rect frame = frame_rect();
  fill(canvas, frame, edge.outer);
  fill(canvas, frame.inset_by_copy(1, 1), theme.line);
  // three rows of silver, which get darker to the right and downwards; at a
  // corner the darker ones lie outside at the right, inside at the left
  const auto [x0, y0, x1, y1] = frame.inset_by_copy(outer_lines, outer_lines);
  fill(canvas, {x0, y0, x1, y1}, edge.middle);
  fill(canvas, {x0, y0, x1, y0 + 1}, edge.high);
  fill(canvas, {x0, y0, x0 + 1, y1 - 1}, edge.high);
  const float below = content_size().h + line_width;
  const float beside = x1 - 3;
  fill(canvas, {x0 + 2, y0 + 2, x0 + 3, below}, edge.low);
  fill(canvas, {x0 + 3, below, beside, below + 1}, edge.high);
  fill(canvas, {beside, y0, beside + 1, below + 1}, edge.high);
  fill(canvas, {x1 - 1, y0 + 1, x1, y1}, edge.low);
  fill(canvas, {x0 + 1, y1 - 1, x1, y1}, edge.low);
  if (!has_title_bar()) {
    fill(canvas, {x0 + 3, y0 + 2, beside, y0 + 3}, edge.low);
  }
  // the line around the content
  fill(canvas, {x0 + 3, y0 + 3, beside, below}, theme.line);
}

void SawfishWindowDecorator::draw_title_bar(DrawContext& context) const {
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  const gfx::Rect bar = title_bar_rect();
  const float bottom = bar.y1 - line_width;
  const float left = outer_lines - frame_width;
  Face silver = silver_face(theme);
  Face color = is_focus()
                   ? accent_face(context.palette.get(ColorRole::window_tab))
                   : gray_face(theme);
  // the silver from side to side, above it a light line
  fill(canvas, {bar.x0, bar.y0, bar.x1 + line_width, bar.y0 + 1}, silver.high);
  silver.raised = false;
  const gfx::Rect surface{bar.x0, bar.y0 + 1, bar.x1 + line_width, bottom};
  draw_face(canvas, surface, silver);

  // the color of the title up to the arcs, and down the left side
  float room = bar.x1;
  for (const Region button : buttons) {
    if (const gfx::Rect area = button_rect(button); has_area(area)) {
      room = std::min(room, area.x0);
    }
  }
  constexpr text::FontRole role = text::FontRole::plain;
  const text::TextSystem& system = context.text;
  const float most =
      std::max(0.0F, room - bar.x0 - title_left - title_right - arcs_width);
  const std::string shown =
      system.string_width(title(), role) <= most
          ? title()
          : system.truncate(title(), most, text::TruncationMode::end, role);
  const float width =
      std::min(most, std::ceil(system.string_width(shown, role)));
  const float end = bar.x0 + title_left + width + title_right;
  color.raised = false;
  fill(canvas, {left, bar.y0, end + arcs_width, bar.y0 + 1}, color.high);
  draw_face(canvas, {left, surface.y0, end + arcs_width, bottom}, color);
  draw_tail(context, color);
  draw_shade(context);
  draw_arcs(canvas, {end, bar.y0, end + arcs_width, bottom}, silver);

  for (const Region button : buttons) {
    draw_button(context, button);
  }
  draw_title(
      context, shown,
      {bar.x0 + title_left, bar.y0, bar.x0 + title_left + width, bottom});
}

void SawfishWindowDecorator::draw_tail(DrawContext& context,
                                       const Face& color) const {
  // it goes on getting darker beside the content
  gfx::Canvas& canvas = context.canvas;
  constexpr float darkest = 0.76F;
  const float left = outer_lines - frame_width;
  const float right = -line_width;
  const float end = std::min(tail_end, content_size().h + line_width);
  const gfx::Color last = shade(color.to, darkest);
  const Face tail{.from = color.to,
                  .middle = mix(color.to, last, middle_place),
                  .to = last,
                  .raised = false};
  draw_face(canvas, {left, -line_width, right, end}, tail);
  fill(canvas,
       {left, outer_lines - title_height, left + line_width, end - line_width},
       color.high);
}

void SawfishWindowDecorator::draw_shade(DrawContext& context) const {
  // beside the title bar the darker rows at the right are darker still, most
  // at its upper end
  if (theme_of(context.palette).dark) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const float right = frame_rect().x1 - outer_lines;
  const float top = outer_lines - title_height;
  const auto column = [&](float x, const gfx::Color& from,
                          const gfx::Color& to) {
    draw_face(canvas, {x, top, x + 1, 0},
              {.from = from,
               .middle = mix(from, to, middle_place),
               .to = to,
               .raised = false});
  };
  column(right - 1, hex(0x828282), hex(0xAAAAAA));
  column(right - 2, hex(0xCFCFCF), hex(0xDADADA));
}

void SawfishWindowDecorator::draw_arcs(gfx::Canvas& canvas,
                                       const gfx::Rect& rect,
                                       const Face& silver) {
  // two bands and the end of the color, each two pixels from the next; each is
  // a parabola that is furthest to the left a little below its middle
  constexpr float bend = 0.03F;
  constexpr float furthest = 8.1F;
  constexpr float band = 2;
  constexpr float strength = 0.75F;
  const auto rows = static_cast<int>(rect.height());
  for (int row = 0; row < rows; row++) {
    const auto down = static_cast<float>(row);
    const float top = rect.y0 + down;
    const float x =
        rect.x0 + 1 + (bend * (down - furthest) * (down - furthest));
    const gfx::Color color =
        row == 0 ? silver.high
                 : color_at(silver, (down - 1) / static_cast<float>(rows - 2));
    const gfx::Color light = color.with_alpha(color.a * strength);
    fill(canvas, {x, top, x + band, top + 1}, light);
    fill(canvas, {x + (2 * band), top, x + (3 * band), top + 1}, light);
    fill(canvas, {x + (4 * band), top, rect.x1, top + 1}, color);
  }
}

void SawfishWindowDecorator::draw_button(DrawContext& context,
                                         Region button) const {
  const gfx::Rect area = button_rect(button);
  if (!has_area(area)) {
    return;
  }
  // a dark disk in a hollow: its edge is dark at the left and above and light
  // at the right and below; that of a pressed one lies lower and is wider
  constexpr float radius = 4.5F;
  gfx::Canvas& canvas = context.canvas;
  const float x = area.x0 + 8.5F;
  const float y = area.y0 + 7.5F;
  const gfx::Color light =
      theme_of(context.palette).dark ? hex(0x9A9A9A) : hex(0xEAEAEA);
  const auto disk = [&canvas](const gfx::Rect& place, const gfx::Color& color) {
    canvas.fill_ellipse(place, {.color = color});
  };
  canvas.save();
  canvas.clip_rect(area);
  // these circles come closest to the measured pixels
  if (is_pressed(button)) {
    disk(circle(x + 1.0F, y + 1.9F, 5.1F), light.with_alpha(0.5F));
    disk(circle(x - 1.0F, y - 0.7F, 5.3F), hex(0x000000, 0.28F));
  } else {
    disk(circle(x + 0.6F, y + 1.3F, 7.3F), hex(0x000000, 0.07F));
    disk(circle(x + 0.5F, y + 0.9F, 6.2F), hex(0x000000, 0.28F));
    disk(circle(x + 0.3F, y + 0.4F, 5.2F), light.with_alpha(0.8F));
  }
  disk(circle(x, y, radius), pit);
  draw_pattern(canvas, circle(x, y, radius), sign_of(button), '#',
               is_focus() ? yellow : hex(0xA8A8A8));
  canvas.restore();
}

void SawfishWindowDecorator::draw_title(DrawContext& context,
                                        const std::string& shown,
                                        const gfx::Rect& area) const {
  if (!has_area(area) || shown.empty()) {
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

}  // namespace sawfishlook::details
