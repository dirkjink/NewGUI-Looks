// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libos2warplook/private/os2_warp_colors.hpp>
#include <libos2warplook/private/os2_warp_control_look.hpp>
#include <libos2warplook/private/os2_warp_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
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

// The look OS/2 Warp's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/os2-warp-look.md.

namespace os2warplook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs: how much lower than the selected one the others are, how far the
// selected one reaches into the page, and how much narrower a tab is at its end
constexpr float tab_step = 1;
constexpr float tab_depth = 4;
constexpr float tab_slant = 6;

// --- Groups: the two lines, and a pixel, on which NewGUI lets the content
// begin ---
constexpr float group_inset = 3;

// --- Progress bars: a slider that only shows its value ---
constexpr float progress_height = 8;

// --- Scroll bars ---
constexpr float bar_width = 14;
constexpr float arrow_depth = 3;
constexpr float arrow_tip = 2;
constexpr float grip_length = 4;
constexpr std::int32_t grip_lines = 6;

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

// A tab at \a side of its page: along it from the left or from above, up to its
// end away from the page.
struct TabShape {
  gfx::Rect rect;
  Border side;

  [[nodiscard]] bool upright() const {
    return side == Border::top || side == Border::bottom;
  }
  [[nodiscard]] float length() const {
    return upright() ? rect.width() : rect.height();
  }
  [[nodiscard]] float height() const {
    return upright() ? rect.height() : rect.width();
  }
  // The point \a along the page's side and \a up from it.
  [[nodiscard]] gfx::Point at(float along, float up) const {
    switch (side) {
      case Border::top:
        return {rect.x0 + along, rect.y1 - up};
      case Border::bottom:
        return {rect.x0 + along, rect.y0 + up};
      case Border::left:
        return {rect.x1 - up, rect.y0 + along};
      case Border::right:
        return {rect.x0 + up, rect.y0 + along};
    }
    return {};
  }
};

// Draws a tab whose sides are slanted: light falls on the side it begins with,
// the other one is in the shade.
void draw_tab(gfx::Canvas& canvas, const TabShape& tab, const Shades& shades,
              const gfx::Color& color) {
  const float length = tab.length();
  const float height = tab.height();
  if (!has_area(tab.rect) || length < 2 * edge_width ||
      height < 2 * edge_width) {
    return;
  }
  const float slant = std::min(tab_slant, std::floor(length / 4));
  // the band between the slanted lines that begin \a from and end \a to away
  // from the tab's corners
  const auto band = [&](float from, float to, float top,
                        const gfx::Color& with) {
    canvas.fill_convex_polygon(
        std::to_array<gfx::Point>({tab.at(from, 0), tab.at(from + slant, top),
                                   tab.at(length - to - slant, top),
                                   tab.at(length - to, 0)}),
        {.color = with});
  };
  const bool lit = tab.side == Border::top || tab.side == Border::left;
  band(0, 0, height, shades.dark);
  band(0, edge_width, height, lit ? shades.light : shades.dark);
  band(0, edge_width, height - line_width, shades.light);
  band(line_width, edge_width, height - line_width, color);
}

}  // namespace

// --- Progress bars ---

void Os2WarpControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         const gfx::Color& bar_color,
                                         float progress_position) const {
  gfx::Rect bar =
      band_of(rect, progress_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  draw_shaft(context.canvas, bar, shades, shades.surface);
  fill(context.canvas,
       {bar.x0, bar.y0, std::min(progress_position, bar.x1), bar.y1},
       bar_color);
}

// --- Tabs ---

void Os2WarpControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags /*flags*/,
                                        BorderFlags /*borders*/,
                                        BorderStyle /*border_style*/,
                                        Border side) const {
  if (!has_area(rect)) {
    return;
  }
  // The edge of the page lies in the bar, so that the selected tab can reach
  // over it. Its sides go on in the page's frame.
  const Shades shades = panel_shades(context.palette);
  const Border page = page_side(side);
  const bool lit = side == Border::top || side == Border::left;
  const bool upright = side == Border::top || side == Border::bottom;
  gfx::Canvas& canvas = context.canvas;
  fill(canvas, rect, shades.surface);
  const gfx::Rect edge = strip_of(rect, page, tab_depth + line_width);
  fill(canvas, strip_of(edge, upright ? Border::left : Border::top, line_width),
       shades.light);
  fill(canvas,
       strip_of(edge, upright ? Border::right : Border::bottom, line_width),
       shades.dark);
  fill(canvas, strip_of(edge, side, line_width),
       lit ? shades.light : shades.dark);
}

void Os2WarpControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  if (!has_area(rect)) {
    return;
  }
  // over the edge of its page and into it
  const Shades shades = panel_shades(context.palette);
  const gfx::Color color = tab_color(index, shades.surface);
  const Border page = page_side(side);
  const TabShape tab{.rect = inset_sides(rect, tab_depth, page), .side = side};
  draw_tab(context.canvas, tab, shades, color);
  const gfx::Rect foot = strip_of(rect, page, tab_depth);
  fill(context.canvas,
       side == Border::top || side == Border::bottom
           ? foot.inset_by_copy(edge_width, 0)
           : foot.inset_by_copy(0, edge_width),
       color);
  if (shows_focus(flags)) {
    // between the slanted lines and their edge
    constexpr float focus_inset = 3;
    constexpr float along = tab_slant + edge_width;
    const bool level = side == Border::top || side == Border::bottom;
    draw_dotted(context.canvas,
                rect.inset_by_copy(level ? along : focus_inset,
                                   level ? focus_inset : along),
                context.palette.get(ColorRole::keyboard_navigation));
  }
}

