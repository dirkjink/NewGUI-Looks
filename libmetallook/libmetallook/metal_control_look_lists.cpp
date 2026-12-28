// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmetallook/private/metal_colors.hpp>
#include <libmetallook/private/metal_control_look.hpp>
#include <libmetallook/private/metal_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/linear_gradient.hpp>
#include <libngui/gfx/paint.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look Metal's menus and lists. All sizes and colors:
// docs/metal-look.md.

namespace metallook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
// between the text of an item and the next, above and below
constexpr float menu_item_room = 2;
// the label begins this far from the menu's edge
constexpr float menu_label_left = 21;
// the box with the check mark before it, and how much of a check box it leaves
// out at each side
constexpr float menu_mark_size = 10;
constexpr float menu_mark_cut = 2;

// --- Lists ---
constexpr float list_text_inset = 4;
constexpr float latch_ring = 6;
constexpr float latch_tail = 4;
constexpr float sort_arrow = 5;
constexpr float title_height = 19;

}  // namespace

// --- Menus ---

void MetalControlLook::draw_menu_bar_background(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags /*flags*/,
                                                BorderFlags /*borders*/) const {
  // it grows darker towards the line below
  constexpr float dark_end = 0.107F;
  constexpr float dark_line = 0.18F;
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const gfx::Color menu =
      over(context.palette.get(ColorRole::menu_background), theme.panel);
  const gfx::Color end = over(theme.text.with_alpha(dark_end), menu);
  fill(context.canvas, rect,
       gfx::Paint{.gradient = gfx::LinearGradient{
                      .p0 = {rect.x0, rect.y0},
                      .p1 = {rect.x0, rect.y1},
                      .stops = {{{.offset = 0, .color = theme.light},
                                 {.offset = 1, .color = end}}},
                      .count = 2}});
  // widgets::MenuBar drew a dark line below \a rect before
  fill(context.canvas, {rect.x0, rect.y1, rect.x1, rect.y1 + line_width},
       over(theme.text.with_alpha(dark_line), menu));
}

void MetalControlLook::draw_menu_background(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags /*flags*/,
                                            BorderFlags /*borders*/) const {
  fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
  gfx::Rect inside = rect;
  const Theme theme = theme_of(context.palette);
  draw_lines(context.canvas, inside, theme.frame);
  draw_lines(context.canvas, inside, theme.light, lit_borders);
}

void MetalControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    const Theme theme = theme_of(context.palette);
    gfx::Rect item{rect.x0 + line_width, rect.y0, rect.x1 - line_width,
                   rect.y1};
    fill(context.canvas, item,
         context.palette.get(ColorRole::menu_selected_background));
    draw_lines(context.canvas, item,
               context.palette.get(ColorRole::menu_selected_border),
               Border::top);
    draw_lines(context.canvas, item, theme.light, Border::bottom);
  }
}

void MetalControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    const Theme theme = theme_of(context.palette);
    gfx::Rect item = rect;
    fill(context.canvas, item,
         context.palette.get(ColorRole::menu_selected_background));
    draw_lines(context.canvas, item, theme.line, lit_borders);
    draw_lines(context.canvas, item, theme.light, Border::right);
  }
}

gfx::Color MetalControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float MetalControlLook::menu_corner_radius() const { return 0; }

Insets MetalControlLook::menu_shadow_insets() const { return {}; }

void MetalControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                        gfx::Rect /*menu*/) const {
  // its menus have a line only
}

Insets MetalControlLook::menu_item_margins(const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = scaled(menu_item_room, text),
          .right = base_->menu_item_margins(text).right,
          .bottom = scaled(menu_item_room, text)};
}

void MetalControlLook::draw_menu_item_mark(DrawContext& context,
                                           const gfx::Rect& margin,
                                           const gfx::Color& color,
                                           ControlStateFlags /*flags*/) const {
  if (!has_area(margin)) {
    return;
  }
  // a small check box in the middle of the room before the label
  const Theme theme = theme_of(context.palette);
  const float room = scaled(menu_label_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  const float unit = side / menu_mark_size;
  gfx::Rect box =
      box_in({margin.x0, margin.y0, margin.x0 + room, margin.y1}, {side, side});
  const gfx::Point origin{box.x0 - (menu_mark_cut * unit),
                          box.y0 - (menu_mark_cut * unit)};
  fill(context.canvas, box, face_paint(box, face_of(theme, box.height())));
  draw_lines(context.canvas, box, theme.line);
  draw_check(context.canvas, origin, unit, color);
}

bool MetalControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool MetalControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> MetalControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void MetalControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags,
                                     ListKind /*kind*/) const {
  // Metal does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float MetalControlLook::list_row_text_inset(const text::TextSystem& text,
                                            ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color MetalControlLook::list_item_text_color(const Palette& palette,
                                                  ControlStateFlags flags,
                                                  ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return disabled_color(theme_of(palette));
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void MetalControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                       const gfx::Color& /*base*/,
                                       bool expanded, ControlStateFlags flags,
                                       ListKind /*kind*/) const {
  // a ring with a short tail, which points to where the rows are or would be
  const float ring = scaled(latch_ring, context.text);
  const float tail = scaled(latch_tail, context.text);
  if (!has_area(rect) || rect.width() < ring + tail ||
      rect.height() < ring + tail) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const gfx::Color color =
      flags.has(ControlState::disabled) ? theme.line : theme.frame;
  // its middle stays where it is when it turns
  const gfx::Rect box = box_in(rect, {ring, ring});
  const float third = std::round(ring / 3);
  gfx::Canvas& canvas = context.canvas;
  const gfx::RRect outer{.rect = box, .radii = gfx::Radii::uniform(ring / 2)};
  const gfx::Rect hole = box.inset_by_copy(third, third);
  if (has_area(hole)) {
    canvas.fill_ring(
        outer, {.rect = hole, .radii = gfx::Radii::uniform(hole.width() / 2)},
        {.color = color});
  }
  const gfx::Rect line =
      expanded ? gfx::Rect{box.x0 + third, box.y1, box.x1 - third,
                           std::min(box.y1 + tail, rect.y1)}
               : gfx::Rect{box.x1, box.y0 + third,
                           std::min(box.x1 + tail, rect.x1), box.y1 - third};
  fill(canvas, line, color);
}

// --- Column lists ---

float MetalControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void MetalControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  draw_box(context.canvas, rect, theme.line,
           flags.has(ControlState::clicked) ? theme.shade : theme.panel,
           far_borders);
  draw_lines(context.canvas, rect, theme.light, lit_borders);
}

void MetalControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // the line of the box before it
  draw_lines(context.canvas, rect, theme_of(context.palette).line,
             orientation == layout::Orientation::horizontal ? Border::bottom
                                                            : Border::right);
}

void MetalControlLook::draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                                           const gfx::Color& /*base*/,
                                           bool ascending, bool primary) const {
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::up : ArrowDirection::down,
             primary ? context.palette.get(ColorRole::control_text)
                     : disabled_color(theme_of(context.palette)),
             scaled(sort_arrow, context.text));
}

bool MetalControlLook::bold_sorted_column_title() const { return false; }

text::FontRole MetalControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color MetalControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::control_text);
}

bool MetalControlLook::column_row_dividers() const { return true; }

}  // namespace metallook::details
