// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplan9look/private/plan9_colors.hpp>
#include <libplan9look/private/plan9_control_look.hpp>
#include <libplan9look/private/plan9_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look Plan 9's menus and lists. All sizes and colors:
// docs/plan9-look.md.

namespace plan9look::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
// above and below the text of an item
constexpr float menu_item_room = 1;
constexpr float menu_border = 2;
constexpr gfx::Color menu_line = hex(0x88CC88);
// below a menu bar
constexpr float bar_line_width = 2;
// a mark begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 2;
constexpr float menu_mark_size = 16;
constexpr float menu_label_left = 20;

// --- Lists ---
constexpr float list_text_inset = 3;
constexpr float list_arrow = 9;
constexpr float title_height = 20;

}  // namespace

// --- Menus ---

void Plan9ControlLook::draw_menu_bar_background(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags /*flags*/,
                                                BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    // the topmost tag of Acme
    const Theme& theme = theme_of(context.palette);
    fill(context.canvas, rect, theme.tag);
    draw_lines(context.canvas, rect, theme.bar_line, Border::bottom,
               bar_line_width);
  }
}

void Plan9ControlLook::draw_menu_background(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags /*flags*/,
                                            BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
    draw_lines(context.canvas, rect, menu_line, ngui::look::all_borders,
               menu_border);
  }
}

void Plan9ControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, rect,
         context.palette.get(ColorRole::menu_selected_background));
  }
}

void Plan9ControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, rect, theme_of(context.palette).tag_chosen);
  }
}

gfx::Color Plan9ControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return theme_of(palette).on_text;
}

float Plan9ControlLook::menu_corner_radius() const { return 0; }

Insets Plan9ControlLook::menu_shadow_insets() const { return {}; }

void Plan9ControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                        gfx::Rect /*menu*/) const {
  // Plan 9 has none
}

Insets Plan9ControlLook::menu_item_margins(const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = menu_item_room,
          .right = base_->menu_item_margins(text).right,
          .bottom = menu_item_room};
}

void Plan9ControlLook::draw_menu_item_mark(DrawContext& context,
                                           const gfx::Rect& margin,
                                           const gfx::Color& color,
                                           ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  draw_cross(context.canvas,
             box_in({left, margin.y0, left + side, margin.y1}, {side, side}),
             flags.has(ControlState::disabled) ? theme_of(context.palette).gray
                                               : color);
}

bool Plan9ControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool Plan9ControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> Plan9ControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void Plan9ControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags,
                                     ListKind /*kind*/) const {
  // from side to side; Plan 9 does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float Plan9ControlLook::list_row_text_inset(const text::TextSystem& text,
                                            ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color Plan9ControlLook::list_item_text_color(const Palette& palette,
                                                  ControlStateFlags flags,
                                                  ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return theme_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void Plan9ControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                       const gfx::Color& /*base*/,
                                       bool expanded, ControlStateFlags flags,
                                       ListKind kind) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             list_item_text_color(context.palette, flags, kind),
             scaled(list_arrow, context.text));
}

// --- Column lists ---

float Plan9ControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void Plan9ControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  // Plan 9 has no such list; the tag of a window of Acme
  const Theme& theme = theme_of(context.palette);
  fill(context.canvas, rect,
       flags.has(ControlState::clicked) ? theme.tag_chosen : theme.tag);
}

void Plan9ControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (has_area(rect)) {
    draw_lines(context.canvas, rect, theme_of(context.palette).tag_line,
               orientation == layout::Orientation::horizontal ? Border::bottom
                                                              : Border::right);
  }
}

void Plan9ControlLook::draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                                           const gfx::Color& /*base*/,
                                           bool ascending, bool primary) const {
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::up : ArrowDirection::down,
             primary ? context.palette.get(ColorRole::panel_text)
                     : theme_of(context.palette).gray,
             scaled(list_arrow, context.text));
}

bool Plan9ControlLook::bold_sorted_column_title() const { return false; }

text::FontRole Plan9ControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color Plan9ControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

bool Plan9ControlLook::column_row_dividers() const { return false; }

}  // namespace plan9look::details
