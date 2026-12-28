// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbreezelook/private/breeze_colors.hpp>
#include <libbreezelook/private/breeze_control_look.hpp>
#include <libbreezelook/private/breeze_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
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

// The Breeze look's tabs, frames, separators, scroll bars and progress bars.
// All sizes and colors: docs/breeze-look.md.

namespace breezelook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
constexpr float tab_line = 3;
constexpr gfx::Color tab_shade = hex(0x000000, 0.17F);

// --- Scroll bars ---
// The theme's bar is 21 wide; as wide, it would take that much from the content
// of every list with columns.
constexpr float bar_width = 16;
constexpr float thumb_thickness = 8;
constexpr float thumb_end_inset = 4;
constexpr Ink thumb_ink{0.3F};
constexpr Tint thumb_marked{0.5F};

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

// A strip \a thickness thick along \a side inside \a rect.
gfx::Rect strip_along(const gfx::Rect& rect, Border side, float thickness) {
  switch (side) {
    case Border::left:
      return {rect.x0, rect.y0, std::min(rect.x0 + thickness, rect.x1),
              rect.y1};
    case Border::right:
      return {std::max(rect.x1 - thickness, rect.x0), rect.y0, rect.x1,
              rect.y1};
    case Border::top:
      return {rect.x0, rect.y0, rect.x1,
              std::min(rect.y0 + thickness, rect.y1)};
    case Border::bottom:
      return {rect.x0, std::max(rect.y1 - thickness, rect.y0), rect.x1,
              rect.y1};
  }
  return rect;
}

// \a side and the two beside it: the sides of a tab without its page.
BorderFlags all_but_page(Border side) {
  return ngui::look::all_borders & ~BorderFlags(page_side(side));
}

// The radii of a tab: round away from its page, for a tab beside the selected
// one or in the middle only at the ends of the row.
gfx::Radii tab_radii(Border side, bool start, bool end) {
  gfx::Radii radii = radii_of(corner_radius, all_but_page(side));
  const bool across = side == Border::top || side == Border::bottom;
  if (!start) {
    radii.tl = 0;
    (across ? radii.bl : radii.tr) = 0;
  }
  if (!end) {
    radii.br = 0;
    (across ? radii.tr : radii.bl) = 0;
  }
  return radii;
}

// The side of a scroll bar its content lies at.
Border content_side(layout::Orientation orientation) {
  return orientation == layout::Orientation::horizontal ? Border::top
                                                        : Border::left;
}

// The bar's own color: the content's.
gfx::Color bar_fill(const Palette& palette) {
  return palette.get(ColorRole::document_background);
}

}  // namespace

// --- Progress bars ---

void BreezeControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        const gfx::Color& bar_color,
                                        float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, groove_thickness, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  constexpr Ink groove{0.14F};
  draw_groove(context.canvas, bar, groove.for_palette(context.palette),
              border_shade.translucent(context.palette));
  gfx::Rect done = bar;
  done.x1 = std::min(progress_position, bar.x1);
  if (has_area(done)) {
    // round at its own end as well
    draw_filled_groove(context, done, bar_color);
  }
}

// --- Tabs ---

void BreezeControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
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
  // Only the border of the page, which the selected tab leaves open: the theme
  // draws no frame around the tabs.
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, border_shade.for_palette(context.palette),
             page_side(side));
}

void BreezeControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  const gfx::Rect line = strip_along(rect, side, tab_line);
  if (!has_area(rect) || !has_area(line)) {
    return;
  }
  // in the page's color and open to it, with a line of the accent at the far
  // side
  const gfx::RRect shape{.rect = rect, .radii = tab_radii(side, true, true)};
  draw_box(context.canvas, shape, page_fill.for_palette(context.palette),
           border_shade.for_palette(context.palette), all_but_page(side));
  if (flags.has(ControlState::disabled)) {
    return;
  }
  context.canvas.save();
  context.canvas.clip_rect(line);
  context.canvas.fill_rrect(shape, {.color = accent_of(context.palette)});
  context.canvas.restore();
}

void BreezeControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t /*selected*/, std::int32_t first,
    std::int32_t last) const {
  // up to the page's border
  const gfx::Rect tab = inset_sides(rect, line_width, page_side(side));
  if (!has_area(rect) || !has_area(tab)) {
    return;
  }
  const Palette& palette = context.palette;
  const bool marked =
      flags.has(ControlState::hover) && !flags.has(ControlState::disabled);
  context.canvas.fill_rrect(
      {.rect = tab, .radii = tab_radii(side, index <= first, index >= last)},
      {.color =
           marked ? hover_tint.on(palette, ColorRole::panel_background)
                  : over(tab_shade, palette.get(ColorRole::panel_background))});
}

