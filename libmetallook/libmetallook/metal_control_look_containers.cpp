// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmetallook/private/metal_colors.hpp>
#include <libmetallook/private/metal_control_look.hpp>
#include <libmetallook/private/metal_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

// The look Metal's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/metal-look.md.

namespace metallook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
// the page's line, a light one, and the edge of the page
constexpr float page_edge = 2;
constexpr float page_top = (2 * line_width) + page_edge;
// what the bar leaves free above the tabs, the corner they lack
constexpr float tab_gap = 2;
constexpr float tab_corner = 6;
// the line of the focus, from the tab's edge
constexpr float tab_focus_inset = 4;

// --- Groups: the line, and room that NewGUI's controls do without ---
constexpr float group_inset = 3;

// --- Progress bars ---
constexpr float bar_height = 14;

// --- Scroll bars: with a light line at the right or below ---
constexpr float scroll_bar_size = 17;
constexpr float scroll_arrow = 4;
constexpr float grip_lines = 3;
constexpr float grip_start = 4;

// The side of a tab at which its page lies.
Border page_side(Border side) {
  switch (side) {
    case Border::top:
      return Border::bottom;
    case Border::bottom:
      return Border::top;
    case Border::left:
      return Border::right;
    case Border::right:
      return Border::left;
  }
  return Border::bottom;
}

// The part of \a rect whose distance from \a side is at most \a thickness.
gfx::Rect strip_of(const gfx::Rect& rect, Border side, float thickness) {
  switch (side) {
    case Border::top:
      return {rect.x0, rect.y0, rect.x1,
              std::min(rect.y0 + thickness, rect.y1)};
    case Border::bottom:
      return {rect.x0, std::max(rect.y1 - thickness, rect.y0), rect.x1,
              rect.y1};
    case Border::left:
      return {rect.x0, rect.y0, std::min(rect.x0 + thickness, rect.x1),
              rect.y1};
    case Border::right:
      return {std::max(rect.x1 - thickness, rect.x0), rect.y0, rect.x1,
              rect.y1};
  }
  return rect;
}

// Turns what is drawn for a tab above its page to the side of \a bar at which
// the tabs stand. `x` goes along the bar and `y` towards the page.
struct TabSpace {
  gfx::Rect bar;
  Border side;

  [[nodiscard]] bool upright() const {
    return side == Border::left || side == Border::right;
  }

  [[nodiscard]] float length() const {
    return upright() ? bar.height() : bar.width();
  }

  [[nodiscard]] float depth() const {
    return upright() ? bar.width() : bar.height();
  }

  [[nodiscard]] gfx::Point point(gfx::Point at) const {
    switch (side) {
      case Border::top:
        return {bar.x0 + at.x, bar.y0 + at.y};
      case Border::bottom:
        return {bar.x0 + at.x, bar.y1 - at.y};
      case Border::left:
        return {bar.x0 + at.y, bar.y0 + at.x};
      case Border::right:
        return {bar.x1 - at.y, bar.y0 + at.x};
    }
    return at;
  }

  [[nodiscard]] gfx::Rect rect(const gfx::Rect& of) const {
    const gfx::Point a = point({of.x0, of.y0});
    const gfx::Point b = point({of.x1, of.y1});
    return {std::min(a.x, b.x), std::min(a.y, b.y), std::max(a.x, b.x),
            std::max(a.y, b.y)};
  }
};

// A tab: a box that lacks the corner where its label begins. The chosen one
// opens into the page.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              bool chosen, ControlStateFlags flags) {
  const TabSpace space{.bar = rect, .side = side};
  if (!has_area(rect) || space.length() <= 2 * tab_corner ||
      space.depth() <= tab_gap + tab_corner + page_top) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const float end = chosen ? space.depth() : space.depth() - page_top;
  // \a inset pixels inside at the lit sides, \a right at the other
  const auto draw = [&](float inset, float right, const gfx::Color& color) {
    const float left = inset;
    const float top = tab_gap + inset;
    const float far = space.length() - right;
    // the corner's line is as thick as the others'
    const float corner = tab_corner;
    std::array points{gfx::Point{left + corner, top}, gfx::Point{far, top},
                      gfx::Point{far, end}, gfx::Point{left, end},
                      gfx::Point{left, top + corner}};
    for (gfx::Point& point : points) {
      point = space.point(point);
    }
    context.canvas.fill_convex_polygon(points, {.color = color});
  };
  draw(0, 0, chosen ? theme.frame : theme.line);
  draw(line_width, line_width, theme.light);
  draw(2 * line_width, line_width, chosen ? page_color(theme) : theme.panel);
  if (shows_focus(flags)) {
    gfx::Rect line = space.rect({tab_focus_inset, tab_gap + tab_focus_inset,
                                 space.length() - tab_focus_inset,
                                 space.depth() - page_top - line_width});
    if (has_area(line)) {
      draw_lines(context.canvas, line,
                 context.palette.get(ColorRole::keyboard_navigation));
    }
  }
}

