// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libukuilook/private/ukui_colors.hpp>
#include <libukuilook/private/ukui_control_look.hpp>
#include <libukuilook/private/ukui_drawing.hpp>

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

// The look UKUI's tabs, frames, separators, scroll bars and progress
// bars. All sizes and colors: docs/ukui-look.md.

namespace ukuilook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Tabs ---
constexpr float tab_radius = 8;
// the line between two tabs that are not selected
constexpr float tab_line_length = 16;

// --- Progress bars ---
constexpr float progress_height = 18;

// --- Scroll bars ---
constexpr float bar_width = 16;
constexpr float thumb_thickness = 4;
constexpr float thumb_held_thickness = 8;
constexpr float thumb_end_inset = 2;

// The radii of a tab: round away from its page.
gfx::Radii tab_radii(Border side) {
  gfx::Radii radii = gfx::Radii::uniform(tab_radius);
  switch (side) {
    case Border::top:
      radii.bl = radii.br = 0;
      break;
    case Border::bottom:
      radii.tl = radii.tr = 0;
      break;
    case Border::left:
      radii.tr = radii.br = 0;
      break;
    case Border::right:
      radii.tl = radii.bl = 0;
      break;
  }
  return radii;
}

}  // namespace

// --- Progress bars ---

void UKUIControlLook::draw_status_bar(DrawContext& context, gfx::Rect& rect,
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
  const gfx::RRect shape{.rect = bar,
                         .radii = gfx::Radii::uniform(corner_radius)};
  canvas.fill_rrect(
      shape, {.color = veiled(palette.get(ColorRole::panel_background), palette,
                              veil_rest)});
  // the filled part is cut off straight
  gfx::Rect done = bar;
  done.x1 = std::min(progress_position, bar.x1);
  if (!has_area(done)) {
    return;
  }
  canvas.save();
  canvas.clip_rect(done);
  canvas.fill_rrect(shape, {.color = bar_color});
  canvas.restore();
}

// --- Tabs ---

void UKUIControlLook::draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags /*flags*/,
                                     BorderFlags /*borders*/,
                                     BorderStyle /*border_style*/,
                                     Border /*side*/) const {
  if (!has_area(rect)) {
    return;
  }
  context.canvas.fill_rect(
      rect, {.color = context.palette.get(ColorRole::panel_background)});
}

void UKUIControlLook::draw_active_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t /*index*/, std::int32_t /*selected*/, std::int32_t /*first*/,
    std::int32_t /*last*/) const {
  if (has_area(rect)) {
    // it goes on in its page
    draw_face(context.canvas, {.rect = rect, .radii = tab_radii(side)},
              context.palette.get(ColorRole::document_background));
  }
}

void UKUIControlLook::draw_inactive_tab(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/, Border side,
    std::int32_t index, std::int32_t selected, std::int32_t /*first*/,
    std::int32_t last) const {
  // the window's color, and a short line to the next one that is not selected
  const bool upright = side == Border::left || side == Border::right;
  if (!has_area(rect) || index >= last || index + 1 == selected) {
    return;
  }
  const float length =
      std::min(tab_line_length, upright ? rect.width() : rect.height());
  gfx::Rect line = rect;
  if (upright) {
    line.y0 = rect.y1 - line_width;
    line.x0 = (rect.x0 + rect.x1 - length) / 2;
    line.x1 = line.x0 + length;
  } else {
    line.x0 = rect.x1 - line_width;
    line.y0 = (rect.y0 + rect.y1 - length) / 2;
    line.y1 = line.y0 + length;
  }
  context.canvas.fill_rect(line,
                           {.color = page_line.for_palette(context.palette)});
}

void UKUIControlLook::draw_tab_content_frame(DrawContext& context,
                                             gfx::Rect& rect,
                                             const gfx::Color& /*base*/,
                                             BorderFlags borders) const {
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::document_background)});
  }
  rect = inset_sides(rect, line_width, borders);
}

std::optional<gfx::Color> UKUIControlLook::tab_background(
    const Palette& palette) const {
  return palette.get(ColorRole::document_background);
}

// --- Frames and separators ---

void UKUIControlLook::draw_border(DrawContext& context, gfx::Rect& rect,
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

void UKUIControlLook::draw_raised_border(DrawContext& context, gfx::Rect& rect,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags /*flags*/,
                                         BorderFlags borders) const {
  // nothing is raised in the theme: its plain border
  draw_lines(context.canvas, rect, page_line.for_palette(context.palette),
             borders);
}

void UKUIControlLook::draw_group_frame(DrawContext& context, gfx::Rect& rect,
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
            context.palette.get(ColorRole::document_background));
  rect = rect.inset_by_copy(line_width, line_width);
}

void UKUIControlLook::draw_splitter(DrawContext& context, gfx::Rect& rect,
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

void UKUIControlLook::draw_scroll_view_frame(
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

float UKUIControlLook::scroll_bar_width(
    const text::TextSystem& /*text*/,
    layout::Orientation /*orientation*/) const {
  // Haiku's measure: one less than the pixels
  return bar_width - 1;
}

bool UKUIControlLook::has_scroll_bar_arrows() const { return false; }

void UKUIControlLook::draw_scroll_bar_border(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // no trough: what is scrolled seems to go on below the thumb
  if (has_area(rect)) {
    context.canvas.fill_rect(
        rect, {.color = context.palette.get(ColorRole::list_background)});
  }
}

void UKUIControlLook::draw_scroll_bar_background(
    DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
    const gfx::Color& base, ControlStateFlags flags,
    layout::Orientation orientation) const {
  draw_scroll_bar_background(context, rect1, base, flags, orientation);
  draw_scroll_bar_background(context, rect2, base, flags, orientation);
}

void UKUIControlLook::draw_scroll_bar_background(
    DrawContext& /*context*/, gfx::Rect& /*rect*/, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, layout::Orientation /*orientation*/) const {
  // draw_scroll_bar_border() drew the whole bar
}

void UKUIControlLook::draw_scroll_bar_button(
    DrawContext& context, gfx::Rect rect, const gfx::Color& base,
    const gfx::Color& /*text*/, ControlStateFlags flags,
    ArrowDirection direction, layout::Orientation orientation,
    bool /*down*/) const {
  // only for callers that ask for one: the theme's bars have no buttons
  draw_scroll_bar_background(context, rect, base, flags, orientation);
  draw_arrow_shape(context, rect, base, direction, flags, ngui::look::no_tint);
}

void UKUIControlLook::draw_scroll_bar_thumb(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags flags,
                                            layout::Orientation orientation,
                                            KnobStyle /*knob_style*/) const {
  // nothing to scroll: no thumb
  if (!has_area(rect) || flags.has(ControlState::disabled)) {
    return;
  }
  // in the middle of the bar, wider and stronger under the mouse
  const bool held = flags.has_any(ControlState::hover | ControlState::clicked);
  const float thickness = held ? thumb_held_thickness : thumb_thickness;
  const bool across = orientation == layout::Orientation::horizontal;
  const gfx::Rect thumb =
      band_of(across ? rect.inset_by_copy(thumb_end_inset, 0)
                     : rect.inset_by_copy(0, thumb_end_inset),
              thickness, orientation);
  if (has_area(thumb)) {
    context.canvas.fill_rrect(
        capsule_of(thumb),
        {.color = veiled(context.palette.get(ColorRole::list_background),
                         context.palette, held ? veil_hover : veil_rest)});
  }
}

}  // namespace ukuilook::details
