// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmotiflook/private/motif_colors.hpp>
#include <libmotiflook/private/motif_control_look.hpp>
#include <libmotiflook/private/motif_drawing.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

// The look Motif's menus and lists. All sizes and colors:
// docs/motif-look.md.

namespace motiflook::details {

using ngui::look::ColorRole;
using ngui::look::ControlState;

namespace {

// --- Menus ---
constexpr float menu_item_height = 26;
// a mark's box begins this far from the menu's edge, the label after it
constexpr float menu_mark_left = 4;
constexpr float menu_mark_size = 10;
constexpr float menu_label_left = 20;

// --- Lists ---
constexpr float list_text_inset = 3;
constexpr float list_arrow = 9;
// a column's title is a button without the room for the focus
constexpr float title_height = 26;

// A title or an item of a menu that is open or selected: sunk, with the edge
// of what is pressed in CDE's menus.
void draw_selected(DrawContext& context, const gfx::Rect& rect) {
  if (has_area(rect)) {
    gfx::Rect item = rect;
    draw_surface(context.canvas, item, menu_shades(context.palette),
                 Relief::sunken,
                 context.palette.get(ColorRole::menu_selected_background));
  }
}

}  // namespace

// --- Menus ---

void MotifControlLook::draw_menu_bar_background(DrawContext& context,
                                                gfx::Rect& rect,
                                                const gfx::Color& /*base*/,
                                                ControlStateFlags /*flags*/,
                                                BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Shades shades = menu_shades(context.palette);
    draw_surface(context.canvas, rect, shades, Relief::raised, shades.surface);
  }
}

void MotifControlLook::draw_menu_background(DrawContext& context,
                                            gfx::Rect& rect,
                                            const gfx::Color& /*base*/,
                                            ControlStateFlags /*flags*/,
                                            BorderFlags /*borders*/) const {
  if (has_area(rect)) {
    const Shades shades = menu_shades(context.palette);
    draw_surface(context.canvas, rect, shades, Relief::raised, shades.surface);
  }
}

void MotifControlLook::draw_menu_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags, BorderFlags /*borders*/) const {
  if (flags.has(ControlState::activated)) {
    draw_selected(context, rect);
  }
}

void MotifControlLook::draw_menu_bar_item_background(
    DrawContext& context, gfx::Rect& rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  if (flags.has(ControlState::activated)) {
    draw_selected(context, rect);
  }
}

float MotifControlLook::menu_corner_radius() const { return 0; }

Insets MotifControlLook::menu_shadow_insets() const { return {}; }

void MotifControlLook::draw_menu_shadow(DrawContext& /*context*/,
                                        gfx::Rect /*menu*/) const {
  // Motif has none
}

Insets MotifControlLook::menu_item_margins(const text::TextSystem& text) const {
  // the item is its font's line and the margins, and a pixel to the next item
  const text::FontHeight height = text.height(text::FontRole::plain);
  const float line = std::ceil(height.ascent + height.descent + height.leading);
  const float room =
      std::max(0.0F, scaled(menu_item_height, text) - line_width - line);
  // the pixel to the next item goes above the text, which then stands in the
  // middle of the item with it
  const float top = std::min(room, std::floor(room / 2) + line_width);
  return {.left = scaled(menu_label_left, text),
          .top = top,
          .right = base_->menu_item_margins(text).right,
          .bottom = room - top};
}

void MotifControlLook::draw_menu_item_mark(DrawContext& context,
                                           const gfx::Rect& margin,
                                           const gfx::Color& color,
                                           ControlStateFlags flags) const {
  if (!has_area(margin)) {
    return;
  }
  // a check mark in a box sunk into the menu
  const float left = margin.x0 + scaled(menu_mark_left, context.text);
  const float side = scaled(menu_mark_size, context.text);
  const gfx::Rect box =
      box_in({left, margin.y0, left + side, margin.y1}, {side, side});
  if (!has_area(box)) {
    return;
  }
  const Shades shades = menu_shades(context.palette);
  gfx::Rect inside = box;
  draw_surface(context.canvas, inside, shades, Relief::sunken, shades.select);
  draw_check(context.canvas, box,
             flags.has(ControlState::disabled) ? shades.dark : color);
}

