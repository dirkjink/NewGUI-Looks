// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwindowsclassiclook/private/windows_classic_colors.hpp>
#include <libwindowsclassiclook/private/windows_classic_control_look.hpp>
#include <libwindowsclassiclook/private/windows_classic_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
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

// The look Windows Classic's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/windows-classic-look.md.

namespace windowsclassiclook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs: how much lower than the selected one the others are ---
constexpr float tab_step = 2;

// --- Groups: the two lines, and a pixel, on which NewGUI lets the content
// begin ---
constexpr float group_inset = 3;

// --- Progress bars: blocks with gaps, both along the bar ---
constexpr float progress_height = 16;
constexpr float block_length = 8;
constexpr float block_gap = 2;

// --- Scroll bars ---
constexpr float bar_width = 16;
constexpr float arrow_depth = 4;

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

// A tab at \a side of its page: a button's edge on three sides, whose two
// corners are cut off.
void draw_tab(gfx::Canvas& canvas, const gfx::Rect& tab, Border side,
              const Shades& shades) {
  constexpr float least = 2 * edge_width;
  if (!has_area(tab) || tab.width() < least || tab.height() < least) {
    return;
  }
  gfx::Rect inside = tab;
  draw_edge(canvas, inside, shades, Edge::button,
            ngui::look::all_borders & ~BorderFlags(page_side(side)));
  const auto cut = [&](bool right, bool bottom) {
    const float x = right ? tab.x1 - edge_width : tab.x0;
    const float y = bottom ? tab.y1 - edge_width : tab.y0;
    fill(canvas, {x, y, x + edge_width, y + edge_width}, shades.surface);
    const float dot_x = right ? x : x + line_width;
    const float dot_y = bottom ? y : y + line_width;
    fill(canvas, {dot_x, dot_y, dot_x + line_width, dot_y + line_width},
         right || bottom ? shades.darkest : shades.light);
  };
  if (side == Border::top || side == Border::bottom) {
    cut(false, side == Border::bottom);
    cut(true, side == Border::bottom);
  } else {
    cut(side == Border::right, false);
    cut(side == Border::right, true);
  }
}

}  // namespace

// --- Progress bars ---

void WindowsClassicControlLook::draw_status_bar(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                const gfx::Color& bar_color,
                                                float progress_position) const {
  gfx::Rect bar =
      band_of(rect, progress_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Shades shades = panel_shades(context.palette);
  draw_surface(canvas, bar, shades, Edge::thin_sunken, shades.surface);
  bar = bar.inset_by_copy(line_width, line_width);
  const float end = std::min(progress_position, bar.x1);
  // a screen's width in blocks; a view's is not bounded
  constexpr float most = 1024;
  constexpr float period = block_length + block_gap;
  if (!has_area(bar) || !(end > bar.x0)) {
    return;
  }
  if (end - bar.x0 > most * period) {
    fill(canvas, {bar.x0, bar.y0, end, bar.y1}, bar_color);
    return;
  }
  const auto blocks =
      static_cast<std::int32_t>(std::ceil((end - bar.x0) / period));
  for (std::int32_t i = 0; i < blocks; i++) {
    const float x = bar.x0 + (static_cast<float>(i) * period);
    fill(canvas, {x, bar.y0, std::min(x + block_length, end), bar.y1},
         bar_color);
  }
}

// --- Tabs ---

void WindowsClassicControlLook::draw_tab_frame(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/,
    BorderStyle /*border_style*/, Border side) const {
  if (!has_area(rect)) {
    return;
  }
  // the edge of the page lies in the bar's last rows
  const Shades shades = panel_shades(context.palette);
  const Border page = page_side(side);
  const bool lit = side == Border::top || side == Border::left;
  fill(context.canvas, rect, shades.surface);
  fill(context.canvas, strip_of(rect, page, edge_width),
       lit ? shades.light : shades.darkest);
  fill(context.canvas, strip_of(rect, page, line_width),
       lit ? shades.surface : shades.dark);
}

void WindowsClassicControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  if (!has_area(rect)) {
    return;
  }
  // open to its page
  const Shades shades = panel_shades(context.palette);
  fill(context.canvas, rect, shades.surface);
  draw_tab(context.canvas, rect, side, shades);
  if (shows_focus(flags)) {
    constexpr float focus_inset = 3;
    draw_dotted(context.canvas, rect.inset_by_copy(focus_inset, focus_inset),
                context.palette.get(ColorRole::keyboard_navigation));
  }
}

void WindowsClassicControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  // lower than the selected one, and it ends at the page's edge
  const gfx::Rect tab = inset_sides(rect, edge_width, page_side(side));
  draw_tab(context.canvas, inset_sides(tab, tab_step, side), side,
           panel_shades(context.palette));
}

void WindowsClassicControlLook::draw_tab_content_frame(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    BorderFlags borders) const {
  const Shades shades = panel_shades(context.palette);
  if (has_area(rect)) {
    // The side left open belongs to the bar, whose last row of pixels lies in
    // the rectangle: it stays.
    const gfx::Rect below =
        inset_sides(rect, line_width, ngui::look::all_borders & ~borders);
    fill(context.canvas, below, shades.surface);
    gfx::Rect edge = below;
    draw_edge(context.canvas, edge, shades, Edge::button, borders);
  }
  rect = inset_sides(rect, edge_width, borders);
}

std::optional<gfx::Color> WindowsClassicControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void WindowsClassicControlLook::draw_border(DrawContext& context,
                                            gfx::Rect& rect,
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

void WindowsClassicControlLook::draw_raised_border(DrawContext& context,
                                                   gfx::Rect& rect,
                                                   const gfx::Color& /*base*/,
                                                   ControlStateFlags /*flags*/,
                                                   BorderFlags borders) const {
  draw_edge(context.canvas, rect, panel_shades(context.palette),
            Edge::thin_raised, borders);
}

void WindowsClassicControlLook::draw_group_frame(DrawContext& context,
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

void WindowsClassicControlLook::draw_splitter(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& base,
                                              layout::Orientation orientation,
                                              ControlStateFlags /*flags*/,
                                              BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  // Windows leaves it bare; the lines at its sides show what one can move
  fill(context.canvas, rect, base);
  const bool upright = orientation == layout::Orientation::horizontal;
  draw_edge(context.canvas, rect, panel_shades(context.palette),
            Edge::thin_raised,
            upright ? BorderFlags(Border::left) | Border::right
                    : BorderFlags(Border::top) | Border::bottom);
}

void WindowsClassicControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags /*flags*/,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // Windows marks the focus on the row, not on the list
  if (has_area(rect)) {
    const bool plain = border_style == BorderStyle::plain;
    draw_edge(context.canvas, rect, panel_shades(context.palette),
              plain ? Edge::thin_sunken : Edge::field, borders);
  }
}

// --- Scroll bars ---

float WindowsClassicControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool WindowsClassicControlLook::has_scroll_bar_arrows() const { return true; }

void WindowsClassicControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // the whole bar; the buttons and the thumb are drawn over it. Windows draws
  // every other pixel in the light, which looks like the mean of the two
  fill(context.canvas, rect, panel_shades(context.palette).groove);
}

void WindowsClassicControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void WindowsClassicControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the groove
}

void WindowsClassicControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Palette& palette = context.palette;
  const Shades shades = panel_shades(palette);
  const bool disabled = flags.has(ControlState::disabled);
  // arrows to the left and up stand a pixel nearer to that side, pressed ones
  // a pixel further
  const bool pressed = down && !disabled;
  const float shift = pressed ? line_width : 0;
  gfx::Rect sign{rect.x0 + shift, rect.y0 + shift, rect.x1 + shift,
                 rect.y1 + shift};
  sign.x1 -= direction == ArrowDirection::left ? edge_width : 0;
  sign.y1 -= direction == ArrowDirection::up ? edge_width : 0;
  if (pressed) {
    // a line around it, without light and shade
    fill(canvas, rect, shades.surface);
    draw_lines(canvas, rect, shades.dark);
  } else {
    draw_surface(canvas, rect, shades, disabled ? Edge::button : Edge::window,
                 shades.surface);
  }
  draw_control_arrow(canvas, sign, direction,
                     palette.get(ColorRole::control_text), shades, disabled,
                     arrow_depth);
}

void WindowsClassicControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/,
    KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (has_area(rect) && !flags.has(ControlState::disabled)) {
    const Shades shades = panel_shades(context.palette);
    draw_surface(context.canvas, rect, shades, Edge::window, shades.surface);
  }
}

}  // namespace windowsclassiclook::details
