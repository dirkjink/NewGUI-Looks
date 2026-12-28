// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplastiklook/private/plastik_colors.hpp>
#include <libplastiklook/private/plastik_control_look.hpp>
#include <libplastiklook/private/plastik_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

// The look Plastik's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/plastik-look.md.

namespace plastiklook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
// the page's line and the light one inside it, which lie in the bar
constexpr float page_top = 2;
// how much lower the tabs are that are not chosen
constexpr float tab_gap = 3;
// the dots of the focus, from the tab's edge
constexpr float tab_focus_inset = 4;

// --- Groups: the line, and room that NewGUI's controls do without ---
constexpr float group_inset = 3;

// --- Progress bars ---
constexpr float bar_height = 23;
constexpr float stripe_width = 10;

// --- Scroll bars ---
constexpr float scroll_bar_size = 16;
constexpr float scroll_arrow = 4;

// How dark the line inside a page's own is, below and at the right.
constexpr float page_shade = 0.807F;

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
  const TabSpace space{.bar = rect, .side = side};
  const float top = chosen ? 0 : tab_gap;
  if (!has_area(rect) || space.length() <= 2 * corner_radius ||
      space.depth() <= top + corner_radius + page_top) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  const float end = space.depth() - page_top;
  gfx::Rect box = space.rect({0, top, space.length(), end});
  const bool upright = space.upright();
  BorderFlags borders = side;
  if (near) {
    borders = borders | (upright ? Border::top : Border::left);
  }
  if (far) {
    borders = borders | (upright ? Border::bottom : Border::right);
  }
  if (chosen) {
    // its color replaces the lines of the page
    fill(canvas, space.rect({0, end, space.length(), end + line_width}),
         edge_color(theme));
    fill(canvas,
         space.rect(
             {line_width, end, space.length() - line_width, space.depth()}),
         theme.panel);
    draw_box(canvas, box, edge_color(theme), {.color = theme.panel}, borders);
    draw_inner_lines(canvas, box, lit(theme.panel),
                     times(theme.panel, page_shade), borders);
  } else {
    draw_surface(canvas, box, theme.line, button_bevel(theme), borders);
  }
  if (shows_focus(flags)) {
    draw_dotted(canvas,
                space.rect({tab_focus_inset, tab_focus_inset,
                            space.length() - tab_focus_inset,
                            space.depth() - tab_focus_inset}),
                theme.text);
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
                   const Bevel& bevel, bool disabled,
                   layout::Orientation orientation, float radius) {
  const Border side =
      orientation == layout::Orientation::vertical ? Border::left : Border::top;
  draw_surface(canvas, rect, disabled ? disabled_line(theme) : theme.line,
               bevel, ngui::look::all_borders, side, radius);
}

// The dots in the middle of a scroll bar's thumb: rows of three across the bar.
void draw_grip(gfx::Canvas& canvas, const gfx::Rect& thumb,
               const gfx::Color& color, layout::Orientation orientation) {
  constexpr float period = 4;
  constexpr float size = 2;
  constexpr float room = 5;
  constexpr float most = 5;
  constexpr std::int32_t across = 3;
  const bool upright = orientation == layout::Orientation::vertical;
  const float length = upright ? thumb.height() : thumb.width();
  const float width = upright ? thumb.width() : thumb.height();
  const float needed = (static_cast<float>(across - 1) * period) + size;
  const float rows =
      std::min(std::floor((length - (2 * room) + size) / period), most);
  if (!(rows >= 1) || width < needed + (2 * line_width)) {
    return;
  }
  const float from_along =
      std::floor((length - ((rows - 1) * period) - size) / 2);
  const float from_across = std::floor((width - needed) / 2);
  for (std::int32_t row = 0; row < static_cast<std::int32_t>(rows); row++) {
    for (std::int32_t dot = 0; dot < across; dot++) {
      const float along = from_along + (static_cast<float>(row) * period);
      const float beside = from_across + (static_cast<float>(dot) * period);
      draw_dot(canvas,
               {thumb.x0 + (upright ? beside : along),
                thumb.y0 + (upright ? along : beside)},
               color);
    }
  }
}

}  // namespace