void BreezeControlLook::draw_tab_content_frame(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               BorderFlags borders) const {
  if (has_area(rect)) {
    // The side left open belongs to the header, whose last row of pixels
    // (the page's border, or the selected tab) lies in the rectangle: it stays.
    const gfx::Rect below =
        inset_sides(rect, line_width, ngui::look::all_borders & ~borders);
    context.canvas.save();
    context.canvas.clip_rect(below);
    draw_box(context.canvas,
             {.rect = rect, .radii = radii_of(corner_radius, borders)},
             page_fill.for_palette(context.palette),
             border_shade.for_palette(context.palette), borders);
    context.canvas.restore();
  }
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> BreezeControlLook::tab_background(
    const Palette& palette) const {
  return page_fill.for_palette(palette);
}

// --- Frames and separators ---

void BreezeControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    BorderStyle border_style,
                                    ControlStateFlags /*flags*/,
                                    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, border_shade.for_palette(context.palette),
             borders);
}

void BreezeControlLook::draw_raised_border(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags borders) const {
  // nothing is raised in the theme: its plain border
  draw_lines(context.canvas, rect, border_shade.for_palette(context.palette),
             borders);
}

void BreezeControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         BorderFlags borders) const {
  if (borders != ngui::look::all_borders) {
    // widgets::GroupBox as a separator draws one side
    draw_lines(context.canvas, rect, border_shade.for_palette(context.palette),
               borders);
    return;
  }
  draw_box(context.canvas,
           {.rect = rect, .radii = gfx::Radii::uniform(corner_radius)},
           page_fill.for_palette(context.palette),
           border_shade.for_palette(context.palette));
  rect = inset_sides(rect, line_width, borders);
}

void BreezeControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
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
  const gfx::Paint line{.color = border_shade.for_palette(context.palette)};
  if (orientation == layout::Orientation::horizontal) {
    const float x = std::floor((rect.x0 + rect.x1 - line_width) / 2);
    canvas.fill_rect({x, rect.y0, x + line_width, rect.y1}, line);
  } else {
    const float y = std::floor((rect.y0 + rect.y1 - line_width) / 2);
    canvas.fill_rect({rect.x0, y, rect.x1, y + line_width}, line);
  }
}

void BreezeControlLook::draw_scroll_view_frame(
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
                     : border_shade.for_palette(context.palette),
             borders);
}

// --- Scroll bars ---

float BreezeControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool BreezeControlLook::has_scroll_bar_arrows() const { return false; }

void BreezeControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation orientation) const {
  // the whole bar, with a line to the content at its left or top
  if (!has_area(rect)) {
    return;
  }
  context.canvas.fill_rect(rect, {.color = bar_fill(context.palette)});
  draw_lines(context.canvas, rect,
             border_shade.on(context.palette, ColorRole::document_background),
             content_side(orientation));
}

void BreezeControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void BreezeControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  if (has_area(rect)) {
    context.canvas.fill_rect(rect, {.color = bar_fill(context.palette)});
  }
}

void BreezeControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool /*down*/) const {
  // only for callers that ask for one: the theme's bars have no buttons
  draw_scroll_bar_background(context, rect, base, flags, orientation);
  draw_arrow_shape(context, rect, base, direction, flags, ngui::look::no_tint);
}

void BreezeControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags,
                                              layout::Orientation orientation,
                                              KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  // The thumb's rectangle is as wide as the bar with its line, which stays.
  const gfx::Rect inside =
      inset_sides(rect, line_width, content_side(orientation));
  if (!has_area(inside)) {
    return;
  }
  // under a thumb without room for its insets lies the bar's own color
  context.canvas.fill_rect(inside, {.color = bar_fill(context.palette)});
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const gfx::Rect room = inside.inset_by_copy(horizontal ? thumb_end_inset : 0,
                                              horizontal ? 0 : thumb_end_inset);
  const bool marked =
      flags.has_any(ControlState::hover | ControlState::clicked);
  const ColorRole below = ColorRole::document_background;
  draw_groove(context.canvas, band_of(room, thumb_thickness, orientation),
              marked ? thumb_marked.on(context.palette, below)
                     : thumb_ink.on(context.palette, below),
              marked ? hover_tint.translucent(context.palette)
                     : border_shade.translucent(context.palette));
}

}  // namespace breezelook::details
