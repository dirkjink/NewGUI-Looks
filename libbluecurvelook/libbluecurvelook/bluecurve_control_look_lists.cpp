// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbluecurvelook/private/bluecurve_colors.hpp>
#include <libbluecurvelook/private/bluecurve_control_look.hpp>
#include <libbluecurvelook/private/bluecurve_drawing.hpp>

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

// The look Bluecurve's menus and lists. All sizes and colors:
// docs/bluecurve-look.md.

namespace bluecurvelook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
// above and below the text of an item
constexpr float menu_item_room = 4;
// from the menu's lines to the box of the chosen item
constexpr float menu_item_inset = 2;
// a mark begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 6;
constexpr float menu_mark_size = 13;
constexpr float menu_label_left = 25;

// --- Lists ---
constexpr float list_text_inset = 3;
constexpr float list_arrow = 7;
constexpr float title_height = 25;

// A chosen item of a menu or an open title of a menu bar.
void draw_chosen(DrawContext& context, const gfx::Rect& rect) {
  constexpr float line = 0.72F;
  constexpr float rim = 1.052F;
  constexpr float last = 1.18F;
  const gfx::Color color =
      context.palette.get(ColorRole::menu_selected_background);
  draw_colored(context.canvas, rect, color, shade(color, line),
               shade(color, rim), last);
}

}  // namespace

// --- Menus ---

void BluecurveControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    fill(context.canvas, rect, theme.paper);
    draw_lines(context.canvas, rect, theme.etched, Border::bottom);
    draw_lines(context.canvas, rect, theme.trough, Border::bottom);
  }
}

void BluecurveControlLook::draw_menu_background(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags /*flags*/,
                                                BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
    draw_lines(context.canvas, rect, theme.soft);
    draw_edges(context.canvas, rect, theme.light, theme.edge);
  }
}

void BluecurveControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen(context, rect.inset_by_copy(menu_item_inset, 0));
  }
}

void BluecurveControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen(context, rect);
  }
}

gfx::Color BluecurveControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float BluecurveControlLook::menu_corner_radius() const { return 0; }

Insets BluecurveControlLook::menu_shadow_insets() const { return {}; }

void BluecurveControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                            gfx::Rect /*menu*/) const {
  // Bluecurve has none
}

Insets BluecurveControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_item_room,
          .right = base_->menu_item_margins(text).right,
          .bottom = menu_item_room};
}

void BluecurveControlLook::draw_menu_item_mark(DrawContext& context,
                                               const gfx::Rect& margin,
                                               const gfx::Color& color,
                                               ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  draw_check(context.canvas,
             box_in({left, margin.y0, left + side, margin.y1}, {side, side}),
             flags.has(ControlState::disabled) ? theme_of(context.palette).gray
                                               : color);
}

bool BluecurveControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool BluecurveControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> BluecurveControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void BluecurveControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                         const gfx::Color& /*base*/,
                                         ControlStateFlags flags,
                                         ListKind /*kind*/) const {
  // from side to side; Bluecurve does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float BluecurveControlLook::list_row_text_inset(const text::TextSystem& text,
                                                ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color BluecurveControlLook::list_item_text_color(const Palette& palette,
                                                      ControlStateFlags flags,
                                                      ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void BluecurveControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                           const gfx::Color& /*base*/,
                                           bool expanded,
                                           ControlStateFlags flags,
                                           ListKind /*kind*/) const {
  // an outlined triangle, white inside
  if (!has_area(rect)) {
    return;
  }
  constexpr gfx::Size open{11, 7};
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
  context.canvas.fill_convex_polygon(triangle, {.color = theme.field});
  context.canvas.stroke_polyline(triangle, true,
                                 {.color = text_color_of(theme, flags)});
}

// --- Column lists ---

float BluecurveControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void BluecurveControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  // a row of buttons, whose lines at the sides are the separators
  const Theme theme = theme_of(context.palette);
  const bool pressed = flags.has(ControlState::clicked);
  gfx::Color face = flags.has(ControlState::hover) ? theme.hover : theme.paper;
  if (pressed) {
    face = theme.pressed;
  }
  fill(context.canvas, rect, face);
  draw_lines(context.canvas, rect, theme.line, Border::bottom);
  draw_edges(context.canvas, rect, pressed ? theme.edge : theme.light,
             pressed ? theme.light : theme.edge);
}

void BluecurveControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (has_area(rect)) {
    draw_lines(context.canvas, rect, theme_of(context.palette).line,
               orientation == layout::Orientation::horizontal ? Border::bottom
                                                              : Border::right);
  }
}

void BluecurveControlLook::draw_sort_indicator(DrawContext& context,
                                               gfx::Rect rect,
                                               const gfx::Color& /*base*/,
                                               bool ascending,
                                               bool primary) const {
  draw_arrow(
      context.canvas, rect,
      ascending ? ArrowDirection::up : ArrowDirection::down,
      primary ? theme_of(context.palette).sign : theme_of(context.palette).gray,
      scaled(list_arrow, context.text));
}

bool BluecurveControlLook::bold_sorted_column_title() const { return false; }

text::FontRole BluecurveControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color BluecurveControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

bool BluecurveControlLook::column_row_dividers() const { return false; }

}  // namespace bluecurvelook::details