// The box of a scroll bar without the light line outside it, for a part of the
// bar that NewGUI gave without the bar's lines at the sides.
gfx::Rect across_bar(const gfx::Rect& rect, layout::Orientation orientation) {
  return orientation == layout::Orientation::vertical
             ? gfx::Rect{rect.x0 - line_width, rect.y0, rect.x1, rect.y1}
             : gfx::Rect{rect.x0, rect.y0 - line_width, rect.x1, rect.y1};
}

// The three lines on a thumb, each with a light one beside it.
void draw_grip(gfx::Canvas& canvas, const gfx::Rect& thumb,
               layout::Orientation orientation, const Theme& theme) {
  const bool upright = orientation == layout::Orientation::vertical;
  const float from = grip_start;
  const float to = (upright ? thumb.width() : thumb.height()) - grip_start + 1;
  const float length = upright ? thumb.height() : thumb.width();
  constexpr float size = 2 * grip_lines;
  if (length < size + (2 * grip_start) || !(to > from)) {
    return;
  }
  const float start = std::floor((length - size) / 2);
  const auto draw = [&](float along, float shift, const gfx::Color& color) {
    const float a = from + shift;
    const float b = to + shift;
    fill(canvas,
         upright ? gfx::Rect{thumb.x0 + a, thumb.y0 + along, thumb.x0 + b,
                             thumb.y0 + along + line_width}
                 : gfx::Rect{thumb.x0 + along, thumb.y0 + a,
                             thumb.x0 + along + line_width, thumb.y0 + b},
         color);
  };
  for (std::int32_t i = 0; i < static_cast<std::int32_t>(grip_lines); i++) {
    const float along = start + (2 * static_cast<float>(i));
    draw(along, 0, theme.frame);
    draw(along + line_width, line_width, theme.light);
  }
}

}  // namespace

// --- Progress bars ---

void MetalControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       const gfx::Color& bar_color,
                                       float progress_position) const {
  gfx::Rect bar = band_of(rect, scaled(bar_height, context.text),
                          layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  draw_box(canvas, bar, theme.line, theme.panel);
  gfx::Rect rest = bar;
  draw_lines(canvas, rest, theme.shade, lit_borders);
  gfx::Rect done{bar.x0, bar.y0, std::min(bar.x1, progress_position), bar.y1};
  if (has_area(done)) {
    fill(canvas, done, bar_color);
    draw_lines(canvas, done, theme.frame, lit_borders);
  }
}

// --- Tabs ---

void MetalControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      ControlStateFlags /*flags*/,
                                      BorderFlags /*borders*/,
                                      BorderStyle /*border_style*/,
                                      Border side) const {
  if (!has_area(rect)) {
    return;
  }
  // The upper edge of the page lies in the bar: its line, a light one, and
  // two in the color of the chosen tab.
  const Theme theme = theme_of(context.palette);
  const Border page = page_side(side);
  fill(context.canvas, rect, theme.panel);
  fill(context.canvas, strip_of(rect, page, page_top), theme.frame);
  fill(context.canvas, strip_of(rect, page, page_top - line_width),
       theme.light);
  fill(context.canvas, strip_of(rect, page, page_edge), page_color(theme));
}

void MetalControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, flags);
}

void MetalControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false, flags);
}

void MetalControlLook::draw_tab_content_frame(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              BorderFlags borders) const {
  if (has_area(rect)) {
    // The side left open belongs to the bar, whose last row of pixels lies in
    // the rectangle: it stays.
    const Theme theme = theme_of(context.palette);
    gfx::Canvas& canvas = context.canvas;
    const gfx::Rect below =
        inset_sides(rect, line_width, ngui::look::all_borders & ~borders);
    fill(canvas, below, theme.panel);
    gfx::Rect line = below;
    draw_lines(canvas, line, theme.line, borders & far_borders);
    draw_lines(canvas, line, theme.frame, borders & lit_borders);
    // the edge is a pixel at the left and two at the other sides
    draw_lines(canvas, line, page_color(theme), borders);
    draw_lines(canvas, line, page_color(theme), borders & far_borders);
  }
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> MetalControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void MetalControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                   const gfx::Color& /*base*/,
                                   BorderStyle border_style,
                                   ControlStateFlags /*flags*/,
                                   BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, theme_of(context.palette).line, borders);
}