bool MotifControlLook::highlights_menu_field_label() const { return false; }

// --- Lists ---

bool MotifControlLook::list_rows_by_look() const { return true; }

std::optional<gfx::Color> MotifControlLook::list_background(
    const Palette& palette, ListKind /*kind*/) const {
  // the sidebars too, whose text has the color of the other lists'
  return palette.get(ColorRole::list_background);
}

void MotifControlLook::draw_list_row(DrawContext& context, gfx::Rect row,
                                     const gfx::Color& /*base*/,
                                     ControlStateFlags flags,
                                     ListKind /*kind*/) const {
  // from side to side; Motif does not mark the one under the mouse
  if (flags.has(ControlState::activated)) {
    fill(context.canvas, row,
         context.palette.get(ColorRole::list_selected_background));
  }
}

float MotifControlLook::list_row_text_inset(const text::TextSystem& text,
                                            ListKind kind) const {
  switch (kind) {
    case ListKind::list:
    case ListKind::sidebar_list:
      return scaled(list_text_inset, text);
    default:
      return base_->list_row_text_inset(text, kind);
  }
}

gfx::Color MotifControlLook::list_item_text_color(const Palette& palette,
                                                  ControlStateFlags flags,
                                                  ListKind /*kind*/) const {
  if (flags.has(ControlState::disabled)) {
    return field_shades(palette).dark;
  }
  return palette.get(flags.has(ControlState::activated)
                         ? ColorRole::list_selected_item_text
                         : ColorRole::list_item_text);
}

void MotifControlLook::draw_list_latch(DrawContext& context, gfx::Rect rect,
                                       const gfx::Color& /*base*/,
                                       bool expanded, ControlStateFlags flags,
                                       ListKind kind) const {
  draw_arrow(context.canvas, rect,
             expanded ? ArrowDirection::down : ArrowDirection::right,
             list_item_text_color(context.palette, flags, kind),
             scaled(list_arrow, context.text));
}

// --- Column lists ---

float MotifControlLook::column_title_height(float height) const {
  return std::isfinite(height) ? std::max(height, title_height) : title_height;
}

void MotifControlLook::draw_column_title_background(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*base*/,
    ControlStateFlags flags) const {
  // Motif has no such list: the titles are its buttons
  const Shades shades = panel_shades(context.palette);
  if (has_area(rect)) {
    draw_surface(
        context.canvas, rect, shades,
        flags.has(ControlState::clicked) ? Relief::sunken : Relief::raised,
        flags.has(ControlState::clicked) ? shades.select : shades.surface);
  }
}

void MotifControlLook::draw_column_title_separator(
    DrawContext& context, gfx::Rect rect, const gfx::Color& /*line*/,
    const gfx::Color& /*light*/, layout::Orientation orientation) const {
  // the edges of two buttons beside each other
  const Shades shades = panel_shades(context.palette);
  const Border last = orientation == layout::Orientation::horizontal
                          ? Border::bottom
                          : Border::right;
  if (!has_area(rect)) {
    return;
  }
  gfx::Rect line = rect;
  if (orientation == layout::Orientation::vertical) {
    draw_lines(context.canvas, line, shades.light, last);
  }
  draw_lines(context.canvas, line, shades.dark, last);
}

void MotifControlLook::draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                                           const gfx::Color& /*base*/,
                                           bool ascending, bool primary) const {
  draw_arrow(context.canvas, rect,
             ascending ? ArrowDirection::up : ArrowDirection::down,
             primary ? context.palette.get(ColorRole::panel_text)
                     : panel_shades(context.palette).dark,
             scaled(list_arrow, context.text));
}

bool MotifControlLook::bold_sorted_column_title() const { return false; }

text::FontRole MotifControlLook::column_title_font_role() const {
  return text::FontRole::plain;
}

gfx::Color MotifControlLook::column_title_text_color(
    const Palette& palette) const {
  return palette.get(ColorRole::panel_text);
}

bool MotifControlLook::column_row_dividers() const { return false; }

}  // namespace motiflook::details
