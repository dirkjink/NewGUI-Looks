// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libworkbenchlook/private/workbench_colors.hpp>
#include <libworkbenchlook/private/workbench_control_look.hpp>
#include <libworkbenchlook/private/workbench_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

// The look Workbench's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/workbench-look.md.

namespace workbenchlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs: the page's edge in the bar, and a gap between the tabs and it ---
constexpr float tab_gap = 1;

// --- Groups: the two lines, and a pixel, on which NewGUI lets the content
// begin ---
constexpr float group_inset = 3;

// --- Progress bars ---
constexpr float bar_height = 14;

// --- Scroll bars ---
constexpr float scroll_bar_size = 18;
constexpr float scroll_arrow_depth = 6;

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

// A tab: a button, of which the chosen one is pressed.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              bool chosen, ControlStateFlags flags) {
  gfx::Rect tab = inset_sides(rect, ridge_width + tab_gap, page_side(side));
  if (!has_area(tab)) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  draw_surface(context.canvas, tab, shades,
               chosen ? Edge::sunken : Edge::raised,
               chosen ? shades.pressed : shades.surface);
  draw_focus(context, tab, flags);
}

}  // namespace

// --- Progress bars ---

void WorkbenchControlLook::draw_status_bar(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           const gfx::Color& bar_color,
                                           float progress_position) const {
  // sunken, as what shows a value
  gfx::Rect bar = band_of(rect, scaled(bar_height, context.text),
                          layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  draw_surface(context.canvas, bar, shades, Edge::sunken, shades.surface);
  fill(context.canvas,
       {bar.x0, bar.y0, std::min(bar.x1, progress_position), bar.y1},
       bar_color);
}

// --- Tabs ---

void WorkbenchControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags /*flags*/,
                                          BorderFlags /*borders*/,
                                          BorderStyle /*border_style*/,
                                          Border side) const {
  if (!has_area(rect)) {
    return;
  }
  // The edge of the page lies in the bar; its sides go on in the page's frame.
  const Shades shades = panel_shades(context.palette);
  fill(context.canvas, rect, shades.surface);
  gfx::Rect edge = strip_of(rect, page_side(side), ridge_width);
  draw_ridge(context.canvas, edge, shades,
             ngui::look::all_borders & ~BorderFlags(page_side(side)));
}

void WorkbenchControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, flags);
}

void WorkbenchControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false, flags);
}

void WorkbenchControlLook::draw_tab_content_frame(DrawContext& context,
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
    draw_ridge(context.canvas, edge, shades, borders);
  }
  rect = inset_sides(rect, ridge_width, borders);
}

std::optional<gfx::Color> WorkbenchControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void WorkbenchControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       BorderStyle border_style,
                                       ControlStateFlags /*flags*/,
                                       BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  // one side alone separates two areas
  if (borders != ngui::look::all_borders) {
    draw_lines(context.canvas, rect, shades.dark, borders);
    return;
  }
  draw_edge(context.canvas, rect, shades, Edge::sunken);
}

void WorkbenchControlLook::draw_raised_border(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags /*flags*/,
                                              BorderFlags borders) const {
  draw_edge(context.canvas, rect, panel_shades(context.palette), Edge::raised,
            borders);
}

void WorkbenchControlLook::draw_group_frame(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            BorderFlags borders) const {
  const Shades shades = panel_shades(context.palette);
  // widgets::GroupBox as a separator draws one side
  if (borders != ngui::look::all_borders) {
    draw_lines(context.canvas, rect, shades.dark, borders);
    return;
  }
  gfx::Rect lines = rect;
  draw_ridge(context.canvas, lines, shades);
  rect = rect.inset_by_copy(group_inset, group_inset);
}

void WorkbenchControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& base,
                                         layout::Orientation orientation,
                                         ControlStateFlags /*flags*/,
                                         BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // Workbench has none: a carved line in the middle shows what one can move
  fill(context.canvas, rect, base);
  const Shades shades = panel_shades(context.palette);
  const bool upright = orientation == layout::Orientation::horizontal;
  gfx::Rect line = band_of(rect, 2 * line_width,
                           upright ? layout::Orientation::vertical
                                   : layout::Orientation::horizontal);
  draw_lines(context.canvas, line, shades.dark,
             upright ? Border::left : Border::top);
  fill(context.canvas, line, shades.light);
}

void WorkbenchControlLook::draw_scroll_view_frame(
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
  const Shades shades = panel_shades(context.palette);
  // raised, although one looks into it
  draw_edge(context.canvas, rect, shades, Edge::raised, borders);
  if (border_style != BorderStyle::plain) {
    rect = inset_sides(rect, line_width, borders);
  }
}

// --- Scroll bars ---

float WorkbenchControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool WorkbenchControlLook::has_scroll_bar_arrows() const { return true; }

void WorkbenchControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it, inside its
  // outer line, the buttons onto that line too
  if (!has_area(rect)) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  fill(context.canvas, rect, shades.surface);
  const bool upright = orientation == layout::Orientation::vertical;
  const float side = upright ? rect.width() : rect.height();
  const float length = upright ? rect.height() : rect.width();
  if (!(length > 2 * (side + ridge_width))) {
    return;
  }
  gfx::Rect trough = upright ? rect.inset_by_copy(0, side - line_width)
                             : rect.inset_by_copy(side - line_width, 0);
  draw_trough(context.canvas, trough, shades, shades.trough);
  if (flags.has(ControlState::disabled)) {
    // everything is in view: the thumb is as long as the bar
    draw_thumb(context.canvas, trough,
               context.palette.get(ColorRole::scroll_bar_thumb));
  }
}

void WorkbenchControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void WorkbenchControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the trough
}

void WorkbenchControlLook::draw_scroll_bar_button(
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
  const Shades shades = panel_shades(context.palette);
  const bool disabled = flags.has(ControlState::disabled);
  const bool pressed = down && !disabled;
  draw_surface(context.canvas, button, shades,
               pressed ? Edge::sunken : Edge::raised,
               pressed ? shades.pressed : shades.surface);
  draw_chevron(
      context.canvas, button, direction,
      disabled ? shades.disabled : context.palette.get(ColorRole::control_mark),
      scroll_arrow_depth);
}

void WorkbenchControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation,
    KnobStyle /*knob_style*/) const {
  // with nothing to scroll draw_scroll_bar_border() drew it
  if (flags.has(ControlState::disabled) || !has_area(rect)) {
    return;
  }
  // what lies between the bar's edge and the trough stays free
  const gfx::Rect thumb = orientation == layout::Orientation::vertical
                              ? rect.inset_by_copy(line_width, ridge_width)
                              : rect.inset_by_copy(ridge_width, line_width);
  draw_thumb(context.canvas, has_area(thumb) ? thumb : rect,
             context.palette.get(ColorRole::scroll_bar_thumb));
}

}  // namespace workbenchlook::details
