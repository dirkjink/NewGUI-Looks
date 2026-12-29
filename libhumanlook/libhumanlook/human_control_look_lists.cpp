// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libhumanlook/private/human_colors.hpp>
#include <libhumanlook/private/human_control_look.hpp>
#include <libhumanlook/private/human_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

// The look Human's menus and lists. All sizes and colors:
// docs/human-look.md.

namespace humanlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
// above and below the text of an item
constexpr float menu_item_room = 3;
// from the menu's lines to the box of the chosen item
constexpr float menu_item_inset = 1;
// a mark begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 7;
constexpr float menu_mark_size = 14;
constexpr float menu_label_left = 25;

// --- Lists ---
constexpr float list_text_inset = 3;
constexpr float list_arrow = 7;
constexpr float title_height = 24;

// A chosen item of a menu or an open title of a menu bar.
void draw_chosen(DrawContext& context, const gfx::Rect& rect) {
  // a line lighter above than below, around a gradient
  const gfx::Color color =
      context.palette.get(ColorRole::menu_selected_background);
  constexpr float radius = 1;
  const gfx::Rect inside = rect.inset_by_copy(line_width, line_width);
  draw_box(context.canvas, rect, radius,
           gradient(inside, shade(color, 1.042F), shade(color, 0.91F)),
           gradient(rect, shade(color, 0.946F), shade(color, 0.843F)));
}

}  // namespace

// --- Menus ---

void HumanControlLook::draw_menu_bar_background(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags /*flags*/,
                                                BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    gfx::Canvas& canvas = context.canvas;
    fill(
        canvas, rect,
        gradient(rect, shade(theme.paper, 0.996F), shade(theme.paper, 0.952F)));
    draw_lines(canvas, rect, shade(theme.paper, factor::bar_line),
               Border::bottom);
  }
}

void HumanControlLook::draw_menu_background(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags /*flags*/,
                                            BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
    draw_lines(context.canvas, rect, shade(theme.paper, factor::menu_line));
  }
}

void HumanControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen(context, rect.inset_by_copy(menu_item_inset, 0));
  }
}

void HumanControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen(context, rect);
  }
}

gfx::Color HumanControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float HumanControlLook::menu_corner_radius() const { return 0; }

Insets HumanControlLook::menu_shadow_insets() const { return {}; }

void HumanControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                        gfx::Rect /*menu*/) const {
  // the theme has none
}

Insets HumanControlLook::menu_item_margins(const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_item_room,
          .right = base_->menu_item_margins(text).right,
          .bottom = menu_item_room};
}

void HumanControlLook::draw_menu_item_mark(DrawContext& context,
                                           const gfx::Rect& margin,
                                           const gfx::Color& color,
                                           ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // the check mark without a box, in the color of the text
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  const gfx::Rect box =
      box_in({left, margin.y0, left + side, margin.y1}, {side, side});
  const gfx::Color sign = flags.has(ControlState::disabled)
                              ? theme_of(context.palette).gray
                              : color;
  draw_check(context.canvas, box, sign);
}

bool HumanControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool HumanControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> HumanControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void HumanControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags,
                                     ListKind /*kind*/) const {
  // from side to side; the theme does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    const gfx::Color color =
        context.palette.get(ColorRole::list_selected_background);
    constexpr float to = 0.9F;
    fill(context.canvas, row, gradient(row, color, shade(color, to)));
  }
}

float HumanControlLook::list_row_text_inset(const text::TextSystem& text,
                                            ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color HumanControlLook::list_item_text_color(const Palette& palette,
                                                  ControlStateFlags flags,
                                                  ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void HumanControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                       const gfx::Color& /*base*/,
                                       bool expanded, ControlStateFlags flags,
                                       ListKind /*kind*/) const {
  // an outlined triangle, white inside
  if (!has_area(rect)) {
    return;
  }
  constexpr gfx::Size open{9, 5};
  const auto size = [&](float length) { return scaled(length, context.text); };
  const gfx::Rect box =
      box_in(rect, expanded ? gfx::Size{size(open.w), size(open.h)}
                            : gfx::Size{size(open.h), size(open.w)});
  if (!has_area(box)) {
    return;
  }
  constexpr float half = 0.5F;
  const gfx::Rect at = box.inset_by_copy(half, half);
  if (!has_area(at)) {
    return;
  }
  const auto triangle =
      expanded
          ? std::to_array<gfx::Point>(
                {{at.x0, at.y0}, {at.x1, at.y0}, {(at.x0 + at.x1) / 2, at.y1}})
          : std::to_array<gfx::Point>(
                {{at.x0, at.y0}, {at.x1, (at.y0 + at.y1) / 2}, {at.x0, at.y1}});
  const Theme theme = theme_of(context.palette);
  context.canvas.fill_convex_polygon(
      triangle, {.color = theme.dark ? theme.field : hex(0xFFFFFF)});
  context.canvas.stroke_polyline(triangle, true,
                                 {.color = text_color_of(theme, flags)});
}

// --- Column lists ---

float HumanControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void HumanControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  // a row without gaps; draw_column_title_separator() draws what is between
  // them
  if (!has_area(rect)) {
    return;
  }
  gfx::Canvas& canvas = context.canvas;
  const Theme theme = theme_of(context.palette);
  constexpr float held = 0.9F;
  constexpr float hot = 1.02F;
  float face = 1;
  if (flags.has(ControlState::clicked)) {
    face = held;
  } else if (flags.has(ControlState::hover)) {
    face = hot;
  }
  fill(canvas, rect, shade(theme.paper, face));
  constexpr float light = 0.5F;
  gfx::Rect inside = rect;
  draw_lines(canvas, inside, gleam(theme, light), Border::top);
  draw_lines(canvas, inside, shade(theme.paper, factor::list_line),
             Border::bottom);
  // it gets darker towards the line
  constexpr std::array<float, 4> steps{0.085F, 0.06F, 0.035F, 0.013F};
  for (const float each : steps) {
    if (!has_area(inside)) {
      break;
    }
    draw_lines(canvas, inside, shadow(each), Border::bottom);
  }
}

void HumanControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  // cut into the row, a pixel from its edges
  if (has_area(rect) && orientation == layout::Orientation::vertical) {
    gfx::Rect line = rect.inset_by_copy(0, 2 * line_width);
    if (has_area(line)) {
      draw_etched_lines(context.canvas, theme_of(context.palette), line,
                        Border::left);
    }
  }
}

void HumanControlLook::draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                                           const gfx::Color& /*base*/,
                                           bool ascending, bool primary) const {
  // it points to where the values get larger
  const Theme theme = theme_of(context.palette);
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::down : ArrowDirection::up,
             primary ? theme.ink : theme.gray,
             scaled(list_arrow, context.text));
}

bool HumanControlLook::bold_sorted_column_title() const { return false; }

text::FontRole HumanControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color HumanControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

bool HumanControlLook::column_row_dividers() const { return false; }

}  // namespace humanlook::details
