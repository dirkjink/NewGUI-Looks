// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmintlook/private/mint_colors.hpp>
#include <libmintlook/private/mint_control_look.hpp>
#include <libmintlook/private/mint_drawing.hpp>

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

// The Mint look's tabs, frames, separators, scroll bars and progress bars.
// All sizes and colors: docs/mint-look.md.

namespace mintlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
constexpr float tab_radius = 1;

// --- Progress bars ---
constexpr float progress_height = 8;
constexpr float progress_radius = 2;
constexpr Shade progress_fill{.light = hex(0xFFFFFF), .dark = hex(0x2B2B2B)};

// --- Separators ---
constexpr Shade separator_shade{.light = hex(0xDDDDDD), .dark = hex(0x333333)};

// --- Scroll bars ---
constexpr float bar_width = 13;  // with the line towards the content
constexpr Shade bar_shade{.light = hex(0xFCFCFC), .dark = hex(0x3D3D3D)};
constexpr float thumb_thickness = 6;
constexpr float thumb_end_inset = 3;
constexpr Shade thumb_hover{.light = hex(0xBABABA), .dark = hex(0x676767)};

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

// \a side and the two beside it: the sides of a tab without its page.
BorderFlags all_but_page(Border side) {
  return ngui::look::all_borders & ~BorderFlags(page_side(side));
}

// The side of a scroll bar its content lies at.
Border content_side(layout::Orientation orientation) {
  return orientation == layout::Orientation::horizontal ? Border::top
                                                        : Border::left;
}

// The bar's own color.
gfx::Color bar_fill(const Palette& palette) {
  return bar_shade.for_palette(palette);
}

// A tab's surface with a border around it but for the side of its page.
void draw_tab(DrawContext& context, const gfx::Rect& rect,
              const gfx::Color& fill, Border side) {
  const BorderFlags borders = all_but_page(side);
  draw_box(context.canvas,
           {.rect = rect, .radii = radii_of(tab_radius, borders)}, fill,
           border_shade.for_palette(context.palette), borders);
}

}  // namespace

// --- Progress bars ---

void MintControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                      const gfx::Color& /*base*/,
                                      const gfx::Color& bar_color,
                                      float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, progress_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  draw_box(context.canvas,
           {.rect = bar, .radii = gfx::Radii::uniform(progress_radius)},
           progress_fill.for_palette(context.palette),
           border_shade.for_palette(context.palette));
  // the filled part lies inside the border, square at its own end
  gfx::Rect done = bar.inset_by_copy(line_width, line_width);
  done.x1 = std::min(progress_position, done.x1);
  if (has_area(done)) {
    context.canvas.fill_rect(done, {.color = bar_color});
  }
}

// --- Tabs ---

void MintControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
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

void MintControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  if (has_area(rect)) {
    // in the page's color and open to it
    draw_tab(context, rect, page_fill.for_palette(context.palette), side);
  }
}

void MintControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  // only its label, unless the mouse is over it; up to the page's border
  const gfx::Rect tab = inset_sides(rect, line_width, page_side(side));
  if (has_area(rect) && has_area(tab) && flags.has(ControlState::hover) &&
      !flags.has(ControlState::disabled)) {
    draw_tab(context, tab, soft_fill.for_palette(context.palette), side);
  }
}

void MintControlLook::draw_tab_content_frame(DrawContext& context,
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
    draw_box(context.canvas, {.rect = rect, .radii = gfx::Radii::uniform(0)},
             page_fill.for_palette(context.palette),
             border_shade.for_palette(context.palette), borders);
    context.canvas.restore();
  }
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> MintControlLook::tab_background(
    const Palette& palette) const {
  return page_fill.for_palette(palette);
}

// --- Frames and separators ---

void MintControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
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

void MintControlLook::draw_raised_border(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags /*flags*/,
                                         BorderFlags borders) const {
  // nothing is raised in the theme: its plain border
  draw_lines(context.canvas, rect, border_shade.for_palette(context.palette),
             borders);
}

void MintControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       BorderFlags borders) const {
  // square and without a surface; widgets::GroupBox as a separator draws one
  // side
  draw_lines(context.canvas, rect, border_shade.for_palette(context.palette),
             borders);
}

void MintControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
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
  const gfx::Paint line{.color = separator_shade.for_palette(context.palette)};
  if (orientation == layout::Orientation::horizontal) {
    const float x = std::floor((rect.x0 + rect.x1 - line_width) / 2);
    canvas.fill_rect({x, rect.y0, x + line_width, rect.y1}, line);
  } else {
    const float y = std::floor((rect.y0 + rect.y1 - line_width) / 2);
    canvas.fill_rect({rect.x0, y, rect.x1, y + line_width}, line);
  }
}

void MintControlLook::draw_scroll_view_frame(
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

float MintControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool MintControlLook::has_scroll_bar_arrows() const { return false; }

void MintControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation orientation) const {
  // the whole bar, with a line to the content at its left or top
  if (!has_area(rect)) {
    return;
  }
  context.canvas.fill_rect(rect, {.color = bar_fill(context.palette)});
  draw_lines(context.canvas, rect, border_shade.for_palette(context.palette),
             content_side(orientation));
}

void MintControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void MintControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  if (has_area(rect)) {
    context.canvas.fill_rect(rect, {.color = bar_fill(context.palette)});
  }
}

void MintControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool /*down*/) const {
  // only for callers that ask for one: the theme's bars have no buttons
  draw_scroll_bar_background(context, rect, base, flags, orientation);
  draw_arrow_shape(context, rect, base, direction, flags, ngui::look::no_tint);
}

void MintControlLook::draw_scroll_bar_thumb(DrawContext& context,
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
  const Palette& palette = context.palette;
  gfx::Color color = palette.get(ColorRole::scroll_bar_thumb);
  if (flags.has(ControlState::clicked)) {
    color = accent_of(palette);
  } else if (flags.has(ControlState::hover)) {
    color = thumb_hover.for_palette(palette);
  }
  const gfx::Rect thumb = band_of(room, thumb_thickness, orientation);
  if (has_area(thumb)) {
    context.canvas.fill_rrect(capsule_of(thumb), {.color = color});
  }
}

}  // namespace mintlook::details
