// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnimbuslook/private/nimbus_window_decorator.hpp>

#include <libnimbuslook/private/nimbus_colors.hpp>
#include <libnimbuslook/private/nimbus_control_look.hpp>
#include <libnimbuslook/private/nimbus_drawing.hpp>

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
#include <cmath>
#include <cstdint>
#include <ranges>
#include <string>
#include <vector>

namespace nimbuslook::details {

namespace gfx = ngui::gfx;
namespace text = ngui::text;
using ngui::WindowLook;
using ngui::look::ColorRole;
using ngui::look::DrawContext;
using Region = ngui::look::WindowDecorator::Region;

namespace {

// All sizes and colors: docs/nimbus-look.md, "Window frame".
constexpr float frame_width = 6;
constexpr float frame_radius = 3;
// The title bar with its lines, and its buttons
constexpr float caption_height = 25;
constexpr gfx::Size button_size{18, 17};
constexpr float button_gap = 2;
constexpr float button_top = 4;
// The room beside the title
constexpr float title_room = 5;
// How far from the content outwards one can take hold of a window to resize it,
// and how far along the frame from a corner
constexpr float resize_width = 4;
constexpr float resize_corner = 16;

// from left to right
constexpr std::array buttons{Region::minimize_button, Region::zoom_button,
                             Region::close_button};

// The colors of a button, light at its upper end and in the middle darkest.
struct ButtonColors {
  Skin skin{};
  gfx::Color sign{};
};

constexpr Face face_of(std::uint32_t start, std::uint32_t second,
                       std::uint32_t third, std::uint32_t end) {
  constexpr float second_at = 0.58F;
  constexpr float third_at = 0.7F;
  return {.start = hex(start),
          .second = hex(second),
          .third = hex(third),
          .end = hex(end),
          .second_at = second_at,
          .third_at = third_at};
}

constexpr Edge edge_of(std::uint32_t start, std::uint32_t end) {
  return {.start = hex(start), .end = hex(end)};
}

// Orange minimizes, green maximizes, red closes.
Skin skin_of_button(Region button, Tone tone) {
  const auto pick = [tone](const Skin& rest, const Skin& hover,
                           const Skin& pressed) {
    if (tone == Tone::rest) {
      return rest;
    }
    return tone == Tone::hover ? hover : pressed;
  };
  if (button == Region::minimize_button) {
    return pick({.face = face_of(0xDAA46E, 0xBF6306, 0xC16406, 0xD77A1C),
                 .edge = edge_of(0x580000, 0xC1630B)},
                {.face = face_of(0xE3AA71, 0xD3771B, 0xD47A1E, 0xEA8D2F),
                 .edge = edge_of(0x6E0000, 0xBB4D0D)},
                {.face = face_of(0xC77641, 0xB44802, 0xB54900, 0xC25500),
                 .edge = edge_of(0x590000, 0xA72B00)});
  }
  if (button == Region::zoom_button) {
    return pick({.face = face_of(0xA4B06E, 0x637706, 0x647806, 0x7A8E1C),
                 .edge = edge_of(0x000F00, 0x63770B)},
                {.face = face_of(0xB7BD70, 0x8C961A, 0x8D9719, 0xA2AD2E),
                 .edge = edge_of(0x001300, 0x52680C)},
                {.face = face_of(0x778742, 0x4A6003, 0x495F02, 0x536A00),
                 .edge = edge_of(0x000000, 0x2B4400)});
  }
  return pick({.face = face_of(0xC77971, 0xA11D11, 0xA1190C, 0xB72F22),
               .edge = edge_of(0x380000, 0x9C180D)},
              {.face = face_of(0xCF7C73, 0xB73226, 0xB52D20, 0xCC4437),
               .edge = edge_of(0x460000, 0x8D0907)},
              {.face = face_of(0xAB4141, 0x920D0D, 0x8F0000, 0x9C0000),
               .edge = edge_of(0x2B0000, 0x760000)});
}

ButtonColors colors_of(const Theme& theme, Region button, Tone tone,
                       bool focus) {
  // under the mouse a button has its color in any window
  if (focus || tone != Tone::rest) {
    return {.skin = skin_of_button(button, tone), .sign = hex(0xFFFFFF)};
  }
  Skin skin{.face = face_of(0xD8DADD, 0xB9BDC4, 0xB7BBC3, 0xBDC1C9),
            .edge = edge_of(0x888D97, 0x787D87)};
  for (gfx::Color* color :
       {&skin.face.start, &skin.face.second, &skin.face.third, &skin.face.end,
        &skin.edge.start, &skin.edge.end}) {
    *color = theme.from_gray(*color);
  }
  constexpr float part = 0.7F;
  return {.skin = skin,
          .sign = theme.dark
                      ? over(theme.text.with_alpha(part), skin.face.third)
                      : hex(0x64676D)};
}

// The sign of a button in \a cell: a cross (close), a line (minimize) or a
// window (maximize).
void draw_sign(gfx::Canvas& canvas, const gfx::Rect& cell, Region button,
               const gfx::Color& color) {
  const auto draw = [&](const gfx::Rect& part, const gfx::Color& ink) {
    fill(canvas, part.offset_by_copy(cell.x0, cell.y0), ink);
  };
  if (button == Region::minimize_button) {
    draw({5, 11, 13, 13}, color);
    return;
  }
  if (button == Region::zoom_button) {
    constexpr float faint = 0.72F;
    draw({4, 4, 14, 6}, color);
    draw({4, 6, 5, 12}, color.with_alpha(faint));
    draw({13, 6, 14, 12}, color.with_alpha(faint));
    draw({4, 12, 14, 13}, color);
    return;
  }
  const auto stroke = [&](std::array<gfx::Point, 4> points) {
    for (gfx::Point& point : points) {
      point = {cell.x0 + point.x, cell.y0 + point.y};
    }
    canvas.fill_convex_polygon(points, {.color = color});
  };
  stroke({{{5, 4.6F}, {7, 4.2F}, {13, 12.4F}, {11, 12.8F}}});
  stroke({{{11, 4.2F}, {13, 4.6F}, {7, 12.8F}, {5, 12.4F}}});
}

}  // namespace

NimbusWindowDecorator::NimbusWindowDecorator(const text::TextSystem& text)
    : ngui::look::WindowDecorator(text) {}

bool NimbusWindowDecorator::has_title_bar() const {
  const WindowLook look = window_look();
  return look == WindowLook::titled || look == WindowLook::document ||
         look == WindowLook::floating;
}

bool NimbusWindowDecorator::has_border() const {
  return window_look() != WindowLook::no_border;
}

bool NimbusWindowDecorator::is_shown(Region button) const {
  if (!has_title_bar()) {
    return false;
  }
  const bool small = window_look() == WindowLook::floating;
  switch (button) {
    case Region::close_button:
      return is_closable();
    case Region::minimize_button:
      return !small && is_minimizable();
    case Region::zoom_button:
      return !small && is_zoomable();
    default:
      return false;
  }
}

float NimbusWindowDecorator::bar_width() const {
  const auto shown = std::ranges::count_if(
      buttons, [this](Region button) { return is_shown(button); });
  return std::max(content_size().w,
                  static_cast<float>(shown) * (button_size.w + button_gap));
}

float NimbusWindowDecorator::edge() const {
  return window_look() == WindowLook::bordered ? line_width : frame_width;
}

gfx::Rect NimbusWindowDecorator::box_rect() const {
  const gfx::Size size = content_size();
  if (!has_border()) {
    return {0, 0, size.w, size.h};
  }
  const float side = edge();
  const float top = has_title_bar() ? caption_height : side;
  const float width = has_title_bar() ? bar_width() : size.w;
  return {-side, -top, width + side, size.h + side};
}

gfx::Rect NimbusWindowDecorator::bounds() const {
  gfx::Rect bounds = box_rect();
  if (!has_border()) {
    return bounds;
  }
  if (is_resizable()) {
    // where one takes hold of a thin line, there is room outside it
    const float outside = std::max(0.0F, resize_width - edge());
    bounds = bounds.inset_by_copy(-outside, -outside);
  }
  return bounds;
}

std::vector<gfx::Rect> NimbusWindowDecorator::footprint() const {
  if (!has_border()) {
    return {};
  }
  // the frame around the content
  const gfx::Rect frame = box_rect();
  const float bottom = std::max(0.0F, content_size().h);
  std::vector<gfx::Rect> footprint{
      {frame.x0, frame.y0, frame.x1, 0},
      {frame.x0, 0, 0, bottom},
      {std::max(0.0F, content_size().w), 0, frame.x1, bottom},
      {frame.x0, bottom, frame.x1, frame.y1}};
  for (const ResizeArea& area : resize_areas()) {
    footprint.push_back(area.rect);
  }
  return footprint;
}

gfx::Rect NimbusWindowDecorator::title_bar_rect() const {
  if (!has_title_bar()) {
    return {0, 0, 0, 0};
  }
  // its upper rows and its ends resize the window like the frame
  return {0, button_top - caption_height, bar_width(), 0};
}

gfx::Rect NimbusWindowDecorator::bar_rect() const {
  const gfx::Rect frame = box_rect();
  return {frame.x0, frame.y0, frame.x1, 0};
}

gfx::Rect NimbusWindowDecorator::button_rect(Region button) const {
  if (!is_shown(button)) {
    return {0, 0, 0, 0};
  }
  const gfx::Rect bar = bar_rect();
  float right = bar.x1 - edge();
  // those further to the right come first
  for (const Region other : std::views::reverse(buttons)) {
    if (other == button) {
      break;
    }
    if (is_shown(other)) {
      right -= button_size.w + button_gap;
    }
  }
  const float top = bar.y0 + button_top;
  return {right - button_size.w, top, right, top + button_size.h};
}

gfx::Rect NimbusWindowDecorator::caption_rect() const {
  gfx::Rect area = bar_rect();
  for (const Region button : buttons) {
    if (is_shown(button)) {
      area.x1 = std::min(area.x1, button_rect(button).x0);
    }
  }
  return area;
}

gfx::Rect NimbusWindowDecorator::resize_rect() const {
  if (!has_border() || !is_resizable()) {
    return {0, 0, 0, 0};
  }
  // the corner of the frame; resize_areas() has what is beside it
  const gfx::Rect outside = bounds();
  const gfx::Rect frame = box_rect();
  return {frame.x1 - edge(), frame.y1 - edge(), outside.x1, outside.y1};
}

std::vector<ngui::look::WindowDecorator::ResizeArea>
NimbusWindowDecorator::resize_areas() const {
  if (!has_border() || !is_resizable()) {
    return {};
  }
  // the frame, whose ends resize by the corner
  const gfx::Rect frame = box_rect();
  const gfx::Rect outside = bounds();
  const float corner = std::max(
      0.0F, std::min({resize_corner, frame.width() / 3, frame.height() / 3}));
  const float left = frame.x0 + edge();
  const float right = frame.x1 - edge();
  const float top = frame.y0 + (has_title_bar() ? button_top : edge());
  const float bottom = frame.y1 - edge();
  const float from_x = frame.x0 + corner;
  const float to_x = frame.x1 - corner;
  const float from_y = frame.y0 + corner;
  const float to_y = frame.y1 - corner;
  return {
      {.rect = {outside.x0, from_y, left, to_y}, .region = Region::left_border},
      {.rect = {right, from_y, outside.x1, to_y},
       .region = Region::right_border},
      {.rect = {from_x, outside.y0, to_x, top}, .region = Region::top_border},
      {.rect = {from_x, bottom, to_x, outside.y1},
       .region = Region::bottom_border},
      {.rect = {outside.x0, outside.y0, from_x, top},
       .region = Region::left_top_corner},
      {.rect = {outside.x0, top, left, from_y},
       .region = Region::left_top_corner},
      {.rect = {to_x, outside.y0, outside.x1, top},
       .region = Region::right_top_corner},
      {.rect = {right, top, outside.x1, from_y},
       .region = Region::right_top_corner},
      {.rect = {outside.x0, bottom, from_x, outside.y1},
       .region = Region::left_bottom_corner},
      {.rect = {outside.x0, to_y, left, bottom},
       .region = Region::left_bottom_corner},
      {.rect = {to_x, bottom, outside.x1, outside.y1},
       .region = Region::right_bottom_corner},
      {.rect = {right, to_y, outside.x1, bottom},
       .region = Region::right_bottom_corner}};
}

Region NimbusWindowDecorator::region_at(gfx::Point where) const {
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

void NimbusWindowDecorator::state_changed(Change /*change*/) {
  // The geometry follows from the state as it is asked for.
}

void NimbusWindowDecorator::draw(DrawContext& context) {
  const gfx::Rect frame = box_rect();
  if (!has_border() || !has_area(frame)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const gfx::Size size = content_size();
  canvas.save();
  if (const gfx::Rect content{0, 0, size.w, size.h}; !content.is_empty()) {
    canvas.clip_out_rect(content);
  }
  draw_frame(context);
  canvas.restore();
  if (!has_title_bar()) {
    return;
  }
  draw_caption(context);
  for (const Region button : buttons) {
    draw_button(context, button);
  }
}

void NimbusWindowDecorator::draw_frame(DrawContext& context) const {
  const Theme theme = theme_of(context.palette);
  const bool focus = is_focus();
  const auto gray = [&](std::uint32_t active, std::uint32_t behind) {
    return theme.from_gray(hex(focus ? active : behind));
  };
  gfx::Canvas& canvas = context.canvas;
  gfx::Rect box = box_rect();
  const gfx::Color line = context.palette.get(
      focus ? ColorRole::window_border : ColorRole::window_inactive_border);
  if (edge() < frame_width) {
    draw_lines(canvas, box, line);
    return;
  }
  const auto draw_layer = [&](float radius, const gfx::Paint& paint) {
    fill_round(canvas, box, gfx::Radii::uniform(radius), paint);
    box = box.inset_by_copy(line_width, line_width);
    return has_area(box);
  };
  if (!draw_layer(frame_radius, {.color = line})) {
    return;
  }
  // a light line, lightest above and below
  const float top = box_rect().y0;
  const gfx::Rect all = box;
  const bool goes_on = draw_layer(frame_radius - line_width,
                                  {.color = gray(0xCCCFD5, 0xC0C4CB)});
  constexpr float corner = 2;
  fill(canvas, {all.x0 + corner, all.y0, all.x1 - corner, all.y0 + line_width},
       gray(0xF0F1F2, 0xAAAEB7));
  fill(canvas, {all.x0 + corner, all.y1 - line_width, all.x1 - corner, all.y1},
       gray(0xEBECEE, 0xD3D6DB));
  if (!goes_on) {
    return;
  }
  // the surface, with a gradient behind the title
  fill(canvas, box, gray(0xABB0BA, 0xC0C4CB));
  if (has_title_bar()) {
    const gfx::Rect bar{box.x0, box.y0, box.x1,
                        top + caption_height - line_width};
    fill(canvas, bar,
         face_paint(bar, {.start = gray(0xE3E5E8, 0xABAFB8),
                          .second = gray(0xC6C9D0, 0xB1B5BE),
                          .third = gray(0xB7BBC4, 0xB9BDC4),
                          .end = gray(0xABB0B9, 0xBFC3CA),
                          .second_at = 0.28F}));
  }
  // two lines around the content
  const gfx::Size size = content_size();
  const gfx::Rect content{0, 0, std::max(size.w, bar_width()), size.h};
  const float above = has_title_bar() ? 0 : line_width;
  fill(canvas,
       {content.x0 - (2 * line_width), content.y0 - (2 * above),
        content.x1 + (2 * line_width), content.y1 + (2 * line_width)},
       gray(0x959EA7, 0xCBCFD5));
  fill(canvas, content.inset_by_copy(-line_width, -line_width),
       gray(0x6C7280, 0x9EA3AD));
  // where the content is narrower than the buttons
  fill(canvas, content, theme.panel);
}

void NimbusWindowDecorator::draw_button(DrawContext& context,
                                        Region button) const {
  gfx::Rect cell = button_rect(button);
  if (!has_area(cell)) {
    return;
  }
  Tone tone = hover() == button ? Tone::hover : Tone::rest;
  if (is_pressed(button)) {
    tone = Tone::pressed;
  }
  gfx::Canvas& canvas = context.canvas;
  const ButtonColors colors =
      colors_of(theme_of(context.palette), button, tone, is_focus());
  constexpr float shadow = 0.12F;
  const gfx::Rect place = cell;
  fill_round(canvas, cell.offset_by_copy(0, line_width),
             gfx::Radii::uniform(corner_radius),
             {.color = hex(0x000000, shadow)});
  draw_surface(canvas, cell, colors.skin);
  draw_sign(canvas, place, button, colors.sign);
}

void NimbusWindowDecorator::draw_caption(DrawContext& context) const {
  const gfx::Rect area =
      caption_rect().inset_by_copy(edge() + title_room, line_width);
  if (!has_area(area) || title().empty()) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const text::TextSystem& system = context.text;
  constexpr text::FontRole role = text::FontRole::bold;
  const std::string shown =
      system.string_width(title(), role) <= area.width()
          ? title()
          : system.truncate(title(), area.width(), text::TruncationMode::end,
                            role);
  const text::FontHeight height = system.height(role);
  const float baseline =
      ((area.y0 + area.y1) / 2) + ((height.ascent - height.descent) / 2);
  // in the middle of the window, or as near to it as the buttons let it
  const float width = system.string_width(shown, role);
  const gfx::Rect bar = bar_rect();
  const float middle = std::round(((bar.x0 + bar.x1) - width) / 2);
  const float x = std::max(area.x0, std::min(middle, area.x1 - width));
  canvas.save();
  canvas.clip_rect(area);
  system.shape(shown, role)
      .draw(canvas, {x, std::round(baseline)},
            {.color = context.palette.get(
                 is_focus() ? ColorRole::window_text
                            : ColorRole::window_inactive_text)});
  canvas.restore();
}

}  // namespace nimbuslook::details