void MetalControlLook::draw_raised_border(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags /*flags*/,
                                          BorderFlags borders) const {
  draw_lines(context.canvas, rect, theme_of(context.palette).line, borders);
}

void MetalControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        BorderFlags borders) const {
  const gfx::Color ink = theme_of(context.palette).shade;
  // widgets::GroupBox as a separator draws one side
  if (borders != ngui::look::all_borders) {
    draw_lines(context.canvas, rect, ink, borders);
    return;
  }
  gfx::Rect line = rect;
  draw_lines(context.canvas, line, ink);
  rect = rect.inset_by_copy(group_inset, group_inset);
}

void MetalControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& base,
                                     layout::Orientation orientation,
                                     ControlStateFlags /*flags*/,
                                     BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  fill(context.canvas, rect, base);
  const Theme theme = theme_of(context.palette);
  const bool upright = orientation == layout::Orientation::horizontal;
  draw_bumps(context.canvas,
             upright ? rect.inset_by_copy(line_width, 0)
                     : rect.inset_by_copy(0, line_width),
             theme.light, theme.line);
}

void MetalControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags /*flags*/,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  if (!has_area(rect)) {
    return;
  }
  draw_lines(context.canvas, rect, theme_of(context.palette).line, borders);
  if (border_style != BorderStyle::plain) {
    rect = inset_sides(rect, line_width, borders);
  }
}

// --- Scroll bars ---

float MetalControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool MetalControlLook::has_scroll_bar_arrows() const { return true; }

void MetalControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar with its line; the buttons and the thumb are drawn over it,
  // up to that line
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  const bool upright = orientation == layout::Orientation::vertical;
  const Border near = upright ? Border::left : Border::top;
  const Border far = upright ? Border::right : Border::bottom;
  gfx::Rect trough = inset_sides(rect, line_width, far);
  fill(context.canvas, rect, disabled ? theme.panel : theme.light);
  draw_box(context.canvas, trough, disabled ? theme.shade : theme.line,
           theme.panel);
  if (!disabled) {
    draw_lines(context.canvas, trough, theme.shade, near);
  }
}

void MetalControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void MetalControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew it
}

void MetalControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // up to the outer line of the bar, but not towards its middle
  gfx::Rect button = rect.inset_by_copy(-line_width, -line_width);
  switch (direction) {
    case ArrowDirection::up:
      button.y1 = rect.y1;
      break;
    case ArrowDirection::down:
      button.y0 = rect.y0;
      break;
    case ArrowDirection::left:
      button.x1 = rect.x1;
      break;
    default:
      button.x0 = rect.x0;
      break;
  }
  // the light line at the bar's far side is not a part of it
  if (direction == ArrowDirection::up || direction == ArrowDirection::down) {
    button.x1 = rect.x1;
  } else {
    button.y1 = rect.y1;
  }
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  const bool pressed = down && !disabled;
  draw_box(context.canvas, button, disabled ? theme.shade : theme.line,
           pressed ? theme.shade : theme.panel);
  if (!disabled && !pressed && has_area(button)) {
    gfx::Rect inside = button;
    draw_lines(context.canvas, inside, theme.light, lit_borders);
  }
  const bool aside =
      direction == ArrowDirection::left || direction == ArrowDirection::right;
  // the arrow stands a pixel further from the light line
  const gfx::Rect area = aside ? button.offset_by_copy(0, line_width)
                               : button.offset_by_copy(line_width, 0);
  draw_arrow(context.canvas, area, direction,
             disabled ? theme.shade : theme.text, scroll_arrow, aside ? 2 : 1);
}

void MetalControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags flags,
                                             layout::Orientation orientation,
                                             KnobStyle /*knob_style*/) const {
  if (flags.has(ControlState::disabled) || !has_area(rect)) {
    return;
  }
  // its lines at the sides lie on those of the bar
  gfx::Rect thumb = across_bar(rect, orientation);
  const Theme theme = theme_of(context.palette);
  const bool upright = orientation == layout::Orientation::vertical;
  // the surface begins inside the light blue line
  const gfx::Rect inside = inset_sides(
      thumb.inset_by_copy(line_width, line_width), line_width, lit_borders);
  Face face = face_of(theme, upright ? inside.width() : inside.height());
  face.end =
      over(context.palette.get(ColorRole::scroll_bar_thumb), theme.panel);
  gfx::Canvas& canvas = context.canvas;
  fill(canvas, inside,
       face_paint(inside, face, upright ? Border::left : Border::top));
  draw_grip(canvas, thumb, orientation, theme);
  draw_lines(canvas, thumb, theme.frame);
  if (has_area(thumb)) {
    draw_lines(canvas, thumb, theme.shade, lit_borders);
  }
}

}  // namespace metallook::details