void Os2WarpControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  // lower than the selected one, and it ends at the page's edge
  const Shades shades = panel_shades(context.palette);
  const gfx::Rect tab =
      inset_sides(rect, tab_depth + line_width, page_side(side));
  draw_tab(context.canvas,
           {.rect = inset_sides(tab, tab_step, side), .side = side}, shades,
           tab_color(index, shades.surface));
}

void Os2WarpControlLook::draw_tab_content_frame(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                BorderFlags borders) const {
  const Shades shades = panel_shades(context.palette);
  if (has_area(rect)) {
    // The side left open belongs to the bar, whose last row of pixels lies in
    // the rectangle: it stays.
    const gfx::Rect below =
        inset_sides(rect, line_width, ngui::look::all_borders & ~borders);
    fill(context.canvas, below, shades.surface);
    gfx::Rect edge = below;
    draw_edge(context.canvas, edge, shades, Edge::thin_raised, borders);
  }
  rect = inset_sides(rect, edge_width, borders);
}

std::optional<gfx::Color> Os2WarpControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void Os2WarpControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     BorderStyle border_style,
                                     ControlStateFlags /*flags*/,
                                     BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  // around an area its edge is sunk; one side alone separates two areas
  if (borders != ngui::look::all_borders) {
    draw_lines(context.canvas, rect, shades.dark, borders);
    return;
  }
  draw_edge(context.canvas, rect, shades, Edge::thin_sunken);
}

void Os2WarpControlLook::draw_raised_border(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags /*flags*/,
                                            BorderFlags borders) const {
  draw_edge(context.canvas, rect, panel_shades(context.palette),
            Edge::thin_raised, borders);
}

void Os2WarpControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          BorderFlags borders) const {
  const Shades shades = panel_shades(context.palette);
  // widgets::GroupBox as a separator draws one side
  if (borders != ngui::look::all_borders) {
    draw_lines(context.canvas, rect, shades.dark, borders);
    return;
  }
  gfx::Rect lines = rect;
  draw_etched(context.canvas, lines, shades);
  rect = rect.inset_by_copy(group_inset, group_inset);
}

void Os2WarpControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& base,
                                       layout::Orientation orientation,
                                       ControlStateFlags /*flags*/,
                                       BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // OS/2 has none; the lines at its sides show what one can move
  fill(context.canvas, rect, base);
  const bool upright = orientation == layout::Orientation::horizontal;
  draw_edge(context.canvas, rect, panel_shades(context.palette),
            Edge::thin_raised,
            upright ? BorderFlags(Border::left) | Border::right
                    : BorderFlags(Border::top) | Border::bottom);
}

void Os2WarpControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags /*flags*/,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // OS/2 marks the focus on the row, not on the list
  if (has_area(rect)) {
    const bool plain = border_style == BorderStyle::plain;
    draw_edge(context.canvas, rect, panel_shades(context.palette),
              plain ? Edge::thin_sunken : Edge::field, borders);
  }
}

// --- Scroll bars ---

float Os2WarpControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool Os2WarpControlLook::has_scroll_bar_arrows() const { return true; }

void Os2WarpControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // the whole bar; the buttons and the thumb are drawn over it, inside the
  // outer line
  if (has_area(rect)) {
    const Shades shades = panel_shades(context.palette);
    draw_surface(context.canvas, rect, shades, Edge::thin_sunken,
                 shades.groove);
    draw_lines(context.canvas, rect, shades.dark,
               BorderFlags(Border::left) | Border::top);
  }
}

void Os2WarpControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void Os2WarpControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the groove
}

void Os2WarpControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  const Shades shades = panel_shades(palette);
  const bool disabled = flags.has(ControlState::disabled);
  // pressed, the arrow stands a pixel further to the lower right
  const bool pressed = down && !disabled;
  const float shift = pressed ? line_width : 0;
  const gfx::Rect sign{rect.x0 + shift, rect.y0 + shift, rect.x1 + shift,
                       rect.y1 + shift};
  draw_surface(context.canvas, rect, shades,
               pressed ? Edge::pressed : Edge::raised, shades.surface);
  draw_arrow(context.canvas, sign, direction,
             disabled ? shades.disabled : palette.get(ColorRole::control_text),
             arrow_depth, arrow_tip);
}

void Os2WarpControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               layout::Orientation orientation,
                                               KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = panel_shades(context.palette);
  draw_surface(canvas, rect, shades, Edge::raised, shades.surface);
  // the lines to hold it by, each a dark one and a light one, if there is room
  const bool upright = orientation == layout::Orientation::vertical;
  constexpr float across = 2 * line_width * static_cast<float>(grip_lines);
  if ((upright ? rect.height() : rect.width()) < across) {
    return;
  }
  const gfx::Rect grip = box_in(rect, upright ? gfx::Size{grip_length, across}
                                              : gfx::Size{across, grip_length});
  for (std::int32_t i = 0; i < 2 * grip_lines; i++) {
    const auto line = static_cast<float>(i);
    fill(canvas,
         upright
             ? gfx::Rect{grip.x0, grip.y0 + line, grip.x1, grip.y0 + line + 1}
             : gfx::Rect{grip.x0 + line, grip.y0, grip.x0 + line + 1, grip.y1},
         i % 2 == 0 ? shades.darkest : shades.light);
  }
}

}  // namespace os2warplook::details
