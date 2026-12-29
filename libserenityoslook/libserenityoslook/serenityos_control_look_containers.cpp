// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libserenityoslook/private/serenityos_colors.hpp>
#include <libserenityoslook/private/serenityos_control_look.hpp>
#include <libserenityoslook/private/serenityos_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

// The look SerenityOS's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/serenityos-look.md.

namespace serenityoslook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs: how much lower than the selected one the others are ---
constexpr float tab_step = 2;

// --- Groups: the two lines, and a pixel, on which NewGUI lets the content
// begin ---
constexpr float group_inset = 3;

// --- Progress bars ---
constexpr float progress_height = 22;

// --- Splitters: how many squares their grip has ---
constexpr std::int32_t grip_squares = 12;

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

// A tab at \a side of its page: a light line at the left and above, two dark
// ones at the right and below. Its two outer corners are cut off.
void draw_tab(gfx::Canvas& canvas, const gfx::Rect& tab, Border side,
              const Shades& shades) {
  constexpr float cut = 2;
  constexpr float least = 2 * cut;
  if (!has_area(tab) || tab.width() < least || tab.height() < least) {
    return;
  }
  const Border page = page_side(side);
  const BorderFlags closed =
      BorderFlags(ngui::look::all_borders) & ~BorderFlags(page);
  // each line ends before the corners it has
  const auto line = [&](Border at, const gfx::Rect& of,
                        const gfx::Color& color) {
    if (at == page) {
      return;
    }
    const BorderFlags ends = at == Border::top || at == Border::bottom
                                 ? BorderFlags(Border::left) | Border::right
                                 : BorderFlags(Border::top) | Border::bottom;
    fill(canvas, inset_sides(strip_of(of, at, line_width), cut, ends & closed),
         color);
  };
  line(Border::top, tab, shades.light);
  line(Border::left, tab, shades.light);
  const gfx::Rect inner{tab.x0, tab.y0, tab.x1 - line_width,
                        tab.y1 - line_width};
  line(Border::right, inner, shades.dark);
  line(Border::bottom, inner, shades.dark);
  line(Border::right, tab, shades.darkest);
  line(Border::bottom, tab, shades.darkest);
  // a pixel at each outer corner joins them
  const gfx::Rect inside = inset_sides(tab, line_width, closed);
  const auto corner = [&](bool right, bool bottom, const gfx::Color& color) {
    const float x = right ? inside.x1 - line_width : inside.x0;
    const float y = bottom ? inside.y1 - line_width : inside.y0;
    fill(canvas, {x, y, x + line_width, y + line_width}, color);
  };
  if (page != Border::left && page != Border::top) {
    corner(false, false, shades.light);
  }
  if (page != Border::right && page != Border::top) {
    corner(true, false, shades.darkest);
  }
  if (page != Border::left && page != Border::bottom) {
    corner(false, true, shades.darkest);
  }
  if (page != Border::right && page != Border::bottom) {
    corner(true, true, shades.darkest);
  }
}

// The three lines along the outer side of the chosen tab, in the accent.
void draw_tab_accent(DrawContext& context, const gfx::Rect& tab, Border side) {
  constexpr float thickness = 3;
  constexpr float cut = 2;
  constexpr float half = 0.5F;
  constexpr float bright = 1.5F;
  const gfx::Color accent =
      tab_accent(context.palette.get(ColorRole::window_tab));
  const bool upright = side == Border::left || side == Border::right;
  const gfx::Rect lines =
      inset_sides(strip_of(tab, side, thickness), cut,
                  upright ? BorderFlags(Border::top) | Border::bottom
                          : BorderFlags(Border::left) | Border::right);
  if (!has_area(lines)) {
    return;
  }
  context.canvas.fill_rect(
      lines, {.gradient = gfx::LinearGradient{
                  .p0 = {lines.x0, lines.y0},
                  .p1 = upright ? gfx::Point{lines.x0, lines.y1}
                                : gfx::Point{lines.x1, lines.y0},
                  .stops = {{{.offset = 0, .color = accent},
                             {.offset = 1, .color = toned(accent, bright)}}},
                  .count = 2}});
  fill(context.canvas, strip_of(lines, side, line_width), toned(accent, half));
}

}  // namespace

// --- Progress bars ---

void SerenityOsControlLook::draw_status_bar(DrawContext& context,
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
  draw_surface(canvas, bar, button_shades(context.palette), Edge::field,
               context.palette.get(ColorRole::document_background));
  const float end = std::min(progress_position, bar.x1);
  if (!has_area(bar) || !(end > bar.x0)) {
    return;
  }
  // the colors go on to the end of the bar; the position only uncovers them
  canvas.fill_rect(
      {bar.x0, bar.y0, end, bar.y1},
      {.gradient = gfx::LinearGradient{
           .p0 = {bar.x0, bar.y0},
           .p1 = {bar.x1, bar.y0},
           .stops = {{{.offset = 0, .color = bar_color},
                      {.offset = 1, .color = caption_end(bar_color)}}},
           .count = 2}});
}

// --- Tabs ---

