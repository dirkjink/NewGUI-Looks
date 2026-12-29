// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde1look/private/kde1_colors.hpp>
#include <libkde1look/private/kde1_control_look.hpp>
#include <libkde1look/private/kde1_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

// The look KDE 1's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/kde1-look.md.

namespace kde1look::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs: how much lower than the selected one the others are ---
constexpr float tab_step = 2;

// --- Groups: the two lines, and a pixel, on which NewGUI lets the content
// begin ---
constexpr float group_inset = 3;

// --- Progress bars ---
constexpr float progress_height = 24;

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

// Whether the page of tabs at \a side has its light edge there.
bool is_lit(Border side) { return side == Border::top || side == Border::left; }

// How many lines the edge of the page has at \a side.
float page_edge(Border side) { return is_lit(side) ? line_width : edge_width; }

// The corners of a tab, as measured: the light ('l'), the shade ('s') and the
// black line ('#')
using Corner = std::array<std::string_view, 3>;
constexpr Corner left_top{"..l", ".l.", "l.."};
constexpr Corner right_top{"l..", ".#.", ".s#"};
constexpr Corner left_bottom{"ls.", ".ss", "..#"};
constexpr Corner right_bottom{"ss#", "s##", "##."};

void draw_corner(gfx::Canvas& canvas, const gfx::Rect& tab, bool right,
                 bool bottom, const Shades& shades) {
  constexpr float size = 3;
  const float x = right ? tab.x1 - size : tab.x0;
  const float y = bottom ? tab.y1 - size : tab.y0;
  const gfx::Rect rect{x, y, x + size, y + size};
  const Corner& lower = right ? right_bottom : left_bottom;
  const Corner& upper = right ? right_top : left_top;
  const Corner& corner = bottom ? lower : upper;
  fill(canvas, rect, shades.surface);
  draw_pattern(canvas, rect, corner, 'l', shades.light);
  draw_pattern(canvas, rect, corner, 's', shades.shade);
  draw_pattern(canvas, rect, corner, '#', shades.line);
}

// A tab at \a side of its page: raised on three sides, with two round corners.
void draw_tab(gfx::Canvas& canvas, const gfx::Rect& tab, Border side,
              const Shades& shades) {
  constexpr float least = 6;
  if (!has_area(tab) || tab.width() < least || tab.height() < least) {
    return;
  }
  gfx::Rect inside = tab;
  draw_edge(canvas, inside, shades, Edge::page,
            ngui::look::all_borders & ~BorderFlags(page_side(side)));
  if (side == Border::top || side == Border::bottom) {
    draw_corner(canvas, tab, false, side == Border::bottom, shades);
    draw_corner(canvas, tab, true, side == Border::bottom, shades);
  } else {
    draw_corner(canvas, tab, side == Border::right, false, shades);
    draw_corner(canvas, tab, side == Border::right, true, shades);
  }
}

}  // namespace

// --- Progress bars ---

void Kde1ControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      const gfx::Color& bar_color,
                                      float progress_position) const {
  gfx::Rect bar =
      band_of(rect, progress_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  draw_surface(canvas, bar, panel_shades(context.palette), Edge::field,
               context.palette.get(ColorRole::document_background));
  const float end = std::min(progress_position, bar.x1);
  if (has_area(bar) && end > bar.x0) {
    fill(canvas, {bar.x0, bar.y0, end, bar.y1}, bar_color);
  }
}

// --- Tabs ---

void Kde1ControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags /*flags*/,
                                     BorderFlags /*borders*/,
                                     BorderStyle /*border_style*/,
                                     Border side) const {
  if (!has_area(rect)) {
    return;
  }
  // the edge of the page lies in the bar's last rows
  const Shades shades = panel_shades(context.palette);
  const Border page = page_side(side);
  fill(context.canvas, rect, shades.surface);
  if (is_lit(side)) {
    fill(context.canvas, strip_of(rect, page, line_width), shades.light);
  } else {
    fill(context.canvas, strip_of(rect, page, edge_width), shades.line);
    fill(context.canvas, strip_of(rect, page, line_width), shades.shade);
  }
}

