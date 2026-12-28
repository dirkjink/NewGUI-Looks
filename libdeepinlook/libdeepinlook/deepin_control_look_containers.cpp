// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libdeepinlook/private/deepin_colors.hpp>
#include <libdeepinlook/private/deepin_control_look.hpp>
#include <libdeepinlook/private/deepin_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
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

// The look Deepin's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/deepin-look.md.

namespace deepinlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
constexpr float tab_gap = 12;
// between a tab and the edges of its bar, whose last row is the page's line
constexpr float tab_inset = 1;
constexpr Shade tab_fill{.light = hex(0xF0F0F0), .dark = hex(0x303030)};

// --- Progress bars ---
constexpr float progress_height = 27;
constexpr Shade progress_trough{.light = hex(0xE0E0E0), .dark = hex(0x3A3A3A)};
// the filled part goes from the accent to a paler tone of it
constexpr Tone progress_end{.light = 0.3F, .dark = 0.3F};

// --- Scroll bars ---
constexpr float bar_width = 16;
constexpr float thumb_thickness = 6;
constexpr float thumb_held_thickness = 8;
constexpr float thumb_side_inset = 2;
constexpr float thumb_end_inset = 4;
constexpr Shade thumb_line{.light = hex(0x767676), .dark = hex(0x515151)};
constexpr Shade thumb_fill{.light = hex(0x7C7C7C), .dark = hex(0x595959)};
constexpr Shade thumb_held_line{.light = hex(0x474747), .dark = hex(0x929292)};
constexpr Shade thumb_held_fill{.light = hex(0x4B4B4B), .dark = hex(0x979797)};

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

// A tab in its part \a rect of the bar: a pill of its own, with a gap to the
// next one.
gfx::Rect tab_in(const gfx::Rect& rect, Border side) {
  const bool upright = side == Border::left || side == Border::right;
  const gfx::Rect apart = upright ? rect.inset_by_copy(0, tab_gap / 2)
                                  : rect.inset_by_copy(tab_gap / 2, 0);
  const gfx::Rect inside =
      inset_sides(apart, tab_inset, BorderFlags(side) | page_side(side));
  return inset_sides(inside, line_width, page_side(side));
}

void draw_tab(DrawContext& context, const gfx::Rect& tab,
              const gfx::Color& fill) {
  draw_face(context.canvas,
            {.rect = tab, .radii = gfx::Radii::uniform(corner_radius)},
            plain_face(fill));
}

}  // namespace

// --- Progress bars ---

void DeepinControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        const gfx::Color& bar_color,
                                        float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, progress_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const gfx::RRect shape = capsule_of(bar);
  canvas.fill_rrect(shape, {.color = progress_trough.for_palette(palette)});
  // the filled part is cut out of the pill, round at its own end
  gfx::Rect done = bar;
  done.x1 = std::min(progress_position, bar.x1);
  if (!has_area(done)) {
    return;
  }
  canvas.save();
  canvas.clip_rrect(shape);
  canvas.fill_rrect(
      capsule_of(done),
      {.gradient = gfx::LinearGradient{
           .p0 = {done.x0, done.y0},
           .p1 = {done.x1, done.y0},
           .stops = {{{.offset = 0, .color = bar_color},
                      {.offset = 1,
                       .color = progress_end.of(bar_color, palette)}}},
           .count = 2}});
  canvas.restore();
}

// --- Tabs ---

void DeepinControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags /*flags*/,
                                       BorderFlags /*borders*/,
                                       BorderStyle /*border_style*/,
                                       Border side) const {
  if (!has_area(rect)) {
    return;
  }
  context.canvas.fill_rect(
      rect, {.color = context.palette.get(ColorRole::panel_background)});
  // only the line of the page, which the tabs do not touch
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, page_line.for_palette(context.palette),
             page_side(side));
}

void DeepinControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  if (has_area(rect)) {
    draw_tab(context, tab_in(rect, side), accent_of(context.palette));
  }
}

void DeepinControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  if (has_area(rect)) {
    draw_tab(context, tab_in(rect, side),
             tab_fill.for_palette(context.palette));
  }
}

