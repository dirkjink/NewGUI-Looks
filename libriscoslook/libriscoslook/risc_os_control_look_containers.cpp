// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libriscoslook/private/risc_os_colors.hpp>
#include <libriscoslook/private/risc_os_control_look.hpp>
#include <libriscoslook/private/risc_os_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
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

// The look RISC OS's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/risc-os-look.md.

namespace riscoslook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs: the page's edge in the bar, and a gap between the tabs and it ---
constexpr float tab_gap = 2;

// --- Groups: the two lines, and a pixel, on which NewGUI lets the content
// begin ---
constexpr float group_inset = 5;

// --- Progress bars: a slider's ---
constexpr float bar_height = 8;
constexpr float bar_margin = 4;

// --- Scroll bars ---
constexpr float scroll_bar_size = 21;
constexpr float scroll_arrow_half = 5;
// the edges of the bar beside the thumb
constexpr float thumb_side = 3;

// A row of the scroll bar's trough: a rounded groove whose color goes from
// \a edge over \a middle to \a end across the bar.
void draw_tube(gfx::Canvas& canvas, const gfx::Rect& rect, bool upright,
               const std::array<gfx::Color, 3>& colors) {
  if (!has_area(rect)) {
    return;
  }
  constexpr float half = 0.5F;
  canvas.fill_rect(rect, {.gradient = gfx::LinearGradient{
                              .p0 = {rect.x0, rect.y0},
                              .p1 = upright ? gfx::Point{rect.x1, rect.y0}
                                            : gfx::Point{rect.x0, rect.y1},
                              .stops = {{{.offset = 0, .color = colors[0]},
                                         {.offset = half, .color = colors[1]},
                                         {.offset = 1, .color = colors[2]}}},
                              .count = 3}});
}

// The thumb of a scroll bar.
void draw_thumb(DrawContext& context, const gfx::Rect& rect,
                layout::Orientation orientation) {
  if (!has_area(rect)) {
    return;
  }
  const Slab slab = slab_of(context.palette.get(ColorRole::scroll_bar_thumb));
  // the shade in the groove around the slab
  constexpr float shade = 0.46F;
  const gfx::Color panel = context.palette.get(ColorRole::panel_background);
  fill(context.canvas, rect,
       {panel.r * shade, panel.g * shade, panel.b * shade, 1});
  const gfx::Rect inside = orientation == layout::Orientation::vertical
                               ? rect.inset_by_copy(thumb_side, 0)
                               : rect.inset_by_copy(0, thumb_side);
  draw_slab(context.canvas, has_area(inside) ? inside : rect, slab, false);
}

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

// A tab: one of the choices of RISC OS, which stand edge to edge. The chosen
// one is pressed.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              bool chosen, ControlStateFlags flags) {
  gfx::Rect tab = inset_sides(rect, edge_width + tab_gap, page_side(side));
  if (!has_area(tab)) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  draw_surface(context.canvas, tab, shades,
               chosen ? Edge::sunken : Edge::raised,
               chosen ? shades.groove : shades.surface);
  draw_focus(context, tab, flags);
}

}  // namespace

// --- Progress bars ---

void RiscOsControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        const gfx::Color& bar_color,
                                        float progress_position) const {
  const float margin = scaled(bar_margin, context.text);
  const float around = edge_width + margin;
  const gfx::Rect frame =
      band_of(rect, scaled(bar_height, context.text) + (2 * around),
              layout::Orientation::horizontal);
  if (!has_area(frame)) {
    return;
  }
  const gfx::Rect bar = frame.inset_by_copy(around, around);
  draw_trough(context.canvas, bar, panel_shades(context.palette),
              context.palette.get(ColorRole::document_background), margin);
  fill(context.canvas,
       {bar.x0, bar.y0, std::min(bar.x1, progress_position), bar.y1},
       bar_color);
}

// --- Tabs ---

void RiscOsControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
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
  draw_etched(context.canvas, edge, shades, 1,
              ngui::look::all_borders & ~BorderFlags(page_side(side)));
}

void RiscOsControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, true, flags);
}

void RiscOsControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  draw_tab(context, rect, side, false, flags);
}

void RiscOsControlLook::draw_tab_content_frame(DrawContext& context,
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
    draw_etched(context.canvas, edge, shades, 1, borders);
  }
  rect = inset_sides(rect, edge_width, borders);
}

std::optional<gfx::Color> RiscOsControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void RiscOsControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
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
  draw_edge(context.canvas, rect, shades, Edge::sunken, ngui::look::all_borders,
            1);
}

void RiscOsControlLook::draw_raised_border(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags borders) const {
  draw_edge(context.canvas, rect, panel_shades(context.palette), Edge::raised,
            borders, 1);
}

void RiscOsControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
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

void RiscOsControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& base,
                                      layout::Orientation orientation,
                                      ControlStateFlags /*flags*/,
                                      BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // RISC OS has none: a carved line in the middle shows what one can move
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

void RiscOsControlLook::draw_scroll_view_frame(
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
  draw_edge(context.canvas, rect, shades, Edge::sunken, borders,
            border_style == BorderStyle::plain ? 1 : 2);
}

// --- Scroll bars ---

float RiscOsControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return scroll_bar_size - 1;
}

bool RiscOsControlLook::has_scroll_bar_arrows() const { return true; }

void RiscOsControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar; the buttons and the thumb are drawn over it, inside the
  // outer line
  if (!has_area(rect)) {
    return;
  }
  // black lines around, which are those of the window, and two grooves side by
  // side, the first one deeper
  const Palette& palette = context.palette;
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, palette.get(ColorRole::window_border));
  if (!has_area(inside)) {
    return;
  }
  const bool upright = orientation == layout::Orientation::vertical;
  gfx::Rect deep = inside;
  gfx::Rect flat = inside;
  if (upright) {
    deep.x1 = flat.x0 = inside.x0 + std::ceil(inside.width() / 2);
  } else {
    deep.y1 = flat.y0 = inside.y0 + std::ceil(inside.height() / 2);
  }
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  const auto part = [&panel](float amount) {
    return gfx::Color{panel.r * amount, panel.g * amount, panel.b * amount, 1};
  };
  draw_tube(context.canvas, deep, upright,
            {part(0.3F), part(0.62F), part(0.12F)});
  draw_tube(context.canvas, flat, upright, {part(1), part(0.62F), part(0.95F)});
  // a line between the grooves and the button at each end
  const float side = upright ? inside.width() : inside.height();
  const float length = upright ? inside.height() : inside.width();
  if (!(length > 2 * (side + line_width))) {
    return;
  }
  gfx::Rect between =
      upright ? inside.inset_by_copy(0, side) : inside.inset_by_copy(side, 0);
  draw_lines(
      context.canvas, between, palette.get(ColorRole::window_border),
      upright ? Border::top | Border::bottom : Border::left | Border::right);
  if (flags.has(ControlState::disabled)) {
    // everything is in view: the thumb is as long as the bar
    draw_thumb(context, between, orientation);
  }
}

void RiscOsControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void RiscOsControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the grooves
}

void RiscOsControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  // the button of a window's frame
  const Slab slab =
      slab_of(context.palette.get(ColorRole::window_inactive_tab));
  const bool disabled = flags.has(ControlState::disabled);
  draw_slab(context.canvas, rect, slab, down && !disabled);
  if (disabled) {
    draw_arrow(context.canvas, rect, direction, slab.inner_dark,
               scroll_arrow_half);
  } else {
    draw_carved_arrow(context.canvas, rect, direction, slab, scroll_arrow_half);
  }
}

void RiscOsControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags,
                                              layout::Orientation orientation,
                                              KnobStyle /*knob_style*/) const {
  // with nothing to scroll draw_scroll_bar_border() drew it
  if (!flags.has(ControlState::disabled)) {
    draw_thumb(context, rect, orientation);
  }
}

}  // namespace riscoslook::details