// --- Progress bars ---
void PlastikControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         const gfx::Color& bar_color,
                                         float progress_position) const {
  constexpr float inner_shade = 0.95F;
  constexpr float stripe_shade = 0.035F;
  // a view's size is not bounded, a screen's is
  constexpr float longest = 8192;
  gfx::Rect bar = band_of(rect, scaled(bar_height, context.text),
                          layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  gfx::Canvas& canvas = context.canvas;
  draw_box(canvas, bar, theme.line, {.color = theme.base});
  draw_inner_lines(canvas, bar, times(theme.base, inner_shade), theme.base);
  gfx::Rect done{bar.x0, bar.y0, std::min(bar.x1, progress_position), bar.y1};
  if (!has_area(done)) {
    return;
  }
  const gfx::Color color = over(bar_color, theme.base);
  draw_surface(canvas, done, done_line(theme, color), done_bevel(color),
               ngui::look::all_borders, Border::top, line_width);
  if (!has_area(done)) {
    return;
  }
  // every other stripe is darker
  const float end = std::min(done.x1, done.x0 + longest);
  const auto stripes = static_cast<std::int32_t>(
      std::ceil((end - done.x0) / (2 * stripe_width)));
  for (std::int32_t i = 0; i < stripes; i++) {
    const float x = done.x0 + (static_cast<float>(i) * 2 * stripe_width);
    fill(canvas, {x, done.y0, std::min(x + stripe_width, end), done.y1},
         hex(0x000000, stripe_shade));
  }
}

// --- Tabs ---

void PlastikControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags /*flags*/,
                                        BorderFlags /*borders*/,
                                        BorderStyle /*border_style*/,
                                        Border side) const {
  if (!has_area(rect)) {
    return;
  }
  // The upper edge of the page lies in the bar: its line and the one inside.
  const Theme theme = theme_of(context.palette);
  const Border page = page_side(side);
  const bool before = page == Border::bottom || page == Border::right;
  fill(context.canvas, rect, theme.panel);
  fill(context.canvas, strip_of(rect, page, page_top), edge_color(theme));
  // the page's lines at the sides go on beside the inner one
  const gfx::Rect inner = strip_of(rect, page, page_top - line_width);
  const bool level = side == Border::top || side == Border::bottom;
  fill(context.canvas,
       inset_sides(inner, line_width,
                   level ? BorderFlags(Border::left) | Border::right
                         : BorderFlags(Border::top) | Border::bottom),
       before ? lit(theme.panel) : times(theme.panel, page_shade));
}

void PlastikControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, true, true, flags);
}

void PlastikControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t selected, std::int32_t first,
    std::int32_t /*last*/) const {
  // the line between two tabs belongs to the chosen one or to the first of them
  draw_tab(context, rect, side, false, index == first, index + 1 != selected,
           flags);
}

void PlastikControlLook::draw_tab_content_frame(DrawContext& context,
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
    draw_lines(canvas, line, edge_color(theme), borders);
    draw_inner_lines(canvas, line, lit(theme.panel),
                     times(theme.panel, page_shade), borders);
  }
  rect = inset_sides(rect, 2 * line_width, borders);
}

std::optional<gfx::Color> PlastikControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void PlastikControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     BorderStyle border_style,
                                     ControlStateFlags /*flags*/,
                                     BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, edge_color(theme_of(context.palette)),
             borders);
}

void PlastikControlLook::draw_raised_border(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags /*flags*/,
                                            BorderFlags borders) const {
  draw_lines(context.canvas, rect, edge_color(theme_of(context.palette)),
             borders);
}

void PlastikControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          BorderFlags borders) const {
  const gfx::Color line = edge_color(theme_of(context.palette));
  // widgets::GroupBox as a separator draws one side
  if (borders != ngui::look::all_borders) {
    draw_lines(context.canvas, rect, line, borders);
    return;
  }
  const gfx::Rect inner = rect.inset_by_copy(line_width, line_width);
  if (has_area(rect) && has_area(inner)) {
    context.canvas.fill_ring(
        {.rect = rect, .radii = gfx::Radii::uniform(corner_radius)},
        {.rect = inner,
         .radii = gfx::Radii::uniform(corner_radius - line_width)},
        {.color = line});
  }
  rect = rect.inset_by_copy(group_inset, group_inset);
}

void PlastikControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& base,
                                       layout::Orientation orientation,
                                       ControlStateFlags /*flags*/,
                                       BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  fill(context.canvas, rect, base);
  // a row of dots in the middle
  constexpr float most = 10;
  constexpr float step = 5;
  constexpr float size = 2;
  const Theme theme = theme_of(context.palette);
  const bool upright = orientation == layout::Orientation::horizontal;
  const float dots = std::min(
      std::floor((upright ? rect.height() : rect.width()) / step), most);
  if (std::min(rect.width(), rect.height()) < size || !(dots >= 1)) {
    return;
  }
  const float length = (step * (dots - 1)) + size;
  const gfx::Rect area =
      box_in(rect, upright ? gfx::Size{size, length} : gfx::Size{length, size});
  for (std::int32_t i = 0; i < static_cast<std::int32_t>(dots); i++) {
    const float along = step * static_cast<float>(i);
    draw_dot(context.canvas,
             {area.x0 + (upright ? 0 : along), area.y0 + (upright ? along : 0)},
             theme.panel);
  }
}

void PlastikControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags /*flags*/,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none || !has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  draw_lines(context.canvas, rect, edge_color(theme), borders);
  if (border_style != BorderStyle::plain) {
    constexpr float darker = 0.77F;
    draw_inner_lines(context.canvas, rect, times(theme.base, darker),
                     lit(theme.base), borders);
  }
}

// --- Scroll bars ---

float PlastikControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool PlastikControlLook::has_scroll_bar_arrows() const { return true; }

void PlastikControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  // with nothing to scroll the thumb takes the whole bar
  if (flags.has(ControlState::disabled)) {
    draw_bar_part(context.canvas, rect, theme, disabled_bevel(theme), true,
                  orientation, corner_radius);
    return;
  }
  // Plastik draws every other pixel in the light, which looks like the mean of
  // the two
  constexpr float half = 0.5F;
  fill(context.canvas, rect,
       over(lit(theme.panel).with_alpha(half), theme.panel));
}

void PlastikControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void PlastikControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew it
}

void PlastikControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // up to the edge of the bar, and to the line of its middle
  const gfx::Rect button = rect.inset_by_copy(-line_width, -line_width);
  const Theme theme = theme_of(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  Bevel bevel = down ? pressed_bevel(theme) : strong_bevel(theme);
  if (disabled) {
    bevel = disabled_bevel(theme);
  }
  draw_bar_part(context.canvas, button, theme, bevel, disabled, orientation,
                corner_radius);
  draw_arrow(context.canvas, button, direction,
             disabled ? disabled_color(theme) : theme.text, scroll_arrow);
}

void PlastikControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               layout::Orientation orientation,
                                               KnobStyle /*knob_style*/) const {
  if (flags.has(ControlState::disabled) || !has_area(rect)) {
    return;
  }
  // from edge to edge of the bar; neither the mouse nor holding it changes it
  const gfx::Rect thumb = across_bar(rect, orientation);
  const Theme theme = theme_of(context.palette);
  draw_bar_part(context.canvas, thumb, theme, strong_bevel(theme), false,
                orientation, line_width);
  draw_grip(context.canvas, thumb, theme.button, orientation);
}

}  // namespace plastiklook::details