void Kde1ControlLook::draw_active_tab(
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
  if (is_lit(side)) {
    // where the page's line begins again, below the tab's edge in the shade
    gfx::Rect line = strip_of(rect, page_side(side), line_width);
    if (side == Border::top) {
      line.x0 = std::max(line.x0, line.x1 - edge_width);
    } else {
      line.y0 = std::max(line.y0, line.y1 - edge_width);
    }
    fill(context.canvas, line, shades.light);
  }
  if (shows_focus(flags)) {
    constexpr float focus_inset = 4;
    draw_dotted(context.canvas, rect.inset_by_copy(focus_inset, focus_inset),
                context.palette.get(ColorRole::keyboard_navigation));
  }
}

void Kde1ControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  // lower than the selected one, and it ends at the page's edge
  const gfx::Rect tab = inset_sides(rect, page_edge(side), page_side(side));
  draw_tab(context.canvas, inset_sides(tab, tab_step, side), side,
           panel_shades(context.palette));
}

void Kde1ControlLook::draw_tab_content_frame(DrawContext& context,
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
    draw_edge(context.canvas, edge, shades, Edge::page, borders);
  }
  rect = inset_sides(rect, edge_width, borders);
}

std::optional<gfx::Color> Kde1ControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void Kde1ControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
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
    draw_lines(context.canvas, rect, shades.shade, borders);
    return;
  }
  draw_edge(context.canvas, rect, shades, Edge::thin_sunken);
}

void Kde1ControlLook::draw_raised_border(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags /*flags*/,
                                         BorderFlags borders) const {
  draw_edge(context.canvas, rect, panel_shades(context.palette),
            Edge::thin_raised, borders);
}

void Kde1ControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       BorderFlags borders) const {
  const Shades shades = panel_shades(context.palette);
  // widgets::GroupBox as a separator draws one side
  if (borders != ngui::look::all_borders) {
    draw_lines(context.canvas, rect, shades.shade, borders);
    return;
  }
  gfx::Rect lines = rect;
  draw_etched(context.canvas, lines, shades);
  rect = rect.inset_by_copy(group_inset, group_inset);
}

void Kde1ControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    layout::Orientation /*orientation*/,
                                    ControlStateFlags /*flags*/,
                                    BorderFlags /*borders*/) const {
  // a raised bar from end to end
  if (has_area(rect)) {
    const Shades shades = panel_shades(context.palette);
    draw_surface(context.canvas, rect, shades, Edge::window, shades.surface);
  }
}

void Kde1ControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags /*flags*/,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // KDE marks the focus on the row, not on the list
  if (has_area(rect)) {
    const bool plain = border_style == BorderStyle::plain;
    draw_edge(context.canvas, rect, panel_shades(context.palette),
              plain ? Edge::thin_sunken : Edge::field, borders);
  }
}

// --- Scroll bars ---

float Kde1ControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool Kde1ControlLook::has_scroll_bar_arrows() const { return true; }

void Kde1ControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // the whole bar; the buttons and the thumb are drawn over it. KDE draws
  // every other pixel in the light, which looks like the mean of the two
  fill(context.canvas, rect, panel_shades(context.palette).groove);
}

void Kde1ControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void Kde1ControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the groove
}

void Kde1ControlLook::draw_scroll_bar_button(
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
  // the arrow moves with the button
  const bool pressed = down && !disabled;
  const float shift = pressed ? line_width : 0;
  const gfx::Rect sign{rect.x0 + shift, rect.y0 + shift, rect.x1 + shift,
                       rect.y1 + shift};
  draw_surface(canvas, rect, shades, pressed ? Edge::held : Edge::window,
               shades.surface);
  draw_control_arrow(canvas, sign, direction,
                     palette.get(ColorRole::control_text), shades, disabled,
                     arrow_depth);
}

void Kde1ControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags,
                                            layout::Orientation /*orientation*/,
                                            KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (has_area(rect) && !flags.has(ControlState::disabled)) {
    const Shades shades = panel_shades(context.palette);
    draw_surface(context.canvas, rect, shades, Edge::window, shades.surface);
  }
}

}  // namespace kde1look::details