void SerenityOsControlLook::draw_tab_frame(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/,
    BorderStyle /*border_style*/, Border side) const {
  if (!has_area(rect)) {
    return;
  }
  // the edge of the page lies in the bar's last rows
  const Shades shades = button_shades(context.palette);
  const Border page = page_side(side);
  const bool lit = side == Border::top || side == Border::left;
  fill(context.canvas, rect, shades.surface);
  // on a dark window the bar has the color of its tabs, as in SerenityOS
  fill(context.canvas, strip_of(rect, page, lit ? line_width : edge_width),
       lit ? shades.light : shades.darkest);
  if (!lit) {
    fill(context.canvas, strip_of(rect, page, line_width), shades.dark);
  }
}

void SerenityOsControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  if (!has_area(rect)) {
    return;
  }
  // open to its page
  const Shades shades = button_shades(context.palette);
  fill(context.canvas, rect, shades.surface);
  draw_tab(context.canvas, rect, side, shades);
  draw_tab_accent(context, rect, side);
  if (shows_focus(flags)) {
    constexpr float focus_inset = 4;
    draw_dotted(context.canvas, rect.inset_by_copy(focus_inset, focus_inset),
                context.palette.get(ColorRole::keyboard_navigation));
  }
}

void SerenityOsControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  // lower than the selected one, and it ends at the page's edge
  const Shades shades = button_shades(context.palette);
  const gfx::Rect tab = inset_sides(
      inset_sides(rect, line_width, page_side(side)), tab_step, side);
  if (flags.has(ControlState::hover)) {
    fill(context.canvas, tab.inset_by_copy(line_width, line_width),
         shades.hover);
  }
  draw_tab(context.canvas, tab, side, shades);
}

void SerenityOsControlLook::draw_tab_content_frame(DrawContext& context,
                                                   gfx::Rect& rect,
                                                   const gfx::Color& /*base*/,
                                                   BorderFlags borders) const {
  const Shades shades = button_shades(context.palette);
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

std::optional<gfx::Color> SerenityOsControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::control_background);
}

// --- Frames and separators ---

void SerenityOsControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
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

void SerenityOsControlLook::draw_raised_border(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags /*flags*/,
                                               BorderFlags borders) const {
  draw_edge(context.canvas, rect, panel_shades(context.palette),
            Edge::thin_raised, borders);
}

void SerenityOsControlLook::draw_group_frame(DrawContext& context,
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

void SerenityOsControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& base,
                                          layout::Orientation /*orientation*/,
                                          ControlStateFlags flags,
                                          BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  const Shades shades = panel_shades(context.palette);
  const bool lit = flags.has_any(ControlState::hover | ControlState::clicked) &&
                   !flags.has(ControlState::disabled);
  fill(context.canvas, rect, lit ? shades.hover : base);
  draw_grip(context.canvas, rect, shades, grip_squares);
}

void SerenityOsControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags /*flags*/,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  // SerenityOS marks the focus on the row, not on the list
  if (has_area(rect)) {
    const bool plain = border_style == BorderStyle::plain;
    draw_edge(context.canvas, rect, panel_shades(context.palette),
              plain ? Edge::thin_sunken : Edge::field, borders);
  }
}

// --- Scroll bars ---

float SerenityOsControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool SerenityOsControlLook::has_scroll_bar_arrows() const { return true; }

void SerenityOsControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // the whole bar; the buttons and the thumb are drawn over it. SerenityOS
  // draws every other pixel in the light, which looks like the mean of the two
  fill(context.canvas, rect, button_shades(context.palette).groove);
}

void SerenityOsControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void SerenityOsControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the groove
}

void SerenityOsControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation /*orientation*/,
    bool down) const {
  if (!has_area(rect)) {
    return;
  }
  const Palette& palette = context.palette;
  const Shades shades = button_shades(palette);
  const bool disabled = flags.has(ControlState::disabled);
  const bool pressed = down && !disabled;
  // arrows to the left and up stand a pixel nearer to that side, pressed ones
  // a pixel further
  const float shift = pressed ? line_width : 0;
  gfx::Rect sign{rect.x0 + shift, rect.y0 + shift, rect.x1 + shift,
                 rect.y1 + shift};
  sign.x1 -= direction == ArrowDirection::left ? edge_width : 0;
  sign.y1 -= direction == ArrowDirection::up ? edge_width : 0;
  const bool lit = pressed || (flags.has(ControlState::hover) && !disabled);
  draw_surface(context.canvas, rect, shades,
               pressed ? Edge::pressed : Edge::window,
               lit ? shades.hover : shades.surface);
  draw_control_arrow(context.canvas, sign, direction,
                     palette.get(ColorRole::control_text), shades, disabled,
                     arrow_depth);
}

void SerenityOsControlLook::draw_scroll_bar_thumb(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation /*orientation*/,
    KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (has_area(rect) && !flags.has(ControlState::disabled)) {
    const Shades shades = button_shades(context.palette);
    const bool lit = flags.has_any(ControlState::hover | ControlState::clicked);
    draw_surface(context.canvas, rect, shades, Edge::window,
                 lit ? shades.hover : shades.surface);
  }
}

}  // namespace serenityoslook::details
