// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libadwaitalook/private/adwaita_colors.hpp>
#include <libadwaitalook/private/adwaita_control_look.hpp>
#include <libadwaitalook/private/adwaita_drawing.hpp>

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

// The Adwaita look's tabs, frames, separators, scroll bars and progress bars.
// All sizes and colors: docs/adwaita-look.md.

namespace adwaitalook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

constexpr float progress_thickness = 8;

constexpr float tab_line = 4;
constexpr Ink tab_hover{0.07F};
constexpr Ink tab_hover_line{0.20F};

constexpr float group_radius = 12;

// A scroll bar beside its content. The theme's bar is 24 wide; as wide, it
// would take that much from the content of every list with columns.
constexpr float bar_width = 16;
constexpr float thumb_thickness = 8;
constexpr float thumb_end_inset = 4;
constexpr Ink thumb_ink{0.20F};
constexpr Ink thumb_hover_ink{0.40F};
constexpr Ink thumb_pressed_ink{0.60F};
// A scroll bar over its content: a thin indicator, the whole bar under the
// mouse
constexpr float indicator_thickness = 3;
constexpr float indicator_inset = 4;
constexpr Shade indicator_edge{.light = hex(0xFFFFFF, 0.4F),
                               .dark = hex(0x000000, 0.4F)};
constexpr float overlay_trough_opacity = 0.10F;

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

// How strong a thumb is; its color is the text's.
Ink thumb_strength(ControlStateFlags flags) {
  if (flags.has(ControlState::clicked)) {
    return thumb_pressed_ink;
  }
  return flags.has(ControlState::hover) ? thumb_hover_ink : thumb_ink;
}

// The bar's own color: the content's.
gfx::Color bar_fill(const Palette& palette) {
  return palette.get(ColorRole::document_background);
}

}  // namespace

// --- Progress bars ---

void AdwaitaControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         const gfx::Color& bar_color,
                                         float progress_position) const {
  const gfx::Rect bar =
      band_of(rect, progress_thickness, layout::Orientation::horizontal);
  if (!has_area(bar)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  canvas.fill_rrect(capsule_of(bar),
                    {.color = trough.for_palette(context.palette)});
  gfx::Rect done = bar;
  done.x1 = std::min(progress_position, bar.x1);
  if (!has_area(done)) {
    return;
  }
  canvas.save();
  canvas.clip_rect(done);
  canvas.fill_rrect(capsule_of(bar), {.color = bar_color});
  canvas.restore();
}

// --- Tabs ---

void AdwaitaControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                        const gfx::Color& /*base*/,
                                        ControlStateFlags /*flags*/,
                                        BorderFlags /*borders*/,
                                        BorderStyle border_style,
                                        Border side) const {
  if (!has_area(rect)) {
    return;
  }
  context.canvas.fill_rect(
      rect, {.color = context.palette.get(ColorRole::panel_background)});
  // around the whole header, or only towards the page
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside, border_shade.for_palette(context.palette),
             border_style == BorderStyle::fancy ? ngui::look::all_borders
                                                : BorderFlags(page_side(side)));
}

void AdwaitaControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  // a line at the page's side; the tab itself stays the header's color
  const gfx::Rect line = strip_along(rect, page_side(side), tab_line);
  if (!has_area(rect) || !has_area(line)) {
    return;
  }
  context.canvas.fill_rect(
      line, {.color = flags.has(ControlState::disabled)
                          ? border_shade.for_palette(context.palette)
                          : accent_of(context.palette)});
}

void AdwaitaControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  if (!has_area(rect) || !flags.has(ControlState::hover) ||
      flags.has(ControlState::disabled)) {
    return;
  }
  context.canvas.fill_rect(rect,
                           {.color = tab_hover.for_palette(context.palette)});
  context.canvas.fill_rect(
      strip_along(rect, page_side(side), tab_line),
      {.color = tab_hover_line.for_palette(context.palette)});
}

void AdwaitaControlLook::draw_tab_content_frame(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                BorderFlags borders) const {
  const gfx::Rect inside =
      inset_sides(rect, line_width, ngui::look::all_borders);
  if (has_area(inside)) {
    // The side left open belongs to the header, whose last row of pixels
    // (its line, or the selected tab's) lies in the rectangle: it stays.
    context.canvas.fill_rect(
        inside, {.color = context.palette.get(ColorRole::document_background)});
  }
  draw_lines(context.canvas, rect, border_shade.for_palette(context.palette),
             borders);
}

std::optional<gfx::Color> AdwaitaControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::document_background);
}

// --- Frames and separators ---

void AdwaitaControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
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

void AdwaitaControlLook::draw_raised_border(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags /*flags*/,
                                            BorderFlags borders) const {
  // nothing is raised in the theme: its plain border
  draw_lines(context.canvas, rect, border_shade.for_palette(context.palette),
             borders);
}

void AdwaitaControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          BorderFlags borders) const {
  if (borders != ngui::look::all_borders) {
    // widgets::GroupBox as a separator draws one side
    draw_lines(context.canvas, rect, border_shade.for_palette(context.palette),
               borders);
    return;
  }
  const gfx::Rect inner = inset_sides(rect, line_width, borders);
  if (has_area(rect) && has_area(inner)) {
    context.canvas.fill_ring(
        {.rect = rect, .radii = gfx::Radii::uniform(group_radius)},
        {.rect = inner,
         .radii = gfx::Radii::uniform(group_radius - line_width)},
        {.color = border_shade.for_palette(context.palette)});
  }
  rect = inner;
}

void AdwaitaControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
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

void AdwaitaControlLook::draw_scroll_view_frame(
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

float AdwaitaControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool AdwaitaControlLook::has_scroll_bar_arrows() const { return false; }

bool AdwaitaControlLook::scroll_bars_overlay() const { return true; }

void AdwaitaControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // the whole bar, without a line to the content
  if (has_area(rect)) {
    context.canvas.fill_rect(rect, {.color = bar_fill(context.palette)});
  }
}

void AdwaitaControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void AdwaitaControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  if (has_area(rect)) {
    context.canvas.fill_rect(rect, {.color = bar_fill(context.palette)});
  }
}

void AdwaitaControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool /*down*/) const {
  // only for callers that ask for one: the theme's bars have no buttons
  draw_scroll_bar_background(context, rect, base, flags, orientation);
  draw_arrow_shape(context, rect, base, direction, flags, ngui::look::no_tint);
}

void AdwaitaControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               layout::Orientation orientation,
                                               KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const gfx::Rect room = rect.inset_by_copy(horizontal ? thumb_end_inset : 0,
                                            horizontal ? 0 : thumb_end_inset);
  // under a thumb without room for its insets lies the bar's own color
  context.canvas.fill_rect(rect, {.color = bar_fill(context.palette)});
  const gfx::Rect thumb = band_of(room, thumb_thickness, orientation);
  if (has_area(thumb)) {
    context.canvas.fill_rrect(
        capsule_of(thumb),
        {.color = thumb_strength(flags).on(context.palette,
                                           ColorRole::document_background)});
  }
}

void AdwaitaControlLook::draw_overlay_scroll_bar(
    DrawContext& context, gfx::Rect bar, gfx::Rect thumb,
    const gfx::Color& /*base*/, ControlStateFlags flags,
    layout::Orientation orientation, float opacity) const {
  if (!(opacity > 0) || !has_area(bar) || !thumb.is_finite()) {
    return;
  }
  const float shown = std::min(opacity, 1.0F);
  const auto faded = [shown](const gfx::Color& color) {
    return color.with_alpha(color.a * shown);
  };
  const Palette& palette = context.palette;
  gfx::Canvas& canvas = context.canvas;
  const bool horizontal = orientation == layout::Orientation::horizontal;
  const gfx::Rect along = horizontal
                              ? gfx::Rect{thumb.x0 + thumb_end_inset, bar.y0,
                                          thumb.x1 - thumb_end_inset, bar.y1}
                              : gfx::Rect{bar.x0, thumb.y0 + thumb_end_inset,
                                          bar.x1, thumb.y1 - thumb_end_inset};

  const gfx::Color ink = palette.get(ColorRole::panel_text);
  if (flags.has_any(ControlState::hover | ControlState::clicked)) {
    const gfx::Rect way =
        band_of(bar.inset_by_copy(horizontal ? thumb_end_inset : 0,
                                  horizontal ? 0 : thumb_end_inset),
                thumb_thickness, orientation);
    if (has_area(way)) {
      canvas.fill_rrect(
          capsule_of(way),
          {.color = faded(ink.with_alpha(overlay_trough_opacity))});
    }
    const gfx::Rect knob = band_of(along, thumb_thickness, orientation);
    if (has_area(knob)) {
      canvas.fill_rrect(
          capsule_of(knob),
          {.color = faded(ink.with_alpha(thumb_strength(flags).amount))});
    }
    return;
  }

  // at the bar's far side, with an edge that shows on any content
  const gfx::Rect line =
      horizontal
          ? gfx::Rect{along.x0, bar.y1 - indicator_inset - indicator_thickness,
                      along.x1, bar.y1 - indicator_inset}
          : gfx::Rect{bar.x1 - indicator_inset - indicator_thickness, along.y0,
                      bar.x1 - indicator_inset, along.y1};
  if (!has_area(line)) {
    return;
  }
  canvas.fill_ring(capsule_of(line.inset_by_copy(-line_width, -line_width)),
                   capsule_of(line),
                   {.color = faded(indicator_edge.for_palette(palette))});
  canvas.fill_rrect(capsule_of(line),
                    {.color = faded(ink.with_alpha(thumb_ink.amount))});
}

}  // namespace adwaitalook::details
