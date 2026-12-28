// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcosmiclook/private/cosmic_colors.hpp>
#include <libcosmiclook/private/cosmic_control_look.hpp>
#include <libcosmiclook/private/cosmic_drawing.hpp>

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

// The COSMIC look's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/cosmic-look.md.

namespace cosmiclook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
constexpr Shade tab_selected{.light = hex(0xC0C0C0), .dark = hex(0x2A2A2A)};
constexpr Shade tab_hover{.light = hex(0xB4B4B4), .dark = hex(0x313131)};
constexpr float tab_line = 1;  // along the page
constexpr float selected_tab_line = 4;

// --- Progress bars ---
constexpr float progress_height = 4;
constexpr Shade progress_rail{.light = hex(0x9E9E9E), .dark = hex(0x636363)};

// --- Scroll bars ---
constexpr float bar_width = 12;
constexpr float trough_thickness = 8;
constexpr Shade trough_fill{.light = hex(0xCDCDCD), .dark = hex(0x242424)};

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

// The last \a width pixels of a tab or the bar \a rect, at its page.
gfx::Rect at_page(const gfx::Rect& rect, Border side, float width) {
  gfx::Rect line = rect;
  switch (page_side(side)) {
    case Border::bottom:
      line.y0 = std::max(rect.y0, rect.y1 - width);
      break;
    case Border::top:
      line.y1 = std::min(rect.y1, rect.y0 + width);
      break;
    case Border::left:
      line.x1 = std::min(rect.x1, rect.x0 + width);
      break;
    case Border::right:
      line.x0 = std::max(rect.x0, rect.x1 - width);
      break;
  }
  return line;
}

// The surface of a tab, round where it is away from its page.
void draw_tab(DrawContext& context, const gfx::Rect& rect, Border side,
              const Shade& fill) {
  context.canvas.fill_rrect(
      {.rect = rect,
       .radii = radii_of(corner_radius, ngui::look::all_borders &
                                            ~BorderFlags(page_side(side)))},
      {.color = fill.for_palette(context.palette)});
}

// The place of a trough or thumb within the bar \a rect.
gfx::Rect lane_of(const gfx::Rect& rect, layout::Orientation orientation) {
  return band_of(rect, trough_thickness, orientation);
}

}  // namespace

// --- Progress bars ---

void CosmicControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        const gfx::Color& bar_color,
                                        float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, progress_height, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_rrect(capsule_of(bar),
                    {.color = progress_rail.for_palette(context.palette)});
  gfx::Rect done = bar;
  done.x1 = std::min(progress_position, bar.x1);
  if (has_area(done)) {
    canvas.save();
    canvas.clip_rect(done);
    canvas.fill_rrect(capsule_of(bar), {.color = bar_color});
    canvas.restore();
  }
}

// --- Tabs ---

void CosmicControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                       const gfx::Color& /*base*/,
                                       ControlStateFlags /*flags*/,
                                       BorderFlags /*borders*/,
                                       BorderStyle /*border_style*/,
                                       Border side) const {
  if (has_area(rect)) {
    context.canvas.fill_rect(at_page(rect, side, tab_line),
                             {.color = accent_of(context.palette)});
  }
}

void CosmicControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  if (!has_area(rect)) {
    return;
  }
  draw_tab(context, rect, side,
           flags.has(ControlState::hover) ? tab_hover : tab_selected);
  context.canvas.fill_rect(at_page(rect, side, selected_tab_line),
                           {.color = accent_of(context.palette)});
}

void CosmicControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  // only its label, unless the mouse is over it
  if (!has_area(rect) || !flags.has(ControlState::hover) ||
      flags.has(ControlState::disabled)) {
    return;
  }
  draw_tab(context, rect, side, tab_hover);
  context.canvas.fill_rect(at_page(rect, side, tab_line),
                           {.color = accent_of(context.palette)});
}

void CosmicControlLook::draw_tab_content_frame(DrawContext& /*context*/,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               BorderFlags borders) const {
  // the page lies on the window, without a frame
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> CosmicControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_background);
}

// --- Frames and separators ---

void CosmicControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
                                    const gfx::Color& /*base*/,
                                    BorderStyle border_style,
                                    ControlStateFlags /*flags*/,
                                    BorderFlags borders) const {
  if (border_style == BorderStyle::none) {
    return;
  }
  draw_lines(context.canvas, rect, divider_shade.for_palette(context.palette),
             borders);
}

void CosmicControlLook::draw_raised_border(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& /*base*/,
                                           ControlStateFlags /*flags*/,
                                           BorderFlags borders) const {
  // nothing is raised in the theme: its plain border
  draw_lines(context.canvas, rect, divider_shade.for_palette(context.palette),
             borders);
}

void CosmicControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         BorderFlags borders) const {
  if (borders != ngui::look::all_borders) {
    // widgets::GroupBox as a separator draws one side
    draw_lines(context.canvas, rect, divider_shade.for_palette(context.palette),
               borders);
    return;
  }
  // a card, without a border
  if (has_area(rect)) {
    context.canvas.fill_rrect(
        {.rect = rect, .radii = gfx::Radii::uniform(corner_radius)},
        {.color = context.palette.get(ColorRole::list_background)});
  }
  rect = rect.inset_by_copy(line_width, line_width);
}

void CosmicControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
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
  const gfx::Paint line{.color = divider_shade.for_palette(context.palette)};
  if (orientation == layout::Orientation::horizontal) {
    const float x = std::floor((rect.x0 + rect.x1 - line_width) / 2);
    canvas.fill_rect({x, rect.y0, x + line_width, rect.y1}, line);
  } else {
    const float y = std::floor((rect.y0 + rect.y1 - line_width) / 2);
    canvas.fill_rect({rect.x0, y, rect.x1, y + line_width}, line);
  }
}

void CosmicControlLook::draw_scroll_view_frame(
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
                     : divider_shade.for_palette(context.palette),
             borders);
}

// --- Scroll bars ---

float CosmicControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool CosmicControlLook::has_scroll_bar_arrows() const { return false; }

void CosmicControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, layout::Orientation orientation) const {
  // the whole bar: the trough on the window's color, without one if there is
  // nothing to scroll: it would look like a thumb
  if (!has_area(rect)) {
    return;
  }
  context.canvas.fill_rect(
      rect, {.color = context.palette.get(ColorRole::panel_background)});
  const gfx::Rect trough = lane_of(rect, orientation);
  if (!flags.has(ControlState::disabled) && has_area(trough)) {
    context.canvas.fill_rrect(
        capsule_of(trough),
        {.color = trough_fill.for_palette(context.palette)});
  }
}

void CosmicControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void CosmicControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the trough, whose ends only it knows
}

void CosmicControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool /*down*/) const {
  // only for callers that ask for one: the theme's bars have no buttons
  draw_scroll_bar_background(context, rect, base, flags, orientation);
  draw_arrow_shape(context, rect, base, direction, flags, ngui::look::no_tint);
}

void CosmicControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags flags,
                                              layout::Orientation orientation,
                                              KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  // the same in every state
  const gfx::Rect thumb = lane_of(rect, orientation);
  if (has_area(thumb)) {
    context.canvas.fill_rrect(
        capsule_of(thumb),
        {.color = context.palette.get(ColorRole::scroll_bar_thumb)});
  }
}

}  // namespace cosmiclook::details