void DeepinControlLook::draw_tab_content_frame(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               BorderFlags borders) const {
  if (has_area(rect)) {
    // The page has the window's color and no border but the line at the bar,
    // whose last row of pixels lies in the rectangle: it stays.
    const gfx::Rect below =
        inset_sides(rect, line_width, ngui::look::all_borders & ~borders);
    if (has_area(below)) {
      context.canvas.fill_rect(
          below, {.color = context.palette.get(ColorRole::panel_background)});
    }
  }
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> DeepinControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void DeepinControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    BorderStyle border_style,
                                    ControlStateFlags /*flags*/,
                                    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, page_line.for_palette(context.palette),
             borders);
}

void DeepinControlLook::draw_raised_border(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags borders) const {
  // nothing is raised in the theme: its plain border
  draw_lines(context.canvas, rect, page_line.for_palette(context.palette),
             borders);
}

void DeepinControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         BorderFlags borders) const {
  if (borders != ngui::look::all_borders) {
    // widgets::GroupBox as a separator draws one side
    draw_lines(context.canvas, rect, page_line.for_palette(context.palette),
               borders);
    return;
  }
  // a surface without a border
  draw_face(context.canvas,
            {.rect = rect, .radii = gfx::Radii::uniform(corner_radius)},
            plain_face(group_fill.for_palette(context.palette)));
  rect = rect.inset_by_copy(line_width, line_width);
}

void DeepinControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& base,
                                      layout::Orientation orientation,
                                      ControlStateFlags /*flags*/,
                                      BorderFlags /*borders*/) const {
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_rect(rect, {.color = base});
  // a line across the split view's direction
  const gfx::Paint line{.color = page_line.for_palette(context.palette)};
  if (orientation == layout::Orientation::horizontal) {
    const float x = std::floor((rect.x0 + rect.x1 - line_width) / 2);
    canvas.fill_rect({x, rect.y0, x + line_width, rect.y1}, line);
  } else {
    const float y = std::floor((rect.y0 + rect.y1 - line_width) / 2);
    canvas.fill_rect({rect.x0, y, rect.x1, y + line_width}, line);
  }
}

void DeepinControlLook::draw_scroll_view_frame(
    DrawContext& context, gfx::Rect& rect,
    gfx::Rect /*vertical_scroll_bar_frame*/,
    gfx::Rect /*horizontal_scroll_bar_frame*/, const gfx::Color& /*base*/,
    BorderStyle border_style, ControlStateFlags flags,
    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  const bool focused =
      flags.has(ControlState::focused) && !flags.has(ControlState::disabled);
  draw_lines(context.canvas, rect,
             focused ? context.palette.get(ColorRole::keyboard_navigation)
                     : page_line.for_palette(context.palette),
             borders);
  // NewGUI leaves a pixel between the frame and what it scrolls
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside,
             context.palette.get(ColorRole::list_background), borders);
}

// --- Scroll bars ---

float DeepinControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool DeepinControlLook::has_scroll_bar_arrows() const { return false; }

void DeepinControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // no trough: what is scrolled seems to go on below the thumb
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::list_background)});
  }
}

void DeepinControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void DeepinControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the whole bar
}

void DeepinControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool /*down*/) const {
  // only for callers that ask for one: the theme's bars have no buttons
  draw_scroll_bar_background(context, rect, base, flags, orientation);
  draw_arrow_shape(context, rect, base, direction, flags, ngui::look::no_tint);
}

void DeepinControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags,
                                              layout::Orientation orientation,
                                              KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  // at the outer edge of the bar, wider and stronger under the mouse
  const bool held = flags.has_any(ControlState::hover | ControlState::clicked);
  const float thickness = held ? thumb_held_thickness : thumb_thickness;
  gfx::Rect thumb = rect;
  if (orientation == layout::Orientation::horizontal) {
    thumb = rect.inset_by_copy(thumb_end_inset, 0);
    thumb.y1 = rect.y1 - thumb_side_inset;
    thumb.y0 = std::max(rect.y0, thumb.y1 - thickness);
  } else {
    thumb = rect.inset_by_copy(0, thumb_end_inset);
    thumb.x1 = rect.x1 - thumb_side_inset;
    thumb.x0 = std::max(rect.x0, thumb.x1 - thickness);
  }
  if (!has_area(thumb)) {
    return;
  }
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_rrect(
      capsule_of(thumb),
      {.color = (held ? thumb_held_line : thumb_line).for_palette(palette)});
  const gfx::Rect body = thumb.inset_by_copy(line_width, line_width);
  if (has_area(body)) {
    canvas.fill_rrect(
        capsule_of(body),
        {.color = (held ? thumb_held_fill : thumb_fill).for_palette(palette)});
  }
}

}  // namespace deepinlook::details
