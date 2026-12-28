// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfusionlook/private/fusion_colors.hpp>
#include <libfusionlook/private/fusion_control_look.hpp>
#include <libfusionlook/private/fusion_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

// The look Fusion's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/fusion-look.md.

namespace fusionlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
// the page's line and the row of its color that lie in the bar
constexpr float page_top = 2;
// how much lower the tabs are that are not chosen
constexpr float tab_gap = 2;
// the sign of the focus, from the tab's edge
constexpr float tab_focus_inset = 4;

// --- Groups: the line, and room that NewGUI's controls do without ---
constexpr float group_inset = 3;

// --- Progress bars ---
constexpr float bar_height = 20;

// --- Scroll bars ---
constexpr float scroll_bar_size = 14;
constexpr float scroll_arrow = 4;
// how much of the line's color their lines and those of lists have
constexpr float bar_line = 0.65F;
constexpr float list_line = 0.8F;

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

// A tab: a box whose two outer corners are round. The chosen one is higher and
// opens into the page. \a near and \a far say whether it has a line at its
// sides: two tabs share one.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              bool chosen, bool near, bool far, ControlStateFlags flags) {
  constexpr float darker = 0.98F;
  const TabSpace space{.bar = rect, .side = side};
  const float top = chosen ? 0 : tab_gap;
  if (!has_area(rect) || space.length() <= 2 * corner_radius ||
      space.depth() <= top + corner_radius + page_top) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  gfx::Rect box =
      space.rect({0, top, space.length(),
                  chosen ? space.depth() : space.depth() - page_top});
  const bool upright = space.upright();
  BorderFlags borders = side;
  if (near) {
    borders = borders | (upright ? Border::top : Border::left);
  }
  if (far) {
    borders = borders | (upright ? Border::bottom : Border::right);
  }
  draw_box(canvas, box, theme.line,
           {.color = chosen ? theme.page : times(theme.end, darker)}, borders);
  draw_ring(canvas, box, hex(0xFFFFFF, shine_part), borders);
  if (shows_focus(flags)) {
    draw_focus_box(canvas,
                   space.rect({tab_focus_inset, tab_focus_inset,
                               space.length() - tab_focus_inset,
                               space.depth() - page_top - line_width}),
                   theme);
  }
}

// The box of a scroll bar's part that NewGUI gave without the bar's lines at
// the sides.
gfx::Rect across_bar(const gfx::Rect& rect, layout::Orientation orientation) {
  return orientation == layout::Orientation::vertical
             ? gfx::Rect{rect.x0 - line_width, rect.y0, rect.x1 + line_width,
                         rect.y1}
             : gfx::Rect{rect.x0, rect.y0 - line_width, rect.x1,
                         rect.y1 + line_width};
}

// A thumb or button of a scroll bar.
void draw_bar_part(gfx::Canvas& canvas, gfx::Rect rect, const Theme& theme,
                   bool pressed, bool hovered,
                   layout::Orientation orientation) {
  constexpr float lighter = 1.02F;
  Face face = bar_face(theme);
  if (pressed) {
    face.start = face.end;
  } else if (hovered) {
    face = {.start = times(face.start, lighter),
            .end = times(face.end, lighter)};
  }
  const Border side =
      orientation == layout::Orientation::vertical ? Border::left : Border::top;
  draw_box(canvas, rect, faint_line(theme, bar_line),
           face_paint(rect, face, side), ngui::look::all_borders, 0);
  draw_ring(canvas, rect, hex(0xFFFFFF, shine_part), ngui::look::all_borders,
            0);
}

}  // namespace

// --- Progress bars ---
void FusionControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        const gfx::Color& bar_color,
                                        float progress_position) const {
  constexpr float light = 1.18F;
  constexpr float light_end = 1.02F;
  constexpr float inner_line = 0.2F;
  constexpr float shade = 0.07F;
  gfx::Rect bar = band_of(rect, scaled(bar_height, context.text),
                          layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  gfx::Rect done{bar.x0, bar.y0, std::min(bar.x1, progress_position), bar.y1};
  draw_box(canvas, bar, theme.line, {.color = theme.base});
  fill(canvas, {bar.x0, bar.y0, bar.x1, bar.y0 + line_width},
       hex(0x000000, shade));
  if (has_area(done)) {
    const gfx::Color color = over(bar_color, theme.base);
    draw_box(canvas, done, done_line(theme, color),
             face_paint(done, {.start = times(color, light),
                               .end = times(color, light_end)}));
    draw_ring(canvas, done, hex(0xFFFFFF, inner_line));
  }
}

// --- Tabs ---

void FusionControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags /*flags*/,
                                       BorderFlags /*borders*/,
                                       BorderStyle /*border_style*/,
                                       Border side) const {
  if (!has_area(rect)) {
    return;
  }
  // The upper edge of the page lies in the bar: its line and a row of its
  // color.
  const Theme theme = theme_of(context.palette);
  const Border page = page_side(side);
  fill(context.canvas, rect, theme.panel);
  fill(context.canvas, strip_of(rect, page, page_top), theme.line);
  fill(context.canvas, strip_of(rect, page, page_top - line_width),
       over(hex(0xFFFFFF, shine_part), theme.page));
}

void FusionControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, true, true, flags);
}

void FusionControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t selected, std::int32_t first,
    std::int32_t /*last*/) const {
  // the line between two tabs belongs to the chosen one or to the first of them
  draw_tab(context, rect, side, false, index == first, index + 1 != selected,
           flags);
}

void FusionControlLook::draw_tab_content_frame(DrawContext& context,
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
    fill(canvas, below, theme.page);
    gfx::Rect line = below;
    draw_lines(canvas, line, theme.line, borders);
  }
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> FusionControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::control_background);
}

// --- Frames and separators ---

void FusionControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    BorderStyle border_style,
                                    ControlStateFlags /*flags*/,
                                    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, theme_of(context.palette).line, borders);
}

void FusionControlLook::draw_raised_border(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags borders) const {
  draw_lines(context.canvas, rect, theme_of(context.palette).line, borders);
}

void FusionControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         BorderFlags borders) const {
  constexpr float shade = 0.012F;
  constexpr float line_part = 0.09F;
  const Theme theme = theme_of(context.palette);
  const gfx::Color line = over(theme.text.with_alpha(line_part), theme.panel);
  // widgets::GroupBox as a separator draws one side
  if (borders != ngui::look::all_borders) {
    draw_lines(context.canvas, rect, line, borders);
    return;
  }
  gfx::Rect box = rect;
  draw_box(context.canvas, box, line,
           {.color = over(hex(0x000000, shade), theme.panel)});
  rect = rect.inset_by_copy(group_inset, group_inset);
}

void FusionControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& base,
                                      layout::Orientation orientation,
                                      ControlStateFlags /*flags*/,
                                      BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  fill(context.canvas, rect, base);
  // six dots in the middle, each with a darker corner
  constexpr std::int32_t dots = 6;
  constexpr float step = 3;
  constexpr float size = 2;
  constexpr float light = 0.35F;
  constexpr float darker = 0.765F;
  const Theme theme = theme_of(context.palette);
  const gfx::Color color = over(hex(0xFFFFFF, light), theme.panel);
  const bool upright = orientation == layout::Orientation::horizontal;
  const float length = (step * static_cast<float>(dots)) - 1;
  if (std::min(rect.width(), rect.height()) < size ||
      (upright ? rect.height() : rect.width()) < length) {
    return;
  }
  const gfx::Rect area =
      box_in(rect, upright ? gfx::Size{size, length} : gfx::Size{length, size});
  for (std::int32_t i = 0; i < dots; i++) {
    const float along = step * static_cast<float>(i);
    const float x = area.x0 + (upright ? 0 : along);
    const float y = area.y0 + (upright ? along : 0);
    fill(context.canvas, {x, y, x + size, y + size}, color);
    fill(context.canvas, {x, y, x + 1, y + 1}, times(color, darker));
  }
}

void FusionControlLook::draw_scroll_view_frame(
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
  draw_lines(context.canvas, rect,
             faint_line(theme_of(context.palette), list_line), borders);
  if (border_style != BorderStyle::plain) {
    rect = inset_sides(rect, line_width, borders);
  }
}

// --- Scroll bars ---

float FusionControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool FusionControlLook::has_scroll_bar_arrows() const { return true; }

void FusionControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar with its line; the buttons and the thumb are drawn over it,
  // up to that line
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  // with nothing to scroll the thumb takes the whole bar
  if (flags.has(ControlState::disabled)) {
    draw_bar_part(context.canvas, rect, theme, false, false, orientation);
    return;
  }
  constexpr float trough_part = 0.97F;
  constexpr float near_shade = 0.96F;
  constexpr float far_shade = 0.945F;
  const bool upright = orientation == layout::Orientation::vertical;
  const Border near = upright ? Border::left : Border::top;
  const Border far = upright ? Border::right : Border::bottom;
  const gfx::Color color = times(theme.end, trough_part);
  gfx::Rect trough = rect;
  fill(context.canvas, trough, color);
  draw_lines(context.canvas, trough, times(color, far_shade), far);
  draw_lines(context.canvas, trough, faint_line(theme, bar_line), near);
  draw_lines(context.canvas, trough, times(color, near_shade), near);
}

void FusionControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void FusionControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew it
}

void FusionControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // up to the outer line of the bar, and to the first line of its middle
  const gfx::Rect button = rect.inset_by_copy(-line_width, -line_width);
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  const bool pressed = down && !disabled;
  draw_bar_part(context.canvas, button, theme, pressed,
                flags.has(ControlState::hover) && !disabled, orientation);
  const gfx::Color color = disabled ? disabled_color(theme) : theme.text;
  draw_arrow(context.canvas, button, direction, color.with_alpha(arrow_part),
             scroll_arrow);
}

void FusionControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags,
                                              layout::Orientation orientation,
                                              KnobStyle /*knob_style*/) const {
  if (flags.has(ControlState::disabled) || !has_area(rect)) {
    return;
  }
  // its lines at the sides lie on those of the bar
  draw_bar_part(context.canvas, across_bar(rect, orientation),
                theme_of(context.palette), flags.has(ControlState::clicked),
                flags.has(ControlState::hover), orientation);
}

}  // namespace fusionlook::details
