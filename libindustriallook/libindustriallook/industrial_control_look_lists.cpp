// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libindustriallook/private/industrial_colors.hpp>
#include <libindustriallook/private/industrial_control_look.hpp>
#include <libindustriallook/private/industrial_drawing.hpp>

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

// The look Industrial's menus and lists. All sizes and colors:
// docs/industrial-look.md.

namespace industriallook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
// above and below the text of an item
constexpr float menu_item_room = 3;
// from the menu's lines to the box of the chosen item
constexpr float menu_item_inset = 1;
// a mark begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 9;
constexpr float menu_mark_size = 12;
constexpr float menu_label_left = 25;

// --- Lists ---
constexpr float list_text_inset = 3;
constexpr float list_arrow = 9;
constexpr float title_height = 25;

// A chosen item of a menu or an open title of a menu bar.
void draw_chosen(DrawContext& context, const gfx::Rect& rect) {
  const gfx::Color color =
      context.palette.get(ColorRole::menu_selected_background);
  draw_box(context.canvas, rect, color, tone(color, part::line));
}

}  // namespace

// --- Menus ---

void IndustrialControlLook::draw_menu_bar_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    fill(context.canvas, rect, theme.paper);
    draw_lines(context.canvas, rect, tone(theme.paper, part::faint));
  }
}

void IndustrialControlLook::draw_menu_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags /*flags*/, BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Theme theme = theme_of(context.palette);
    fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
    draw_lines(context.canvas, rect, tone(theme.paper, part::rail_line));
  }
}

void IndustrialControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen(context, rect.inset_by_copy(menu_item_inset, 0));
  }
}

void IndustrialControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_chosen(context, rect);
  }
}

gfx::Color IndustrialControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float IndustrialControlLook::menu_corner_radius() const { return 0; }

Insets IndustrialControlLook::menu_shadow_insets() const { return {}; }

void IndustrialControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                             gfx::Rect /*menu*/) const {
  // GTK 2 has none
}

Insets IndustrialControlLook::menu_item_margins(
    const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_item_room,
          .right = base_->menu_item_margins(text).right,
          .bottom = menu_item_room};
}

void IndustrialControlLook::draw_menu_item_mark(DrawContext& context,
                                                const gfx::Rect& margin,
                                                const gfx::Color& color,
                                                ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // the box of a check box, on a chosen item in the color of its text
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  const gfx::Rect box =
      box_in({left, margin.y0, left + side, margin.y1}, {side, side});
  constexpr float line = 0.37F;
  const gfx::Color sign = flags.has(ControlState::disabled)
                              ? theme_of(context.palette).gray
                              : color;
  gfx::Rect frame = box;
  draw_lines(context.canvas, frame, sign.with_alpha(sign.a * line));
  draw_check(context.canvas, box, sign);
}

bool IndustrialControlLook::highlights_menu_field_label() const {
  return false;
}

// --- Lists ---

bool IndustrialControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> IndustrialControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void IndustrialControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags flags,
                                          ListKind /*kind*/) const {
  // from side to side; GTK does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float IndustrialControlLook::list_row_text_inset(const text::TextSystem& text,
                                                 ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color IndustrialControlLook::list_item_text_color(
    const Palette& palette, ControlStateFlags flags, ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void IndustrialControlLook::draw_list_latch(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    bool expanded, ControlStateFlags flags, ListKind /*kind*/) const {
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
  context.canvas.fill_convex_polygon(triangle, {.color = theme.field});
  context.canvas.stroke_polyline(triangle, true,
                                 {.color = text_color_of(theme, flags)});
}

// --- Column lists ---

float IndustrialControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void IndustrialControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  // buttons in a row; draw_column_title_separator() draws their sides
  if (!has_area(rect)) {
    return;
  }
  const Theme theme = theme_of(context.palette);
  const bool pressed = flags.has(ControlState::clicked);
  const bool hot = flags.has(ControlState::hover) && !pressed;
  gfx::Color face = hot ? theme.hover : theme.paper;
  if (pressed) {
    face = theme.pressed;
  }
  draw_box(context.canvas, rect, face,
           tone(face, hot ? part::hover_line : part::line));
  if (pressed) {
    draw_sunk_shade(context.canvas, rect, face);
  } else {
    draw_shade(context.canvas, rect, face, 1);
  }
}

void IndustrialControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  // each title has a line at both sides, so that there are two between them
  if (has_area(rect) && orientation == layout::Orientation::vertical) {
    draw_lines(context.canvas, rect,
               tone(theme_of(context.palette).paper, part::line),
               BorderFlags(Border::left) | Border::right);
  }
}

void IndustrialControlLook::draw_sort_indicator(DrawContext& context,
                                                gfx::Rect rect,
                                                const gfx::Color& /*base*/,
                                                bool ascending,
                                                bool primary) const {
  // it points to where the values get larger
  const Theme theme = theme_of(context.palette);
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::down : ArrowDirection::up,
             primary ? theme.ink : theme.gray,
             scaled(list_arrow, context.text));
}

bool IndustrialControlLook::bold_sorted_column_title() const { return false; }

text::FontRole IndustrialControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color IndustrialControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

bool IndustrialControlLook::column_row_dividers() const { return false; }

}  // namespace industriallook::details
