// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgemlook/private/gem_colors.hpp>
#include <libgemlook/private/gem_control_look.hpp>
#include <libgemlook/private/gem_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look GEM's menus and lists. All sizes and colors:
// docs/gem-look.md.

namespace gemlook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
// between the text of an item and the next, above and below
constexpr float menu_item_room = 1;
// the label begins this far from the menu's edge, the check mark before it
constexpr float menu_label_left = 16;
// what the bar of a menu's open title leaves free of the bar's height
constexpr float menu_title_inset = 1;

// --- Lists ---
constexpr float list_text_inset = 8;
constexpr float latch_arrow = 5;
constexpr float sort_arrow = 4;
constexpr float title_height = 18;

}  // namespace

// --- Menus ---

void GemControlLook::draw_menu_bar_background(DrawContext& context,
                                              gfx::Rect& rect,
                                              const gfx::Color& /*base*/,
                                              ControlStateFlags /*flags*/,
                                              BorderFlags /*borders*/) const {
  // the white bar at the top of the screen, with a black line below
  fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
  if (has_area(rect)) {
    // widgets::MenuBar drew a dark line below \a rect before
    fill(context.canvas, {rect.x0, rect.y1, rect.x1, rect.y1 + line_width},
         context.palette.get(ColorRole::window_border));
  }
}

void GemControlLook::draw_menu_background(DrawContext& context, gfx::Rect& rect,
                                          const gfx::Color& /*base*/,
                                          ControlStateFlags /*flags*/,
                                          BorderFlags /*borders*/) const {
  fill(context.canvas, rect, context.palette.get(ColorRole::menu_background));
  gfx::Rect inside = rect;
  draw_lines(context.canvas, inside,
             context.palette.get(ColorRole::window_border));
}

void GemControlLook::draw_menu_item_background(DrawContext& context,
                                               gfx::Rect& rect,
                                               const gfx::Color& /*base*/,
                                               ControlStateFlags flags,
                                               BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas,
         {rect.x0 + line_width, rect.y0, rect.x1 - line_width, rect.y1},
         context.palette.get(ColorRole::menu_selected_background));
  }
}

void GemControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    fill(context.canvas,
         {rect.x0, rect.y0 + menu_title_inset, rect.x1,
          rect.y1 - menu_title_inset},
         context.palette.get(ColorRole::menu_selected_background));
  }
}

gfx::Color GemControlLook::menu_bar_item_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::menu_selected_item_text);
}

float GemControlLook::menu_corner_radius() const { return 0; }

Insets GemControlLook::menu_shadow_insets() const { return {}; }

void GemControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                      gfx::Rect /*menu*/) const {
  // its menus have a line only
}

Insets GemControlLook::menu_item_margins(const text::TextSystem& text) const {
  return {.left = scaled(menu_label_left, text),
          .top = scaled(menu_item_room, text),
          .right = base_->menu_item_margins(text).right,
          .bottom = scaled(menu_item_room, text)};
}

void GemControlLook::draw_menu_item_mark(DrawContext& context,
                                         const gfx::Rect& margin,
                                         const gfx::Color& color,
                                         ControlStateFlags /*flags*/) const {
  if (!has_area(margin)) {
    return;
  }
  // in the room before the label
  const float side = scaled(menu_label_left, context.text);
  const float middle = std::floor((margin.y0 + margin.y1 - side) / 2);
  draw_check(context.canvas,
             {margin.x0, middle, margin.x0 + side, middle + side}, color);
}

bool GemControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool GemControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> GemControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void GemControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                   const gfx::Color& /*base*/,
                                   ControlStateFlags flags,
                                   ListKind /*kind*/) const {
  // GEM does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float GemControlLook::list_row_text_inset(const text::TextSystem& text,
                                          ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color GemControlLook::list_item_text_color(const Palette& palette,
                                                ControlStateFlags flags,
                                                ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return inks_of(palette).gray;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void GemControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                     const gfx::Color& /*base*/, bool expanded,
                                     ControlStateFlags flags,
                                     ListKind /*kind*/) const {
  // GEM has no trees: a triangle which points to where the rows are or would be
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             flags.has(ControlState::disabled)
                 ? inks_of(context.palette).gray
                 : context.palette.get(ColorRole::list_item_text),
             scaled(latch_arrow, context.text));
}

// --- Column lists ---

float GemControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void GemControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (!has_area(rect)) {
    return;
  }
  // Not black when pressed: NewGUI writes the title in one color.
  const Inks inks = inks_of(context.palette);
  draw_box(context.canvas, rect, inks.ink,
           flags.has(ControlState::clicked) ? inks.tint : inks.paper);
}

void GemControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  if (!has_area(rect)) {
    return;
  }
  // the line of the box before it
  draw_lines(context.canvas, rect,
             context.palette.get(ColorRole::window_border),
             orientation == layout::Orientation::horizontal ? Border::bottom
                                                            : Border::right);
}

void GemControlLook::draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                                         const gfx::Color& /*base*/,
                                         bool ascending, bool primary) const {
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::up : ArrowDirection::down,
             primary ? context.palette.get(ColorRole::control_text)
                     : inks_of(context.palette).gray,
             scaled(sort_arrow, context.text));
}

bool GemControlLook::bold_sorted_column_title() const { return false; }

text::FontRole GemControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color GemControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::control_text);
}

bool GemControlLook::column_row_dividers() const { return false; }

}  // namespace gemlook::details
