// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libopenlooklook/private/open_look_colors.hpp>
#include <libopenlooklook/private/open_look_control_look.hpp>
#include <libopenlooklook/private/open_look_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cstdint>
#include <optional>

// The look OPEN LOOK's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/open-look-look.md.

namespace openlooklook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs: the page's edge in the bar, and a gap between the tabs and it ---
constexpr float tab_gap = 3;

// --- Groups: the two lines, and a pixel, on which NewGUI lets the content
// begin ---
constexpr float group_inset = 3;

// --- Progress bars: a gauge ---
constexpr float gauge_height = 11;
constexpr float gauge_inset = 3;

// --- Scroll bars ---
constexpr float bar_width = 14;
constexpr float cable_width = 3;
constexpr float arrow_depth = 4;
constexpr float arrow_tip = 2;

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

// A tab: one of the choices of OPEN LOOK, which stand edge to edge. The chosen
// one is pressed.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              bool chosen, ControlStateFlags flags) {
  gfx::Rect tab = inset_sides(rect, edge_width + tab_gap, page_side(side));
  if (!has_area(tab)) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  const gfx::Rect outside = tab;
  draw_surface(context.canvas, tab, shades,
               chosen ? Edge::sunken : Edge::raised,
               chosen ? shades.groove : shades.surface);
  draw_focus(context, outside, flags);
}

}  // namespace

// --- Progress bars ---

void OpenLookControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          const gfx::Color& bar_color,
                                          float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, gauge_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  draw_capsule(context.canvas, bar, shades, Edge::sunken, shades.groove);
  gfx::Rect filled = bar.inset_by_copy(gauge_inset, gauge_inset);
  filled.x1 = std::min(filled.x1, progress_position);
  draw_filling(context.canvas, filled, bar_color, shades.groove,
               layout::Orientation::horizontal);
}

// --- Tabs ---

void OpenLookControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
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
  gfx::Rect edge = strip_of(rect, page_side(side), edge_width);
  draw_etched(context.canvas, edge, shades,
              ngui::look::all_borders & ~BorderFlags(page_side(side)));
}

void OpenLookControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, flags);
}

void OpenLookControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false, flags);
}

void OpenLookControlLook::draw_tab_content_frame(DrawContext& context,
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
    draw_etched(context.canvas, edge, shades, borders);
  }
  rect = inset_sides(rect, edge_width, borders);
}

std::optional<gfx::Color> OpenLookControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void OpenLookControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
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

void OpenLookControlLook::draw_raised_border(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             ControlStateFlags /*flags*/,
                                             BorderFlags borders) const {
  draw_edge(context.canvas, rect, panel_shades(context.palette), Edge::raised,
            borders);
}

void OpenLookControlLook::draw_group_frame(DrawContext& context,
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
  draw_etched(context.canvas, lines, shades);
  rect = rect.inset_by_copy(group_inset, group_inset);
}

void OpenLookControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& base,
                                        layout::Orientation orientation,
                                        ControlStateFlags /*flags*/,
                                        BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // OPEN LOOK has none: a carved line in the middle shows what one can move
  fill(context.canvas, rect, base);
  const Shades shades = panel_shades(context.palette);
  const bool upright = orientation == layout::Orientation::horizontal;
  gfx::Rect line = band_of(rect, edge_width,
                           upright ? layout::Orientation::vertical
                                   : layout::Orientation::horizontal);
  draw_lines(context.canvas, line, shades.dark,
             upright ? Border::left : Border::top);
  fill(context.canvas, line, shades.light);
}

void OpenLookControlLook::draw_scroll_view_frame(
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
  if (border_style == BorderStyle::plain) {
    draw_edge(context.canvas, rect, shades, Edge::sunken, borders);
    return;
  }
  draw_etched(context.canvas, rect, shades, borders);
}

// --- Scroll bars ---

float OpenLookControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool OpenLookControlLook::has_scroll_bar_arrows() const { return true; }

void OpenLookControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it, inside the
  // outer line
  if (!has_area(rect)) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  fill(context.canvas, rect, shades.surface);
  // the cable, on which the thumb runs: every other pixel of it is dark
  constexpr float half = 0.5F;
  fill(context.canvas, band_of(rect, cable_width, orientation),
       over(shades.dark.with_alpha(half), shades.surface));
}

void OpenLookControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void OpenLookControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the cable
}

void OpenLookControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  const bool disabled = flags.has(ControlState::disabled);
  const Shades plain = panel_shades(context.palette);
  const Shades shades = disabled ? faded(plain) : plain;
  draw_box(context.canvas, rect, shades, down && !disabled);
  draw_arrow(context.canvas, rect, direction, shades.sign, arrow_depth,
             arrow_tip);
}

void OpenLookControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/,
    KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  draw_box(context.canvas, rect, panel_shades(context.palette),
           flags.has(ControlState::clicked));
}

}  // namespace openlooklook::details
